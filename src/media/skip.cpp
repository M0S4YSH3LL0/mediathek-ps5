// Mediathek - The parts of an episode to skip (intro, recap) and where its end credits start.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "media/skip.hpp"

#include "core/json.hpp"

#include <cstdio>
#include <cstdlib>
#include <string>

namespace hui::media
{

namespace
{

constexpr const char *kApi = "https://api.theintrodb.org/v4/media";
constexpr std::int64_t kDay = 86400;

// A time in milliseconds from the answer; false for null or anything that is not a number.
bool milliseconds(const json::Value *value, double *seconds)
{
    if (value == nullptr || value->kind != json::Value::Kind::number || value->number < 0.0)
        return false;
    *seconds = value->number / 1000.0;
    return true;
}

// One kind's list. `open_end`: a segment may run to the end of the file (credits); an intro
// or recap without an end has nowhere to skip to and is left out.
std::vector<SkipSegment> read_kind(const json::Value &root, std::string_view name, bool open_end)
{
    std::vector<SkipSegment> out;
    const json::Value *list = root.get(name);
    if (list == nullptr || list->kind != json::Value::Kind::array)
        return out;
    for (const json::Value &item : list->items)
    {
        if (item.kind != json::Value::Kind::object)
            continue;
        SkipSegment segment;
        if (!milliseconds(item.get("start_ms"), &segment.start))
            segment.start = 0.0; // null: from the start of the file
        if (!milliseconds(item.get("end_ms"), &segment.end))
        {
            if (!open_end)
                continue;
            segment.end = -1.0;
        }
        else if (segment.end <= segment.start)
        {
            continue;
        }
        out.push_back(segment);
    }
    return out;
}

// A time as the cache writes it: milliseconds exact, without trailing zeros.
std::string seconds_text(double seconds)
{
    char text[32];
    std::snprintf(text, sizeof(text), "%.3f", seconds);
    std::string out = text;
    while (!out.empty() && out.back() == '0')
        out.pop_back();
    if (!out.empty() && out.back() == '.')
        out.pop_back();
    return out;
}

bool parse_seconds(const std::string &text, double *out)
{
    if (text == "-")
    {
        *out = -1.0;
        return true;
    }
    char *end = nullptr;
    const double value = std::strtod(text.c_str(), &end);
    if (text.empty() || end == nullptr || *end != '\0' || !(value >= 0.0))
        return false;
    *out = value;
    return true;
}

bool usable(const SkipSegment &segment, double duration)
{
    return segment.end - segment.start >= kSkipMinLength &&
           (duration <= 0.0 || segment.end < duration);
}

} // namespace

Request skip_request(int tmdb_id, int season, int episode)
{
    Request request;
    request.url = std::string(kApi) + "?tmdb_id=" + std::to_string(tmdb_id) +
                  "&season=" + std::to_string(season) + "&episode=" + std::to_string(episode);
    return request;
}

bool parse_skip_answer(std::string_view json_text, SkipTimes *out)
{
    json::Value root;
    if (!json::parse(json_text, &root) || root.kind != json::Value::Kind::object)
        return false;
    *out = SkipTimes();
    out->intro = read_kind(root, "intro", false);
    out->recap = read_kind(root, "recap", false);
    out->credits = read_kind(root, "credits", true);
    return true;
}

std::string encode_skip(const SkipTimes &times)
{
    std::string out = "skip 1 " + std::to_string(times.fetched) + "\n";
    const auto put = [&out](const char *kind, const std::vector<SkipSegment> &segments)
    {
        for (const SkipSegment &segment : segments)
            out += std::string(kind) + " " + seconds_text(segment.start) + " " +
                   (segment.end < 0.0 ? std::string("-") : seconds_text(segment.end)) + "\n";
    };
    put("intro", times.intro);
    put("recap", times.recap);
    put("credits", times.credits);
    return out;
}

bool decode_skip(std::string_view text, SkipTimes *out)
{
    SkipTimes times;
    bool header = false;
    std::size_t at = 0;
    while (at < text.size())
    {
        std::size_t end = text.find('\n', at);
        if (end == std::string_view::npos)
            end = text.size();
        const std::string line(text.substr(at, end - at));
        at = end + 1;
        if (line.empty())
            continue;
        char kind[16] = {};
        char first[32] = {};
        char second[32] = {};
        if (!header)
        {
            long long fetched = 0;
            int version = 0;
            if (std::sscanf(line.c_str(), "%15s %d %lld", kind, &version, &fetched) != 3 ||
                std::string(kind) != "skip" || version != 1)
                return false;
            times.fetched = fetched;
            header = true;
            continue;
        }
        SkipSegment segment;
        if (std::sscanf(line.c_str(), "%15s %31s %31s", kind, first, second) != 3 ||
            !parse_seconds(first, &segment.start) || !parse_seconds(second, &segment.end) ||
            segment.start < 0.0)
            return false;
        const std::string name = kind;
        if (name == "intro")
            times.intro.push_back(segment);
        else if (name == "recap")
            times.recap.push_back(segment);
        else if (name == "credits")
            times.credits.push_back(segment);
        else
            return false;
    }
    if (!header)
        return false;
    *out = std::move(times);
    return true;
}

std::optional<SkipHit> skip_at(const SkipTimes &times, double position, double duration)
{
    const auto find = [&](SkipKind kind,
                          const std::vector<SkipSegment> &segments) -> std::optional<SkipHit>
    {
        for (const SkipSegment &segment : segments)
            if (usable(segment, duration) && position >= segment.start &&
                position < segment.end - kSkipHideBeforeEnd)
                return SkipHit{kind, segment};
        return std::nullopt;
    };
    if (std::optional<SkipHit> recap = find(SkipKind::recap, times.recap))
        return recap;
    return find(SkipKind::intro, times.intro);
}

double credits_start(const SkipTimes &times, double duration)
{
    double found = -1.0;
    for (const SkipSegment &segment : times.credits)
    {
        if (duration > 0.0 && segment.start >= duration)
            continue;
        const bool to_the_end = segment.end < 0.0 || segment.end >= duration - kCreditsEndSlack;
        if (to_the_end && segment.start > found)
            found = segment.start;
    }
    return found;
}

bool skip_stale(const SkipTimes &times, std::int64_t now)
{
    const std::int64_t days = times.empty() ? kSkipEmptyDays : kSkipFoundDays;
    return now - times.fetched >= days * kDay;
}

} // namespace hui::media
