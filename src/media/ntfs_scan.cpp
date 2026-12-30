// Mediathek - The films on an NTFS volume: its paths, the folders looked at, a listing for the
// library. Copyright (C) 2026 BlackBearReloaded SPDX-License-Identifier: GPL-3.0-or-later

#include "media/ntfs_scan.hpp"

#include "media/network_share.hpp"
#include "media/title.hpp"

#include <algorithm>
#include <cctype>
#include <set>

namespace hui::media
{

namespace
{

// As the helper's scan and a share's listing: folders this deep below a root, and the largest
// pictures and subtitle files that are copied.
constexpr int kMaxDepth = 5;
constexpr std::uint64_t kMaxImageBytes = 16u << 20;
constexpr std::uint64_t kMaxSubtitleBytes = 4u << 20;

bool digits(std::string_view text)
{
    return !text.empty() &&
           std::all_of(text.begin(), text.end(), [](char c) { return c >= '0' && c <= '9'; });
}

bool same_ignoring_case(std::string_view a, std::string_view b)
{
    return a.size() == b.size() &&
           std::equal(a.begin(), a.end(), b.begin(),
                      [](char x, char y)
                      {
                          return std::tolower(static_cast<unsigned char>(x)) ==
                                 std::tolower(static_cast<unsigned char>(y));
                      });
}

struct Listed
{
    std::string path;
    NtfsEntry entry;
};

void walk(NtfsVolume &volume, std::uint64_t folder, const std::string &path, int depth,
          std::set<std::uint64_t> *seen, std::vector<Listed> *out)
{
    std::vector<NtfsEntry> entries;
    if (!volume.list(folder, &entries))
        return;
    for (NtfsEntry &entry : entries)
    {
        if (skip_share_entry(entry.name) || !seen->insert(entry.record).second)
            continue;
        std::string inside = path + "/" + entry.name;
        if (entry.folder)
        {
            if (depth < kMaxDepth)
                walk(volume, entry.record, inside, depth + 1, seen, out);
            continue;
        }
        Listed listed;
        listed.path = std::move(inside);
        listed.entry = std::move(entry);
        out->push_back(std::move(listed));
    }
}

} // namespace

bool is_ntfs_path(std::string_view path)
{
    return path.substr(0, kNtfsScheme.size()) == kNtfsScheme;
}

bool split_ntfs_path(std::string_view path, NtfsPath *out)
{
    if (!is_ntfs_path(path))
        return false;
    path.remove_prefix(kNtfsScheme.size());
    const std::size_t slash = std::min(path.find('/'), path.size());
    const std::string_view volume = path.substr(0, slash);
    if (volume.substr(0, 2) != "da")
        return false;
    const std::size_t partition = volume.find('p');
    const std::string_view disk = volume.substr(0, partition);
    if (!digits(disk.substr(2)) ||
        (partition != std::string_view::npos && !digits(volume.substr(partition + 1))))
        return false;
    out->disk = std::string(disk);
    out->volume = std::string(volume);
    out->inside = slash < path.size() ? std::string(path.substr(slash)) : std::string("/");
    return true;
}

std::vector<std::string> ntfs_root_names(const std::vector<ScanFolder> &folders)
{
    std::vector<std::string> names = default_folder_names();
    for (const ScanFolder &folder : folders)
        if (!folder.path.empty() && folder.path.front() != '/' &&
            std::find(names.begin(), names.end(), folder.path) == names.end())
            names.push_back(folder.path);
    return names;
}

ScanResult list_ntfs_volume(NtfsVolume &volume, const std::string &volume_url,
                            const std::vector<std::string> &root_names, const NtfsCopy &copy,
                            int *refused)
{
    ScanResult result;
    // One root per folder, whichever names reach it, and each file once even when one root
    // lies inside another.
    std::set<std::uint64_t> seen;
    std::vector<Listed> files;
    for (const std::string &name : root_names)
    {
        NtfsEntry folder;
        std::string spelled;
        if (!volume.find("/" + name, &folder, &spelled) || !folder.folder ||
            !seen.insert(folder.record).second)
            continue;
        const std::string root = volume_url + spelled;
        result.roots.push_back(root);
        walk(volume, folder.record, root, 0, &seen, &files);
    }

    // Subtitles count only beside a video or in a folder below one ("subs"), pictures as
    // picture_counts says.
    std::set<std::string> video_folders;
    for (const Listed &file : files)
        if (is_video_file(file_name_of(file.path)))
            video_folders.insert(directory_of(file.path));
    for (Listed &file : files)
    {
        const std::string name = file_name_of(file.path);
        FoundFile found;
        found.path = file.path;
        found.size = file.entry.size;
        found.mtime = file.entry.mtime;
        if (is_video_file(name))
        {
            if (file.entry.refusal != NtfsRefusal::none)
            {
                ++*refused;
                continue;
            }
            found.readable = found.path;
            result.videos.push_back(std::move(found));
            continue;
        }
        const bool image = is_image_file(name);
        const bool subtitle = !image && is_subtitle_file(name);
        if (!image && !subtitle)
            continue;
        const std::string folder = directory_of(file.path);
        const bool wanted = image ? picture_counts(file.path, video_folders)
                                  : video_folders.count(folder) > 0 ||
                                        video_folders.count(directory_of(folder)) > 0;
        if (!wanted || file.entry.refusal != NtfsRefusal::none || found.size == 0 ||
            found.size > (image ? kMaxImageBytes : kMaxSubtitleBytes))
            continue;
        found.readable = copy(found.path, file.entry);
        if (found.readable.empty())
            continue;
        (image ? result.images : result.subtitles).push_back(std::move(found));
    }
    return result;
}

RootContents ntfs_contents(const std::vector<ScanFolder> &folders, const ScanResult &scan)
{
    RootContents contents;
    for (const ScanFolder &folder : folders)
    {
        if (folder.content == FolderContent::automatic || folder.path.empty() ||
            folder.path.front() == '/')
            continue;
        for (const std::string &root : scan.roots)
        {
            NtfsPath parts;
            if (split_ntfs_path(root, &parts) &&
                same_ignoring_case(std::string_view(parts.inside).substr(1), folder.path))
                contents.emplace(root, folder.content);
        }
    }
    return contents;
}

} // namespace hui::media
