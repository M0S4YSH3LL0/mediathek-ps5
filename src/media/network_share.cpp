// Mediathek - Network shares: a folder on a NAS or a computer, reached over SMB.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "media/network_share.hpp"

#include "core/i18n.hpp"
#include "core/save_file.hpp"
#include "media/title.hpp"

#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <iterator>

namespace hui::media
{

namespace
{

constexpr std::string_view kHeader = "mediathek-shares 1";
constexpr std::string_view kContentWords[] = {"", "movies", "series"}; // as FolderContent

bool has_control(std::string_view text)
{
    return std::any_of(text.begin(), text.end(),
                       [](char c) { return static_cast<unsigned char>(c) < 0x20 || c == 0x7F; });
}

std::string_view trim(std::string_view text)
{
    while (!text.empty() && text.front() == ' ')
        text.remove_prefix(1);
    while (!text.empty() && text.back() == ' ')
        text.remove_suffix(1);
    return text;
}

bool starts_with_folded(std::string_view text, std::string_view prefix)
{
    return text.size() >= prefix.size() && lower(text.substr(0, prefix.size())) == prefix;
}

std::vector<std::string_view> split(std::string_view line, char separator)
{
    std::vector<std::string_view> parts;
    std::size_t start = 0;
    for (;;)
    {
        const std::size_t at = line.find(separator, start);
        if (at == std::string_view::npos)
        {
            parts.push_back(line.substr(start));
            return parts;
        }
        parts.push_back(line.substr(start, at - start));
        start = at + 1;
    }
}

std::string to_hex(std::string_view bytes)
{
    static constexpr char kDigits[] = "0123456789abcdef";
    std::string out;
    out.reserve(bytes.size() * 2);
    for (const char c : bytes)
    {
        const auto byte = static_cast<unsigned char>(c);
        out.push_back(kDigits[byte >> 4]);
        out.push_back(kDigits[byte & 0x0F]);
    }
    return out;
}

int hex_digit(char c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    return -1;
}

bool from_hex(std::string_view hex, std::string *out)
{
    if (hex.size() % 2 != 0)
        return false;
    out->clear();
    for (std::size_t i = 0; i < hex.size(); i += 2)
    {
        const int high = hex_digit(hex[i]);
        const int low = hex_digit(hex[i + 1]);
        if (high < 0 || low < 0)
            return false;
        out->push_back(static_cast<char>(high * 16 + low));
    }
    return true;
}

bool contains(std::string_view text, std::string_view word)
{
    return text.find(word) != std::string_view::npos;
}

} // namespace

bool is_network_path(std::string_view path)
{
    return path.substr(0, kSmbScheme.size()) == kSmbScheme;
}

std::string share_root(const NetworkShare &share)
{
    return std::string(kSmbScheme) + share.server + "/" + share.path;
}

bool split_smb_path(std::string_view path, SmbPath *out)
{
    if (!is_network_path(path))
        return false;
    path.remove_prefix(kSmbScheme.size());
    const std::size_t server_end = path.find('/');
    if (server_end == 0 || server_end == std::string_view::npos)
        return false;
    const std::string_view rest = path.substr(server_end + 1);
    const std::size_t share_end = rest.find('/');
    const std::string_view share = rest.substr(0, share_end);
    if (share.empty())
        return false;
    out->server = std::string(path.substr(0, server_end));
    out->share = std::string(share);
    out->inside = share_end == std::string_view::npos ? std::string()
                                                      : std::string(rest.substr(share_end + 1));
    return true;
}

const NetworkShare *share_for(const std::vector<NetworkShare> &shares, std::string_view path)
{
    const NetworkShare *found = nullptr;
    std::size_t found_size = 0;
    for (const NetworkShare &share : shares)
    {
        const std::string root = share_root(share);
        const bool under =
            path == root || (path.size() > root.size() && path.substr(0, root.size()) == root &&
                             path[root.size()] == '/');
        if (under && (found == nullptr || root.size() > found_size))
        {
            found = &share;
            found_size = root.size();
        }
    }
    return found;
}

std::string clean_share_server(std::string_view typed, std::string *rest)
{
    typed = trim(typed);
    if (starts_with_folded(typed, kSmbScheme))
        typed.remove_prefix(kSmbScheme.size());
    while (!typed.empty() && (typed.front() == '\\' || typed.front() == '/'))
        typed.remove_prefix(1);
    const std::size_t end = typed.find_first_of("/\\");
    const std::string_view name = typed.substr(0, end);
    if (rest != nullptr)
        *rest =
            end == std::string_view::npos ? std::string() : clean_share_path(typed.substr(end + 1));
    if (name.empty() || name.size() > kMaxShareServerLength)
        return std::string();
    for (const char c : name)
    {
        const bool letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
        if (!letter && !(c >= '0' && c <= '9') && c != '.' && c != '-')
            return std::string();
    }
    if (name.front() == '.' || name.front() == '-' || name.back() == '-')
        return std::string();
    return std::string(name);
}

std::string clean_share_path(std::string_view typed)
{
    typed = trim(typed);
    if (has_control(typed))
        return std::string();
    std::string path;
    for (char c : typed)
    {
        if (c == '\\')
            c = '/';
        if (c == '/' && (path.empty() || path.back() == '/'))
            continue;
        path.push_back(c);
    }
    while (!path.empty() && path.back() == '/')
        path.pop_back();
    if (path.empty() || path.size() > kMaxSharePathLength)
        return std::string();
    for (const std::string_view part : split(path, '/'))
        if (part == "." || part == ".." || trim(part).empty())
            return std::string();
    return path;
}

bool clean_share_user(std::string_view typed, std::string *out)
{
    typed = trim(typed);
    if (has_control(typed) || typed.size() > kMaxShareUserLength)
        return false;
    *out = std::string(typed);
    return true;
}

bool clean_share_password(std::string_view typed, std::string *out)
{
    if (has_control(typed) || typed.size() > kMaxSharePasswordLength)
        return false;
    *out = std::string(typed);
    return true;
}

bool same_share(const NetworkShare &a, const NetworkShare &b)
{
    return lower(a.server) == lower(b.server) && lower(a.path) == lower(b.path);
}

std::vector<NetworkShare> parse_network_shares(std::string_view text)
{
    std::vector<NetworkShare> shares;
    bool header = false;
    for (std::string_view line : split(text, '\n'))
    {
        if (!line.empty() && line.back() == '\r')
            line.remove_suffix(1);
        if (line.empty())
            continue;
        if (!header)
        {
            if (line != kHeader)
                return shares;
            header = true;
            continue;
        }
        const std::vector<std::string_view> parts = split(line, '\t');
        if (parts.size() < 4 || shares.size() >= kMaxNetworkShares)
            continue;
        NetworkShare share;
        share.server = clean_share_server(parts[0]);
        share.path = clean_share_path(parts[1]);
        std::string password;
        if (share.server.empty() || share.server != parts[0] || share.path != parts[1] ||
            !clean_share_user(parts[2], &share.user) || share.user != parts[2] ||
            !from_hex(parts[3], &password) || !clean_share_password(password, &share.password))
            continue;
        if (parts.size() > 4)
            for (std::size_t i = 1; i < std::size(kContentWords); ++i)
                if (parts[4] == kContentWords[i])
                    share.content = static_cast<FolderContent>(i);
        if (std::none_of(shares.begin(), shares.end(),
                         [&](const NetworkShare &known) { return same_share(known, share); }))
            shares.push_back(std::move(share));
    }
    return shares;
}

std::string format_network_shares(const std::vector<NetworkShare> &shares)
{
    std::string text(kHeader);
    text += "\n";
    for (const NetworkShare &share : shares)
    {
        text += share.server + "\t" + share.path + "\t" + share.user + "\t" +
                to_hex(share.password) + "\t" +
                std::string(kContentWords[static_cast<std::size_t>(share.content)]) + "\n";
    }
    return text;
}

RootContents share_contents(const std::vector<NetworkShare> &shares)
{
    RootContents contents;
    for (const NetworkShare &share : shares)
        if (share.content != FolderContent::automatic)
            contents.emplace(share_root(share), share.content);
    return contents;
}

bool refused_at_the_share(int code, std::string_view message)
{
    return code < 0 && contains(message, "Tree Connect") && contains(message, "ACCESS_DENIED");
}

ShareError classify_share_error(int code, std::string_view message)
{
    if (contains(message, "LOGON_FAILURE") || contains(message, "ACCESS_DENIED") ||
        contains(message, "ACCOUNT_") || contains(message, "PASSWORD_") ||
        contains(message, "WRONG_PASSWORD"))
        return ShareError::denied;
    if (contains(message, "BAD_NETWORK_NAME"))
        return ShareError::no_share;
    if (contains(message, "OBJECT_NAME_NOT_FOUND") || contains(message, "OBJECT_PATH_NOT_FOUND") ||
        contains(message, "NOT_A_DIRECTORY"))
        return ShareError::no_folder;
    switch (-code)
    {
    case ECONNREFUSED:
    case ETIMEDOUT:
    case EHOSTUNREACH:
    case ENETUNREACH:
    case ENETDOWN:
    case ECONNRESET:
        return ShareError::unreachable;
    case EACCES:
    case EPERM:
        return ShareError::denied;
    case ENOENT:
    case ENOTDIR:
        return ShareError::no_folder;
    default:
        break;
    }
    // libsmb2 says this when the name does not resolve or the connection cannot be made.
    if (contains(message, "getaddrinfo") || contains(message, "Invalid address") ||
        contains(message, "ailed to connect") || contains(message, "Timeout") ||
        contains(message, "timed out"))
        return ShareError::unreachable;
    return ShareError::other;
}

std::string share_error_text(const NetworkShare &share, const ShareListing &listing)
{
    using i18n::Text;
    switch (listing.error)
    {
    case ShareError::none:
        return std::string();
    case ShareError::unreachable:
        return i18n::format(Text::share_error_unreachable, share.server);
    case ShareError::denied:
        return i18n::tr(Text::share_error_denied);
    case ShareError::no_share:
    {
        SmbPath parts;
        split_smb_path(share_root(share), &parts);
        return i18n::format(Text::share_error_no_share, parts.share);
    }
    case ShareError::no_folder:
        return i18n::format(Text::share_error_no_folder, share.path);
    case ShareError::other:
        break;
    }
    return i18n::format(Text::share_error_other, listing.detail);
}

std::string network_copy_name(std::string_view path)
{
    char name[16];
    std::snprintf(name, sizeof(name), "%08x", save::crc32(path));
    std::string out = name;
    const std::size_t slash = path.rfind('/');
    const std::size_t dot = path.rfind('.');
    if (dot != std::string_view::npos && (slash == std::string_view::npos || dot > slash) &&
        path.size() - dot <= 6)
        out += lower(path.substr(dot));
    return out;
}

bool skip_share_entry(std::string_view name)
{
    if (name.empty())
        return true;
    const char first = name.front();
    return first == '.' || first == '@' || first == '#' || first == '$' ||
           name == "System Volume Information";
}

ScanResult merge_scans(ScanResult local, const ScanResult &network)
{
    const auto append = [](std::vector<FoundFile> *to, const std::vector<FoundFile> &from)
    { to->insert(to->end(), from.begin(), from.end()); };
    local.roots.insert(local.roots.end(), network.roots.begin(), network.roots.end());
    append(&local.videos, network.videos);
    append(&local.images, network.images);
    append(&local.subtitles, network.subtitles);
    return local;
}

ScanResult under_shares(const ScanResult &scan, const std::vector<NetworkShare> &shares)
{
    ScanResult kept;
    for (const std::string &root : scan.roots)
        if (share_for(shares, root) != nullptr)
            kept.roots.push_back(root);
    const auto keep = [&](std::vector<FoundFile> *to, const std::vector<FoundFile> &from)
    {
        for (const FoundFile &file : from)
            if (share_for(shares, file.path) != nullptr)
                to->push_back(file);
    };
    keep(&kept.videos, scan.videos);
    keep(&kept.images, scan.images);
    keep(&kept.subtitles, scan.subtitles);
    return kept;
}

std::string format_index(const ScanResult &scan)
{
    std::string text = "mediathek-index 1\n";
    for (const std::string &root : scan.roots)
        text += "R\t" + root + "\n";
    for (const FoundFile &video : scan.videos)
        text += "V\t" + video.path + "\t" + std::to_string(video.size) + "\t" +
                std::to_string(video.mtime) + "\n";
    // The size and time of these are for same_scan(); the scan helper's index has none.
    const auto add = [&text](const char *kind, const std::vector<FoundFile> &files)
    {
        for (const FoundFile &file : files)
            text += kind + ("\t" + file.path) + "\t" + file.readable + "\t" +
                    std::to_string(file.size) + "\t" + std::to_string(file.mtime) + "\n";
    };
    add("I", scan.images);
    add("S", scan.subtitles);
    text += "end\n";
    return text;
}

} // namespace hui::media
