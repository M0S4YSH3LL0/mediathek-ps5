// Mediathek - The films on an NTFS volume: its paths, the folders looked at, a listing for the
// library. Copyright (C) 2026 BlackBearReloaded SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "media/library.hpp"
#include "media/ntfs_volume.hpp"
#include "media/scan_folders.hpp"

#include <functional>
#include <string>
#include <string_view>
#include <vector>

namespace hui::media
{

// A file on an NTFS drive is this path everywhere (library, index, resume points), as a share's
// is "smb://...": "ntfs://da0p1/Movies/Film.mkv". After the scheme come the disk and the
// partition ("da0p1"), or the disk alone for a volume on the whole disk ("da0").
inline constexpr std::string_view kNtfsScheme = "ntfs://";

bool is_ntfs_path(std::string_view path);

struct NtfsPath
{
    std::string disk;   // "da0": what the helper opens
    std::string volume; // "da0p1"
    std::string inside; // "/Movies/Film.mkv", "/" for the volume itself
};

// False for a path that is not "ntfs://daN[pM]/...".
bool split_ntfs_path(std::string_view path, NtfsPath *out);

// The folders looked for on each volume, in order: default_folder_names(), then the viewer's
// extra folders given by name. A folder given as a path ("/mnt/usb0/Films") names one of the
// console's own drives, never an NTFS one.
std::vector<std::string> ntfs_root_names(const std::vector<ScanFolder> &folders);

// A picture or subtitle file beside a video, to be copied where the app can read it: the copy's
// path, or "" to leave the file out.
using NtfsCopy = std::function<std::string(const std::string &path, const NtfsEntry &entry)>;

// What one volume holds under the folders named (case ignored, as NTFS does; "movies" and
// "Movies" are one folder there): the roots that exist, spelled as on the disk, and the videos,
// pictures and subtitles below them, five folders deep at most. Pictures and subtitles count
// only beside a video, or in a folder below one (a "subs" folder). A video that cannot be read
// (compressed, encrypted, too fragmented) is left out and counted in `refused`.
ScanResult list_ntfs_volume(NtfsVolume &volume, const std::string &volume_url,
                            const std::vector<std::string> &root_names, const NtfsCopy &copy,
                            int *refused);

// The content the viewer chose for an extra folder, for its roots on NTFS volumes in `scan`, as
// root_contents() gives it for the console's drives.
RootContents ntfs_contents(const std::vector<ScanFolder> &folders, const ScanResult &scan);

} // namespace hui::media
