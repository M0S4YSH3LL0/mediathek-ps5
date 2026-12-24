// ps5-homebrew-ui - Player settings and their save format.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/settings.hpp"

#include "core/bytes.hpp"

#include <algorithm>

namespace hui
{

namespace
{
// Version 2 appends pin_billboard, version 3 ui_language, version 4 details_wallpaper, version
// 5 home_shelves, version 6 force_subtitles and subtitle_language, version 7 subtitle_source,
// version 8 hdr_output, version 9 audio_output, version 10 audio_language, version 11
// skip_segments and version 12 skip_credits; older files are still read (the settings they lack
// keep their defaults).
constexpr std::uint8_t kVersion = 12;
constexpr std::uint8_t kVersionWithoutPin = 1;
constexpr std::uint8_t kVersionWithoutLanguage = 2;
constexpr std::uint8_t kVersionWithoutWallpaper = 3;
constexpr std::uint8_t kVersionWithoutHomeShelves = 4;
constexpr std::uint8_t kVersionWithoutSubtitles = 5;
constexpr std::uint8_t kVersionWithoutSubtitleSource = 6;
constexpr std::uint8_t kVersionWithoutHdrOutput = 7;
constexpr std::uint8_t kVersionWithoutAudioOutput = 8;
constexpr std::uint8_t kVersionWithoutAudioLanguage = 9;
constexpr std::uint8_t kVersionWithoutSkipSegments = 10;
constexpr std::uint8_t kVersionWithoutSkipCredits = 11;
} // namespace

std::string encode_settings(const Settings &settings)
{
    bytes::Writer w;
    w.put(kVersion);
    w.put(static_cast<std::uint8_t>(settings.music_volume));
    w.put(static_cast<std::uint8_t>(settings.sfx_volume));
    w.put(static_cast<std::uint8_t>(settings.ui_volume));
    w.put_bool(settings.reduced_motion);
    w.put_bool(settings.swap_confirm);
    w.put_bool(settings.show_fps);
    w.put_bool(settings.haptics);
    w.put_bool(settings.light_bar);
    w.put(static_cast<std::uint8_t>(settings.resolution));
    w.put(static_cast<std::uint8_t>(settings.hint_size));
    w.put(static_cast<std::uint8_t>(settings.concept_index));
    w.put_bool(settings.pin_billboard);
    w.put(static_cast<std::uint8_t>(settings.ui_language));
    w.put_bool(settings.details_wallpaper);
    w.put(static_cast<std::uint8_t>(settings.home_shelves));
    w.put_bool(settings.force_subtitles);
    w.put(static_cast<std::uint8_t>(settings.subtitle_language));
    w.put(static_cast<std::uint8_t>(settings.subtitle_source));
    w.put(static_cast<std::uint8_t>(settings.hdr_output));
    w.put(static_cast<std::uint8_t>(settings.audio_output));
    w.put(static_cast<std::uint8_t>(settings.audio_language));
    w.put(static_cast<std::uint8_t>(settings.skip_segments));
    w.put(static_cast<std::uint8_t>(settings.skip_credits));
    return w.data();
}

bool decode_settings(std::string_view data, Settings *settings)
{
    bytes::Reader r(data);
    const std::uint8_t version = r.get<std::uint8_t>();
    if (version < kVersionWithoutPin || version > kVersion)
        return false;
    Settings s;
    s.music_volume = std::clamp<int>(r.get<std::uint8_t>(), 0, 10);
    s.sfx_volume = std::clamp<int>(r.get<std::uint8_t>(), 0, 10);
    s.ui_volume = std::clamp<int>(r.get<std::uint8_t>(), 0, 10);
    s.reduced_motion = r.get_bool();
    s.swap_confirm = r.get_bool();
    s.show_fps = r.get_bool();
    s.haptics = r.get_bool();
    s.light_bar = r.get_bool();
    s.resolution = std::clamp<int>(r.get<std::uint8_t>(), 0, Settings::kResolutionCount - 1);
    s.hint_size = std::clamp<int>(r.get<std::uint8_t>(), 0, 2);
    s.concept_index = r.get<std::uint8_t>();
    if (version != kVersionWithoutPin)
        s.pin_billboard = r.get_bool();
    if (version > kVersionWithoutLanguage)
        s.ui_language = std::clamp<int>(r.get<std::uint8_t>(), 0, 2);
    if (version > kVersionWithoutWallpaper)
        s.details_wallpaper = r.get_bool();
    if (version > kVersionWithoutHomeShelves)
        s.home_shelves = std::clamp<int>(r.get<std::uint8_t>(), 0, 3);
    if (version > kVersionWithoutSubtitles)
    {
        s.force_subtitles = r.get_bool();
        s.subtitle_language = std::clamp<int>(r.get<std::uint8_t>(), 0, 2);
    }
    if (version > kVersionWithoutSubtitleSource)
        s.subtitle_source = std::clamp<int>(r.get<std::uint8_t>(), 0, 2);
    if (version > kVersionWithoutHdrOutput)
        s.hdr_output = std::clamp<int>(r.get<std::uint8_t>(), 0, 1);
    if (version > kVersionWithoutAudioOutput)
        s.audio_output = std::clamp<int>(r.get<std::uint8_t>(), 0, 1);
    if (version > kVersionWithoutAudioLanguage)
        s.audio_language = std::clamp<int>(r.get<std::uint8_t>(), 0, 2);
    if (version > kVersionWithoutSkipSegments)
        s.skip_segments = std::clamp<int>(r.get<std::uint8_t>(), 0, 2);
    // Before version 12 the one setting spoke for the credits too: Off kept TheIntroDB from being
    // asked at all, so it stays off for both; the rest had the card from the credits.
    if (version > kVersionWithoutSkipCredits)
        s.skip_credits = std::clamp<int>(r.get<std::uint8_t>(), 0, 2);
    else
        s.skip_credits = s.skip_segments == 2 ? 2 : 0;
    if (!r.finished())
        return false;
    *settings = s;
    return true;
}

} // namespace hui
