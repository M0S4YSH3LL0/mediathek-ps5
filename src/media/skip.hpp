// Mediathek - The parts of an episode to skip (intro, recap) and where its end credits start.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "media/tmdb.hpp"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace hui::media
{

// A stretch of the file in seconds; `end` < 0 means the end of the file.
struct SkipSegment
{
    double start = 0.0;
    double end = -1.0;
};

// What TheIntroDB knows about one episode. Its "preview" kind (a look at the next episode) is
// not kept: nothing here uses it.
struct SkipTimes
{
    std::vector<SkipSegment> intro;
    std::vector<SkipSegment> recap;
    std::vector<SkipSegment> credits;
    std::int64_t fetched = 0; // unix seconds of the answer
    bool empty() const
    {
        return intro.empty() && recap.empty() && credits.empty();
    }
};

enum class SkipKind : unsigned char
{
    intro,
    recap,
};

struct SkipHit
{
    SkipKind kind = SkipKind::intro;
    SkipSegment segment;
};

// A segment shorter than this is not worth a button.
constexpr double kSkipMinLength = 5.0;
// The button leaves this long before its segment ends: pressing it then would skip nothing.
constexpr double kSkipHideBeforeEnd = 2.0;
// Credits that end this close to the end of the file are the end credits.
constexpr double kCreditsEndSlack = 10.0;
// An episode TheIntroDB had nothing for is asked again after this many days, one it had
// times for after the second (the community corrects times).
constexpr std::int64_t kSkipEmptyDays = 7;
constexpr std::int64_t kSkipFoundDays = 60;

// TheIntroDB's times for an episode, by the series' TMDB number. No key: the anonymous limits
// (30 requests per 10 s, 5000 a day) are far above one request per episode started.
Request skip_request(int tmdb_id, int season, int episode);
// Reads TheIntroDB's answer. False when it is no JSON object. An object without segments
// (the body of its 404) is an answer with nothing in it.
bool parse_skip_answer(std::string_view json, SkipTimes *out);

// The cache file: "skip 1 <fetched>", then "<kind> <start> <end or ->" per segment.
std::string encode_skip(const SkipTimes &times);
bool decode_skip(std::string_view text, SkipTimes *out);

// The recap or intro the position is in, when it is worth a button there; else nothing. A
// segment that ends at or past the file's end belongs to another cut of the episode.
std::optional<SkipHit> skip_at(const SkipTimes &times, double position, double duration);
// Where the end credits start, or -1 when the times have none for this file.
double credits_start(const SkipTimes &times, double duration);
// Whether the times are old enough to ask TheIntroDB again.
bool skip_stale(const SkipTimes &times, std::int64_t now);

} // namespace hui::media
