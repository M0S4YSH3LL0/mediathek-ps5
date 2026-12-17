// Mediathek - Tests for when the demuxer stops filling the sound's packet queue.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "media/audio_queue.hpp"

#include <gtest/gtest.h>

namespace
{

using hui::media::audio_queue_full;

constexpr std::size_t kMiB = 1u << 20;
constexpr std::size_t kBigFilmLimit = 4 * kMiB; // the player's limit beyond 1080p

// TrueHD in an MKV comes as 1200 access units a second, about 400 bytes each for 5.1
// (measured with FFmpeg's muxer, as mkvmerge writes it). A limit of 600 packets held
// half a second, less than the picture decoder needed for its first picture while the
// sound held its packets: the film never started.
TEST(AudioQueue, ATrueHdTrackGetsSecondsNotHalfASecond)
{
    const std::size_t per_second = 1200;
    const std::size_t three_seconds = 3 * per_second;
    EXPECT_FALSE(audio_queue_full(three_seconds, three_seconds * 400, kBigFilmLimit));
}

TEST(AudioQueue, TheByteLimitStillHolds)
{
    EXPECT_FALSE(audio_queue_full(100, kBigFilmLimit / 2, kBigFilmLimit));
    EXPECT_TRUE(audio_queue_full(100, kBigFilmLimit, kBigFilmLimit));
}

// Every queued packet costs the heap more than its payload; tiny packets in great numbers
// must not run the fixed heap out under a byte limit that sees only payloads.
TEST(AudioQueue, EachPacketCountsWithItsOwnCost)
{
    const std::size_t tiny = 20000; // 2 MB of payload, under the limit; 6 MB of bookkeeping
    ASSERT_LT(tiny * 100, kBigFilmLimit);
    EXPECT_TRUE(audio_queue_full(tiny, tiny * 100, kBigFilmLimit));
}

} // namespace
