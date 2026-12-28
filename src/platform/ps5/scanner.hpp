// Mediathek - Finding the movies: the helper payload that lists folders for the sandboxed app.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "media/library.hpp"

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace hui::ps5
{

// The app cannot list folders from inside its sandbox, so a small payload
// (helper/mt-scan.c) does it: the app sends it to the ELF loader (etaHEN's
// port 9021), reads the index and small art/subtitle copies back over
// 127.0.0.1:9791, and keeps them under /download0/hui.
class Scanner
{
  public:
    enum class Status : std::uint8_t
    {
        idle,
        running,
        done,
        failed,
    };

    Scanner();
    ~Scanner();
    Scanner(const Scanner &) = delete;
    Scanner &operator=(const Scanner &) = delete;

    // The index the last scan left behind, so the library is there at once.
    static bool load_cached(media::ScanResult *out);

    // Sends the payload, with `extra_roots` (the viewer's folders, as
    // media::scan_folder_roots gives them) written into it, and waits for its
    // reply on a background thread. False (with a sentence in note()) when it
    // cannot be started: the payload file is missing, or nothing answers on
    // the loader's port.
    bool start(const std::vector<std::string> &extra_roots);
    // Once per frame while running: collects the result when the worker is done.
    Status poll(float dt, media::ScanResult *out);

    const std::string &note() const
    {
        return note_;
    }

  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
    Status status_ = Status::idle;
    std::string note_;
};

} // namespace hui::ps5
