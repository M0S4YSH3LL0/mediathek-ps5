// Mediathek - What a screen needs from the media side: library, art, resume points, player.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "core/i18n.hpp"
#include "media/info_service.hpp"
#include "media/library.hpp"
#include "media/network_share.hpp"
#include "media/player.hpp"
#include "media/poster_cache.hpp"
#include "media/progress.hpp"
#include "media/scan_folders.hpp"
#include "media/skip_service.hpp"

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace hui::media
{

// Owned by the platform layer (main.cpp, the snapshot tool, the tests); the
// screen only borrows it through app::Context.
struct Services
{
    Library library;
    ProgressStore progress;
    PosterCache *posters = nullptr;
    Player *player = nullptr;
    // The screen goes out as HDR10 now: the platform draws the playing film's picture itself
    // (app::Frame::video) and the screen leaves its place clear. Set by the platform.
    bool hdr_output = false;
    // The app opens with the wordmark intro (the console and the preview); tests leave it off
    // so the design takes input from its first frame.
    bool launch_intro = false;
    // Picks the intro's slogan (modulo their number): the time at start on the console, so each
    // start may show another; fixed in the preview, so its pictures stay the same.
    std::uint32_t intro_seed = 0;
    // Fetches an episode's intro, recap and credits times from TheIntroDB. Null where there is
    // no network; episodes then have no skip button.
    SkipService *skips = nullptr;
    // TMDB's number for a series (by its id), 0 when it is not known. Null without TMDB.
    std::function<int(const std::string &show_id)> show_tmdb_id;
    // Reads what a file contains (codecs, length, languages) for the details page.
    // Null where nothing can read a file; the page then shows what the names say.
    InfoService *info = nullptr;

    // Bumped whenever `library` is replaced, so a screen rebuilds its shelves.
    std::uint32_t revision = 1;
    // A scan is under way (the helper payload is listing the drives).
    bool scanning = false;
    // Asks the platform to close the app. Null where closing makes no sense.
    std::function<void()> quit;
    // Asks the platform to scan again. Null when scanning is not possible.
    std::function<void()> rescan;
    // The folders scanned besides the default ones (Settings > Library), as
    // clean_scan_folder() leaves them: a path, or a name looked for on every drive, and what
    // each holds.
    std::vector<ScanFolder> scan_folders;
    // Keeps `scan_folders` after the screen changed them and scans again (after the scan
    // that is running, if one is). Null where they cannot be kept.
    std::function<void()> scan_folders_changed;
    // Folders on a NAS or a computer, reached over SMB (Settings > Library).
    std::vector<NetworkShare> network_shares;
    // Keeps `network_shares` after the screen changed them and lists them again. Null where
    // they cannot be kept.
    std::function<void()> network_shares_changed;
    // Lists a share before the viewer adds it; the answer arrives in `share_check`. Null where
    // there is no network.
    std::function<void(const NetworkShare &share)> check_share;
    // Set by the platform when the answer to check_share is in; the screen reads it and
    // clears the flag.
    bool share_checked = false;
    ShareListing share_check;
    // Why each share's last listing failed, by its place in `network_shares`; "" when it did
    // not, or when it has not been listed yet.
    std::vector<std::string> share_problems;
    // Set by the platform when a share did not answer in a scan: the screen says it once and
    // clears it.
    std::string share_note;
    // Fetches this movie's cover and wallpaper again. Null without a cover service.
    // Returns "" once started, else a sentence for the screen about why not.
    std::function<std::string(const std::string &id)> refetch_cover;
    // What stops the covers coming ("No TMDB_API_KEY in mediathek.env"), or "".
    std::string cover_note;
    // Cover jobs not yet finished, the running one included. The platform sets it every frame;
    // the screen counts a reload's progress with it.
    std::size_t cover_jobs = 0;
    // The language "automatic" means in Settings: the console's, or UI_LANGUAGE's.
    i18n::Language automatic_language = i18n::Language::english;
    // Set by the platform when a scan finished: how many movies it found, -1 when there is
    // nothing to announce. The screen says it (if the viewer wants debug messages) and resets it.
    int scan_found = -1;
    // One line about the scan for the empty screen: "Waiting for the ELF loader".
    std::string scan_note;
    // Wall-clock seconds since the epoch; resume points are stamped with it.
    std::function<std::int64_t()> clock;

    std::int64_t now() const
    {
        return clock ? clock() : 0;
    }
};

} // namespace hui::media
