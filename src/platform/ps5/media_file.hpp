// Mediathek - A film's file for FFmpeg's reads: on a drive, a network share or an NTFS drive.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <cstdint>
#include <memory>
#include <string>

struct smb2_context;
struct smb2fh;

namespace hui::media
{
class NtfsVolume;
class NtfsFile;
} // namespace hui::media

namespace hui::ps5
{

class HelperDisk;

// What the player and the probe read through FFmpeg's custom I/O: a file descriptor for a path
// on a drive, a connection of its own to the share for "smb://..." (libsmb2's context is not
// shared between threads, so each reader has one), and for "ntfs://..." a connection of its own
// to the disk reader with the volume read on it. Used from one thread at a time.
class MediaFile
{
  public:
    MediaFile();
    ~MediaFile();
    MediaFile(const MediaFile &) = delete;
    MediaFile &operator=(const MediaFile &) = delete;

    // 0, or a negative errno (-ENOENT for a share that is no longer in the list).
    int open(const std::string &path);
    void close();
    bool is_open() const
    {
        return fd_ >= 0 || file_ != nullptr || ntfs_file_ != nullptr;
    }
    bool network() const
    {
        return file_ != nullptr;
    }

    // As read(2): the bytes read, 0 at the end, a negative errno on failure.
    int read(std::uint8_t *buffer, int size);
    // As lseek(2) with SEEK_SET, SEEK_CUR or SEEK_END: the new position, or -1.
    std::int64_t seek(std::int64_t offset, int whence);
    // The file's size in bytes, or -1.
    std::int64_t size() const;

  private:
    int fd_ = -1;
    smb2_context *context_ = nullptr;
    smb2fh *file_ = nullptr;
    std::int64_t size_ = -1;
    std::int64_t position_ = 0;
    std::uint32_t max_read_ = 0;
    std::unique_ptr<HelperDisk> disk_;
    std::unique_ptr<media::NtfsVolume> volume_;
    std::unique_ptr<media::NtfsFile> ntfs_file_;

    int open_ntfs(const std::string &path);
};

} // namespace hui::ps5
