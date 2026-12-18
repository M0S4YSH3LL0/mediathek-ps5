// Mediathek - The NTFS tests' disks: images in tests/fixtures/ntfs, read like the console's.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The images are packed by tools/pack-sparse-image.py (made by tools/make-ntfs-fixtures.sh):
// runs of 512-byte sectors that are one byte over and over, or data; the rest is zeros.

#pragma once

#include "media/block_device.hpp"

#include <gtest/gtest.h>

#include <cerrno>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace hui::test
{

class SparseImage final : public media::BlockDevice
{
  public:
    // Loads tests/fixtures/ntfs/<name>.sparse; empty (and a test failure) when it is not there.
    explicit SparseImage(const std::string &name)
    {
        const std::string path =
            std::string(HUI_SOURCE_DIR "/tests/fixtures/ntfs/") + name + ".sparse";
        std::ifstream file(path, std::ios::binary);
        const std::vector<std::uint8_t> packed((std::istreambuf_iterator<char>(file)),
                                               std::istreambuf_iterator<char>());
        const auto number = [&](std::size_t at, int bytes)
        {
            std::uint64_t value = 0;
            for (int i = 0; i < bytes; ++i)
                value |= static_cast<std::uint64_t>(packed[at + static_cast<std::size_t>(i)])
                         << (8 * i);
            return value;
        };
        if (packed.size() < 18 || std::memcmp(packed.data(), "MTSPARSE1\n", 10) != 0)
        {
            ADD_FAILURE() << "no image at " << path;
            return;
        }
        image_.assign(number(10, 8), 0);
        std::size_t at = 18;
        while (at + 13 <= packed.size())
        {
            const std::size_t first = number(at, 8) * 512;
            const std::size_t count = number(at + 8, 4) * 512;
            const std::uint8_t kind = packed[at + 12];
            at += 13;
            if (kind == 0)
            {
                std::memset(image_.data() + first, packed[at], count);
                at += 1;
            }
            else
            {
                std::memcpy(image_.data() + first, packed.data() + at, count);
                at += count;
            }
        }
    }

    int read(std::uint64_t offset, std::uint8_t *buffer, std::uint32_t size) override
    {
        ++reads_;
        // The console's helper refuses these; a reader that asks for them is wrong.
        EXPECT_EQ(offset % media::kBlockAlign, 0u);
        EXPECT_EQ(size % media::kBlockAlign, 0u);
        EXPECT_LE(size, media::kMaxBlockRead);
        if (offset % media::kBlockAlign != 0 || size % media::kBlockAlign != 0 ||
            size > media::kMaxBlockRead)
            return -EINVAL;
        if (offset >= image_.size())
            return 0;
        const std::size_t take = std::min<std::size_t>(size, image_.size() - offset);
        std::memcpy(buffer, image_.data() + offset, take);
        return static_cast<int>(take);
    }

    std::vector<std::uint8_t> &bytes()
    {
        return image_;
    }
    int reads() const
    {
        return reads_;
    }

  private:
    std::vector<std::uint8_t> image_;
    int reads_ = 0;
};

// What the fixture script writes into 512-byte block k of a patterned file.
inline std::uint8_t fixture_byte(std::uint64_t offset, int seed)
{
    return static_cast<std::uint8_t>(((offset / 512) * 7 + static_cast<std::uint64_t>(seed)) % 251 +
                                     1);
}

} // namespace hui::test
