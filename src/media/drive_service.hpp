// Mediathek - Lists the drives the console does not mount (NTFS) in the background.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "media/library.hpp"

#include <functional>
#include <memory>

namespace hui::media
{

// Reading a disk through the helper takes seconds; the frame loop must not wait for it. One
// thread runs one listing at a time.
class DriveService
{
  public:
    using Job = std::function<ScanResult()>;

    DriveService();
    ~DriveService();
    DriveService(const DriveService &) = delete;
    DriveService &operator=(const DriveService &) = delete;

    // Runs `job` on the worker. One asked for while another runs follows it; one already waiting
    // is replaced, as only the newest folders matter.
    void scan(Job job);
    // True while a listing is waiting or under way.
    bool scanning() const;
    // The newest finished listing, once. False until then, and while a newer one is to come.
    bool take(ScanResult *out);

  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace hui::media
