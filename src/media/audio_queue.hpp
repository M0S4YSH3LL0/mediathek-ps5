// Mediathek - When the demuxer stops filling the sound's packet queue.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <cstddef>

namespace hui::media
{

// What a queued packet costs the heap beside its payload: the AVPacket, its buffer's
// reference and header, the payload's padding, the allocator's headers and the queue's
// entry. A little on the high side, as the heap is fixed.
constexpr std::size_t kPacketOverhead = 320;

// Whether the sound's queue holds enough. Limited by memory, not by a count of packets:
// a count is a different length of time for every codec. 600 packets were 19 s of AC-3
// and half a second of TrueHD (1200 a second in an MKV), too little for the picture's
// first decode while the sound waits for it, and the film never started.
constexpr bool audio_queue_full(std::size_t packets, std::size_t bytes, std::size_t limit)
{
    return bytes + packets * kPacketOverhead >= limit;
}

} // namespace hui::media
