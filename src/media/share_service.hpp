// Mediathek - Lists the network shares in the background: a scan of all, a check of a new one.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "media/network_share.hpp"

#include <functional>
#include <memory>
#include <vector>

namespace hui::media
{

// A worker thread that lists one share at a time: a NAS that has to wake up, or a server that
// does not answer, holds it for seconds, never the frame thread. The platform gives it the
// lister (libsmb2 on the console); the frame thread starts jobs and takes their answers.
class ShareService
{
  public:
    using Lister = std::function<ShareListing(const NetworkShare &share)>;

    explicit ShareService(Lister lister);
    ~ShareService();
    ShareService(const ShareService &) = delete;
    ShareService &operator=(const ShareService &) = delete;

    // Lists every share, in order. A scan asked for while one runs follows it; one already
    // waiting is replaced, as only the newest list of shares matters.
    void scan(std::vector<NetworkShare> shares);
    // Lists one share the viewer is about to add, ahead of a waiting scan.
    void check(NetworkShare share);

    // True while a scan is waiting or under way.
    bool scanning() const;
    // The listings of a finished scan, one per share in the order given. False until then.
    bool take_scan(std::vector<ShareListing> *out);
    // The listing of a finished check. False until then.
    bool take_check(ShareListing *out);

  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace hui::media
