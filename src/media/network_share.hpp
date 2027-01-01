// Mediathek - Network shares: a folder on a NAS or a computer, reached over SMB.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "media/library.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace hui::media
{

// Settings > Library keeps up to this many; each one is listed on every scan, one after another.
constexpr std::size_t kMaxNetworkShares = 4;
constexpr std::size_t kMaxShareServerLength = 64;
constexpr std::size_t kMaxSharePathLength = 160;
constexpr std::size_t kMaxShareUserLength = 64;
constexpr std::size_t kMaxSharePasswordLength = 128;

// One share of the viewer's, as the clean_* functions below leave its parts.
struct NetworkShare
{
    std::string server; // "192.168.1.20" or "nas": what the app's DNS client can resolve
    std::string path;   // "Media/Movies": the share, then a folder in it (or the share alone)
    std::string user;   // "" for guest access; "DOMAIN\user" names a domain
    std::string password;
    FolderContent content = FolderContent::automatic;

    bool operator==(const NetworkShare &) const = default;
};

// The scheme of a film's path on a share: "smb://192.168.1.20/Media/Movies/Film.mkv". The library
// treats it as any other path; only the platform's file reader and lister know what it means.
inline constexpr std::string_view kSmbScheme = "smb://";

bool is_network_path(std::string_view path);

// Where a share's films are rooted: "smb://192.168.1.20/Media/Movies". A scan's roots, the
// collection names and the content choice go by it, as by a folder's.
std::string share_root(const NetworkShare &share);

// A path on a share taken apart: "smb://nas/Media/Movies/Film.mkv" is server "nas", share
// "Media", inside "Movies/Film.mkv" ("" for the share itself). False for any other path.
struct SmbPath
{
    std::string server;
    std::string share;
    std::string inside;
};
bool split_smb_path(std::string_view path, SmbPath *out);

// The share whose root holds `path` (the deepest, when one share's folder is inside another's),
// or null.
const NetworkShare *share_for(const std::vector<NetworkShare> &shares, std::string_view path);

// What the viewer typed, tidied; "" when it cannot be one.
// Server: blanks go, and so does a leading "smb://", "\\" or "//"; anything after the name
// ("\\nas\Media\Movies") is the path, handed back in `rest` when asked for. Only letters,
// digits, dots and dashes are a name.
std::string clean_share_server(std::string_view typed, std::string *rest = nullptr);
// Path: backslashes become slashes, doubled ones and those at the ends go; ".", ".." or a
// control character in it refuse it.
std::string clean_share_path(std::string_view typed);
// User and password: blanks around the user go; a control character refuses either (a tab or a
// line break would break the saved list). The password is kept exactly as typed.
bool clean_share_user(std::string_view typed, std::string *out);
bool clean_share_password(std::string_view typed, std::string *out);

// Two entries for the same folder: the server and the path, ignoring case (SMB does).
bool same_share(const NetworkShare &a, const NetworkShare &b);

// The saved list (/download0/hui/network-shares.txt): a header line, then one share a line,
// its parts separated by tabs; the password is written as hex digits, so no character of it
// can break a line (this hides nothing: the file is only the app's to read). Lines that do not
// come out clean, repeats and those past kMaxNetworkShares are dropped.
std::vector<NetworkShare> parse_network_shares(std::string_view text);
std::string format_network_shares(const std::vector<NetworkShare> &shares);

// The roots of the shares whose content was chosen, for Library::from_scan.
RootContents share_contents(const std::vector<NetworkShare> &shares);

// Why a share could not be listed.
enum class ShareError : std::uint8_t
{
    none,
    unreachable, // nothing answered at the server's address, or its name is not known
    denied,      // the user or the password was refused
    no_share,    // the server has no share of that name
    no_folder,   // the share has no such folder
    other,
};

// The error a connection gave, from libsmb2's negative errno and its message ("Session setup
// failed with (0xc000006d) STATUS_LOGON_FAILURE."): the message is the surer of the two, as
// libsmb2 maps many NT statuses to one errno.
ShareError classify_share_error(int code, std::string_view message);

// Whether the server let the user in and then refused the share itself, which is what a guest
// gets over SMB 3.1.1: libsmb2 6.1 signs that one request even though a guest has no key the
// server knows. Worth a second try over an older dialect, where the request goes unsigned.
bool refused_at_the_share(int code, std::string_view message);

// What came of listing one share.
struct ShareListing
{
    ShareError error = ShareError::none;
    std::string detail; // libsmb2's message when there is an error, for the log and `other`
    ScanResult scan;    // the share's root and files when there is none

    bool ok() const
    {
        return error == ShareError::none;
    }
};

// A sentence for the viewer about a failed listing.
std::string share_error_text(const NetworkShare &share, const ShareListing &listing);

// The name of the local copy of a small file on a share (a poster, a subtitle file), which the
// app reads like the helper's copies: a hash of the path, its extension kept.
std::string network_copy_name(std::string_view path);

// Folders a NAS keeps for itself (thumbnails, a recycle bin) hold pictures and copies that are
// not the viewer's films: a name starting with ".", "@", "#" or "$", or "System Volume
// Information".
bool skip_share_entry(std::string_view name);

// Both scans in one: a drive's and the shares'.
ScanResult merge_scans(ScanResult local, const ScanResult &network);

// What of a kept listing is on the shares in the list: one removed since leaves nothing behind.
ScanResult under_shares(const ScanResult &scan, const std::vector<NetworkShare> &shares);

// The index text that parse_index() reads, for keeping the shares' last listing, so their films
// are there at the next start before the NAS has answered.
std::string format_index(const ScanResult &scan);

} // namespace hui::media
