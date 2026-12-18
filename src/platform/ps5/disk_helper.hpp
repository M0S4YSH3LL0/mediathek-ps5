// Mediathek - USB disks the console does not mount, read through the disk reader payload.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "media/block_device.hpp"
#include "media/library.hpp"
#include "media/scan_folders.hpp"

#include <string>
#include <vector>

namespace hui::ps5
{

// One disk ("da0") as the disk reader (helper/mt-disk.c) serves it: a connection of its own,
// used from one thread at a time. The reader is started when it is not running (it ends 30 s
// after its last client).
class HelperDisk final : public media::BlockDevice
{
  public:
    HelperDisk() = default;
    ~HelperDisk() override;
    HelperDisk(const HelperDisk &) = delete;
    HelperDisk &operator=(const HelperDisk &) = delete;

    // 0, or a negative errno (-ECONNREFUSED when no reader could be started).
    int open(const std::string &disk);
    int read(std::uint64_t offset, std::uint8_t *buffer, std::uint32_t size) override;

  private:
    int socket_ = -1;
};

// The whole USB disks the console has ("da0", "da1"), exFAT ones too. Empty when the reader
// cannot be started (no ELF loader).
std::vector<std::string> list_disks();

struct NtfsListing
{
    media::ScanResult scan;
    int volumes = 0;
    int refused = 0; // videos left out: compressed, encrypted or too fragmented
};

// The films on every NTFS volume of every USB disk, under the usual folders and the viewer's
// named extra folders. Pictures and subtitles beside them are copied into `copy_directory`
// (as a share's are). Slow (it reads the disks): for a worker thread.
NtfsListing list_ntfs(const std::vector<media::ScanFolder> &folders,
                      const std::string &copy_directory);

} // namespace hui::ps5
