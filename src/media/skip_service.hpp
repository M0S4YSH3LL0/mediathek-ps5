// Mediathek - Fetches an episode's skip times from TheIntroDB in the background and keeps them.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "media/skip.hpp"

#include <cstdint>
#include <functional>
#include <memory>
#include <string>

namespace hui::media
{

// A worker thread that asks TheIntroDB for one episode at a time and keeps each answer in
// `directory` as <episode id>.skip, so an episode is asked about once and not on every start.
// The frame thread asks (request) and looks (peek); it never waits for the network.
class SkipService
{
  public:
    enum class State : unsigned char
    {
        unknown, // never asked for, or nothing to ask with
        pending, // queued or being fetched
        ready,   // times are there
        none,    // TheIntroDB has nothing for it, or the request failed
    };
    struct Lookup
    {
        State state = State::unknown;
        std::shared_ptr<const SkipTimes> times; // set when ready
    };
    using Clock = std::function<std::int64_t()>;
    using Log = std::function<void(const std::string &line)>;

    // `backoff_seconds`: the pause after TheIntroDB refused a request as too many (FFmpeg's
    // HTTP error gives no body, so its retry_after cannot be read). `log` gets one line per
    // fetch, on the worker thread.
    SkipService(HttpGet get, std::string directory, Clock clock, double backoff_seconds = 10.0,
                Log log = {});
    ~SkipService();
    SkipService(const SkipService &) = delete;
    SkipService &operator=(const SkipService &) = delete;

    // Starts fetching this episode's times unless they are known, fresh, or under way. Nothing
    // is asked without the series' TMDB number, for a special (season 0: TheIntroDB numbers
    // them as TVDB does, which often differs from TMDB) or for an episode without a number.
    // The newest request is served first: the episode that just started matters most.
    void request(const std::string &episode_id, int tmdb_id, int season, int episode);
    Lookup peek(const std::string &episode_id) const;

  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace hui::media
