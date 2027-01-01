// Mediathek - Network shares on the console: listing one over SMB and reading its files.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "platform/ps5/smb.hpp"

#include "core/save_file.hpp"
#include "media/title.hpp"
#include "platform/ps5/system.hpp"

// smb2.h first: libsmb2.h uses its types without including it.
#include <smb2/smb2.h>
// clang-format off
#include <smb2/libsmb2.h>
// clang-format on

#include <algorithm>
#include <cerrno>
#include <cstdint>
#include <fcntl.h>
#include <pthread.h>
#include <set>
#include <sys/stat.h>
#include <utility>

namespace hui::ps5
{

namespace
{

// The folders below a share's root that are walked, as the helper walks a drive.
constexpr int kMaxDepth = 5;
// A poster, a wallpaper or a subtitle file is copied; anything larger is no sidecar.
constexpr std::uint64_t kMaxImageBytes = 16u << 20;
constexpr std::uint64_t kMaxSubtitleBytes = 4u << 20;
// A NAS that sleeps takes several seconds to spin its disks up for the first answer.
constexpr int kListTimeoutSeconds = 20;

pthread_mutex_t g_shares_mutex = PTHREAD_MUTEX_INITIALIZER;
std::vector<media::NetworkShare> g_shares;

struct Entry
{
    std::string inside; // the path within the share
    bool folder = false;
    std::uint64_t size = 0;
    std::int64_t mtime = 0;
};

std::string joined(const std::string &folder, const char *name)
{
    return folder.empty() ? std::string(name) : folder + "/" + name;
}

void walk(smb2_context *context, const std::string &folder, int depth, std::vector<Entry> *files)
{
    smb2dir *dir = smb2_opendir(context, folder.c_str());
    if (dir == nullptr)
        return;
    std::vector<Entry> entries;
    while (const smb2dirent *entry = smb2_readdir(context, dir))
    {
        if (entry->name == nullptr || media::skip_share_entry(entry->name))
            continue;
        Entry found;
        found.inside = joined(folder, entry->name);
        found.folder = entry->st.smb2_type == SMB2_TYPE_DIRECTORY;
        found.size = entry->st.smb2_size;
        found.mtime = static_cast<std::int64_t>(entry->st.smb2_mtime);
        if (found.folder || entry->st.smb2_type == SMB2_TYPE_FILE)
            entries.push_back(std::move(found));
    }
    smb2_closedir(context, dir);
    std::sort(entries.begin(), entries.end(),
              [](const Entry &a, const Entry &b) { return a.inside < b.inside; });
    for (Entry &entry : entries)
    {
        if (!entry.folder)
            files->push_back(std::move(entry));
        else if (depth < kMaxDepth)
            walk(context, entry.inside, depth + 1, files);
    }
}

// Reads a small file of the share whole; false when it cannot.
bool read_whole(smb2_context *context, const std::string &inside, std::uint64_t size,
                std::string *out)
{
    smb2fh *file = smb2_open(context, inside.c_str(), O_RDONLY);
    if (file == nullptr)
        return false;
    out->assign(static_cast<std::size_t>(size), '\0');
    const std::uint32_t most = std::max<std::uint32_t>(smb2_get_max_read_size(context), 65536u);
    std::size_t got = 0;
    while (got < out->size())
    {
        const auto want =
            static_cast<std::uint32_t>(std::min<std::size_t>(most, out->size() - got));
        const int read =
            smb2_read(context, file, reinterpret_cast<std::uint8_t *>(&(*out)[got]), want);
        if (read <= 0)
            break;
        got += static_cast<std::size_t>(read);
    }
    smb2_close(context, file);
    out->resize(got);
    return got == size;
}

// The local copy of a sidecar, made again only when its size changed: a scan lists every
// share again, and a poster is rarely replaced by one of the very same size.
std::string copy_of(smb2_context *context, const std::string &inside, const std::string &path,
                    std::uint64_t size, const std::string &copy_directory)
{
    const std::string local = copy_directory + "/" + media::network_copy_name(path);
    struct stat have = {};
    if (::stat(local.c_str(), &have) == 0 && static_cast<std::uint64_t>(have.st_size) == size)
        return local;
    std::string data;
    if (!read_whole(context, inside, size, &data))
        return std::string();
    return save::write_atomic(local, data).empty() ? local : std::string();
}

// One try at a share. `version` is SMB2_VERSION_ANY, or the one dialect to offer. *dialect is
// what the server settled on, also when the share was refused.
smb2_context *try_share(const media::NetworkShare &share, const std::string &share_name,
                        smb2_negotiate_version version, int timeout_seconds, int *code,
                        std::string *message, int *dialect)
{
    *dialect = 0;
    smb2_context *context = smb2_init_context();
    if (context == nullptr)
    {
        *code = -ENOMEM;
        message->clear();
        return nullptr;
    }
    smb2_set_timeout(context, timeout_seconds);
    smb2_set_version(context, version);
    smb2_set_security_mode(context, SMB2_NEGOTIATE_SIGNING_ENABLED);
    // "HOME\family" signs in as family of the domain HOME; a NAS mostly has none.
    std::string user = share.user;
    if (const std::size_t slash = user.find('\\'); slash != std::string::npos)
    {
        smb2_set_domain(context, user.substr(0, slash).c_str());
        user.erase(0, slash + 1);
    }
    // Without a user libsmb2 would ask the system for the login name, which the console has
    // not got; "guest" is what a NAS with guest access takes.
    if (user.empty())
        user = "guest";
    smb2_set_password(context, share.password.c_str());
    const int result =
        smb2_connect_share(context, share.server.c_str(), share_name.c_str(), user.c_str());
    if (result < 0)
    {
        *code = result;
        *dialect = smb2_get_dialect(context);
        const char *error = smb2_get_error(context);
        *message = error != nullptr ? error : "";
        smb2_destroy_context(context);
        return nullptr;
    }
    *code = 0;
    message->clear();
    return context;
}

} // namespace

void set_network_shares(std::vector<media::NetworkShare> shares)
{
    pthread_mutex_lock(&g_shares_mutex);
    g_shares = std::move(shares);
    pthread_mutex_unlock(&g_shares_mutex);
}

bool network_share_of(const std::string &path, media::NetworkShare *out)
{
    pthread_mutex_lock(&g_shares_mutex);
    const media::NetworkShare *share = media::share_for(g_shares, path);
    if (share != nullptr)
        *out = *share;
    pthread_mutex_unlock(&g_shares_mutex);
    return share != nullptr;
}

smb2_context *connect_share(const media::NetworkShare &share, const std::string &share_name,
                            int timeout_seconds, int *code, std::string *message)
{
    int dialect = 0;
    smb2_context *context =
        try_share(share, share_name, SMB2_VERSION_ANY, timeout_seconds, code, message, &dialect);
    // libsmb2 6.1 signs the request for the share on SMB 3.1.1 for a guest too, and Samba
    // refuses it (fixed after 6.1, in libsmb2's 3ac94fa). 3.0.2 leaves it unsigned. The server
    // decides who is a guest, whatever name was typed, so the answer is what tells.
    if (context == nullptr && dialect == SMB2_VERSION_0311 &&
        media::refused_at_the_share(*code, *message))
    {
        sys::log("[HUI] share %s: refused over SMB 3.1.1, trying 3.0.2", share.server.c_str());
        int second_code = 0;
        std::string second_message;
        context = try_share(share, share_name, SMB2_VERSION_0302, timeout_seconds, &second_code,
                            &second_message, &dialect);
        // On 3.1.1 a guest is refused before the share's name is looked at, so a mistyped name
        // shows only now. Any other failure keeps the first answer.
        if (context != nullptr ||
            media::classify_share_error(second_code, second_message) == media::ShareError::no_share)
        {
            *code = second_code;
            *message = std::move(second_message);
        }
    }
    return context;
}

void close_share(smb2_context *context)
{
    if (context == nullptr)
        return;
    smb2_disconnect_share(context);
    smb2_destroy_context(context);
}

media::ShareListing list_share(const media::NetworkShare &share, const std::string &copy_directory)
{
    media::ShareListing listing;
    const std::string root = media::share_root(share);
    media::SmbPath parts;
    if (!media::split_smb_path(root, &parts))
    {
        listing.error = media::ShareError::no_share;
        return listing;
    }
    const std::int64_t began = sys::monotonic_us();
    int code = 0;
    smb2_context *context =
        connect_share(share, parts.share, kListTimeoutSeconds, &code, &listing.detail);
    if (context == nullptr)
    {
        listing.error = media::classify_share_error(code, listing.detail);
        sys::log("[HUI] share %s: connect failed (%d) %s", share.server.c_str(), code,
                 listing.detail.c_str());
        return listing;
    }
    // The folder in the share must be there: an empty listing would look like a share
    // without films.
    if (!parts.inside.empty())
    {
        smb2_stat_64 info = {};
        const int found = smb2_stat(context, parts.inside.c_str(), &info);
        if (found < 0 || info.smb2_type != SMB2_TYPE_DIRECTORY)
        {
            const char *error = smb2_get_error(context);
            listing.detail = error != nullptr ? error : "";
            listing.error = found < 0 ? media::classify_share_error(found, listing.detail)
                                      : media::ShareError::no_folder;
            if (listing.error != media::ShareError::unreachable)
                listing.error = media::ShareError::no_folder;
            sys::log("[HUI] share %s: no folder (%d) %s", share.server.c_str(), found,
                     listing.detail.c_str());
            close_share(context);
            return listing;
        }
    }

    std::vector<Entry> files;
    walk(context, parts.inside, 0, &files);
    const std::string prefix =
        std::string(media::kSmbScheme) + parts.server + "/" + parts.share + "/";

    // Subtitles count only beside a video or in a folder below one, pictures as picture_counts
    // says: a share may hold photo albums too, and they are not copied.
    std::set<std::string> video_folders;
    for (const Entry &file : files)
        if (media::is_video_file(media::file_name_of(file.inside)))
            video_folders.insert(media::directory_of(prefix + file.inside));

    save::ensure_directory(copy_directory);
    listing.scan.roots.push_back(root);
    std::size_t copied = 0;
    for (const Entry &file : files)
    {
        const std::string name = media::file_name_of(file.inside);
        media::FoundFile found;
        found.path = prefix + file.inside;
        found.size = file.size;
        found.mtime = file.mtime;
        if (media::is_video_file(name))
        {
            found.readable = found.path;
            listing.scan.videos.push_back(std::move(found));
            continue;
        }
        const bool image = media::is_image_file(name);
        const bool subtitle = !image && media::is_subtitle_file(name);
        if (!image && !subtitle)
            continue;
        const std::string folder = media::directory_of(found.path);
        const bool wanted = image ? media::picture_counts(found.path, video_folders)
                                  : video_folders.count(folder) > 0 ||
                                        video_folders.count(media::directory_of(folder)) > 0;
        if (!wanted || file.size == 0 || file.size > (image ? kMaxImageBytes : kMaxSubtitleBytes))
            continue;
        found.readable = copy_of(context, file.inside, found.path, file.size, copy_directory);
        if (found.readable.empty())
            continue;
        ++copied;
        (image ? listing.scan.images : listing.scan.subtitles).push_back(std::move(found));
    }
    close_share(context);
    sys::log("[HUI] share %s: %zu videos, %zu pictures and subtitles in %lld ms",
             share.server.c_str(), listing.scan.videos.size(), copied,
             static_cast<long long>((sys::monotonic_us() - began) / 1000));
    return listing;
}

} // namespace hui::ps5
