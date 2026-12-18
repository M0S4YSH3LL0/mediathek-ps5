// Mediathek - A disk read in raw blocks: how the NTFS reader reaches a drive the console does not
// mount. Copyright (C) 2026 BlackBearReloaded SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <cstdint>

namespace hui::media
{

// A raw disk takes sector-aligned reads only, and a USB drive's sectors are 512 bytes or 4 KiB:
// 4 KiB alignment suits both. The helper payload that serves the console's disks
// (helper/mt-disk.c) refuses anything else, and so does the tests' image.
inline constexpr std::uint32_t kBlockAlign = 4096;
// The most one read asks for: the helper's buffer is this plus one block.
inline constexpr std::uint32_t kMaxBlockRead = 1u << 20;

class BlockDevice
{
  public:
    virtual ~BlockDevice() = default;
    // `size` bytes at `offset`, both multiples of kBlockAlign, size at most kMaxBlockRead. The
    // bytes read (fewer at the end of the disk, 0 past it), or a negative errno.
    virtual int read(std::uint64_t offset, std::uint8_t *buffer, std::uint32_t size) = 0;
};

} // namespace hui::media
