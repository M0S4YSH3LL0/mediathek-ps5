// Mediathek - A film's file for FFmpeg's reads: on a drive, a network share or an NTFS drive.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "platform/ps5/media_file.hpp"

#include "media/network_share.hpp"
#include "media/ntfs_scan.hpp"
#include "media/ntfs_volume.hpp"
#include "platform/ps5/disk_helper.hpp"
#include "platform/ps5/smb.hpp"
#include "platform/ps5/system.hpp"

// smb2.h first: libsmb2.h uses its types without including it.
#include <smb2/smb2.h>
// clang-format off
#include <smb2/libsmb2.h>
// clang-format on

#include <algorithm>
#include <cerrno>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

namespace hui::ps5
{

namespace
{
// A read that waits longer than this for the NAS ends the film with an error instead of
// freezing it; a sleeping disk wakes well within it.
constexpr int kReadTimeoutSeconds = 15;
} // namespace

// Here, where the NTFS reader's types are complete.
MediaFile::MediaFile() = default;

MediaFile::~MediaFile()
{
    close();
}

int MediaFile::open_ntfs(const std::string &path)
{
    media::NtfsPath parts;
    if (!media::split_ntfs_path(path, &parts))
        return -ENOENT;
    disk_ = std::make_unique<HelperDisk>();
    if (const int code = disk_->open(parts.disk); code != 0)
    {
        sys::log("[HUI] ntfs %s: open failed (no disk %s, %d)", parts.volume.c_str(),
                 parts.disk.c_str(), code);
        close();
        return code;
    }
    // The volume by its place on the disk: "da0p1" is the first partition's, "da0" the disk's.
    const std::string suffix = parts.volume.substr(parts.disk.size());
    volume_ = std::make_unique<media::NtfsVolume>();
    bool mounted = false;
    for (const media::NtfsSpot &spot : media::find_ntfs_volumes(*disk_))
        if (spot.suffix == suffix)
        {
            mounted = volume_->mount(disk_.get(), spot.offset);
            break;
        }
    media::NtfsEntry entry;
    if (!mounted || !volume_->find(parts.inside, &entry) || entry.folder)
    {
        sys::log("[HUI] ntfs %s: open failed (%s)", parts.volume.c_str(),
                 mounted ? "no such file" : "no such volume");
        close();
        return -ENOENT;
    }
    ntfs_file_ = std::make_unique<media::NtfsFile>();
    if (!ntfs_file_->open(volume_.get(), entry.record))
    {
        const media::NtfsRefusal why = volume_->refusal(entry.record);
        sys::log("[HUI] ntfs %s: open failed (%s)", parts.volume.c_str(),
                 why == media::NtfsRefusal::compressed       ? "compressed"
                 : why == media::NtfsRefusal::encrypted      ? "encrypted"
                 : why == media::NtfsRefusal::too_fragmented ? "too fragmented"
                                                             : "damaged");
        close();
        return -EIO;
    }
    size_ = static_cast<std::int64_t>(ntfs_file_->size());
    position_ = 0;
    sys::log("[HUI] ntfs %s: opened, %lld MB", parts.volume.c_str(),
             static_cast<long long>(size_ >> 20));
    return 0;
}

int MediaFile::open(const std::string &path)
{
    close();
    if (media::is_ntfs_path(path))
        return open_ntfs(path);
    if (!media::is_network_path(path))
    {
        fd_ = ::open(path.c_str(), O_RDONLY);
        if (fd_ < 0)
            return -errno;
        struct stat info = {};
        size_ = ::fstat(fd_, &info) == 0 ? static_cast<std::int64_t>(info.st_size) : -1;
        return 0;
    }
    media::SmbPath parts;
    media::NetworkShare share;
    if (!media::split_smb_path(path, &parts) || parts.inside.empty() ||
        !network_share_of(path, &share))
        return -ENOENT;
    int code = 0;
    std::string message;
    context_ = connect_share(share, parts.share, kReadTimeoutSeconds, &code, &message);
    if (context_ == nullptr)
    {
        sys::log("[HUI] share %s: open failed (%d) %s", parts.server.c_str(), code,
                 message.c_str());
        return code < 0 ? code : -EIO;
    }
    file_ = smb2_open(context_, parts.inside.c_str(), O_RDONLY);
    if (file_ == nullptr)
    {
        const char *error = smb2_get_error(context_);
        sys::log("[HUI] share %s: no file %s", parts.server.c_str(), error != nullptr ? error : "");
        close();
        return -ENOENT;
    }
    smb2_stat_64 info = {};
    size_ =
        smb2_fstat(context_, file_, &info) == 0 ? static_cast<std::int64_t>(info.smb2_size) : -1;
    max_read_ = std::max<std::uint32_t>(smb2_get_max_read_size(context_), 65536u);
    position_ = 0;
    sys::log("[HUI] share %s: opened, %lld MB, reads of %u KB", parts.server.c_str(),
             static_cast<long long>(size_ >> 20), max_read_ >> 10);
    return 0;
}

void MediaFile::close()
{
    if (fd_ >= 0)
        ::close(fd_);
    fd_ = -1;
    if (file_ != nullptr)
        smb2_close(context_, file_);
    file_ = nullptr;
    close_share(context_);
    context_ = nullptr;
    ntfs_file_.reset();
    volume_.reset();
    disk_.reset();
    size_ = -1;
    position_ = 0;
}

int MediaFile::read(std::uint8_t *buffer, int size)
{
    if (fd_ >= 0)
    {
        const ssize_t got = ::read(fd_, buffer, static_cast<std::size_t>(size));
        return got < 0 ? -errno : static_cast<int>(got);
    }
    if (ntfs_file_ != nullptr)
    {
        if (size <= 0)
            return 0;
        // At most one helper read's worth: FFmpeg asks again for the rest.
        const int got = ntfs_file_->read(
            static_cast<std::uint64_t>(position_), buffer,
            std::min<std::uint32_t>(static_cast<std::uint32_t>(size), media::kMaxBlockRead));
        if (got > 0)
            position_ += got;
        return got;
    }
    if (file_ == nullptr)
        return -EBADF;
    if (size <= 0)
        return 0;
    // One request at most as large as the server allows: libsmb2 does not split a sync read.
    const auto want = std::min<std::uint32_t>(static_cast<std::uint32_t>(size), max_read_);
    const int got =
        smb2_pread(context_, file_, buffer, want, static_cast<std::uint64_t>(position_));
    if (got > 0)
        position_ += got;
    return got;
}

std::int64_t MediaFile::seek(std::int64_t offset, int whence)
{
    if (fd_ >= 0)
    {
        const off_t at = ::lseek(fd_, static_cast<off_t>(offset), whence);
        return at < 0 ? -1 : static_cast<std::int64_t>(at);
    }
    if (file_ == nullptr && ntfs_file_ == nullptr)
        return -1;
    // Reads take the position with them (pread), so a seek never asks the server or the disk.
    std::int64_t at = -1;
    if (whence == SEEK_SET)
        at = offset;
    else if (whence == SEEK_CUR)
        at = position_ + offset;
    else if (whence == SEEK_END && size_ >= 0)
        at = size_ + offset;
    if (at < 0)
        return -1;
    position_ = at;
    return at;
}

std::int64_t MediaFile::size() const
{
    return size_;
}

} // namespace hui::ps5
