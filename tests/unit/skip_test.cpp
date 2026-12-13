// Mediathek - Tests for the skip times of an episode: TheIntroDB's answer, the cache, the rules.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "media/skip.hpp"

#include "core/save_file.hpp"
#include "media/skip_service.hpp"

#include <gtest/gtest.h>
#include <stdlib.h>

#include <chrono>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace
{

using namespace hui::media;

constexpr const char *kAnswer =
    R"({"tvdb_id":81189,"type":"tv","season":1,"episode":1,)"
    R"("intro":[{"start_ms":228665,"end_ms":246498}],"credits":[{"start_ms":3432884,"end_ms":null}]})";

SkipTimes times_with(std::vector<SkipSegment> intro, std::vector<SkipSegment> recap,
                     std::vector<SkipSegment> credits)
{
    SkipTimes times;
    times.intro = std::move(intro);
    times.recap = std::move(recap);
    times.credits = std::move(credits);
    return times;
}

TEST(Skip, RequestNamesTheSeriesSeasonAndEpisode)
{
    EXPECT_EQ(skip_request(1396, 1, 2).url,
              "https://api.theintrodb.org/v4/media?tmdb_id=1396&season=1&episode=2");
    EXPECT_TRUE(skip_request(1396, 1, 2).headers.empty());
}

TEST(Skip, ParsesTheServicesAnswer)
{
    SkipTimes t;
    ASSERT_TRUE(parse_skip_answer(kAnswer, &t));
    ASSERT_EQ(t.intro.size(), 1u);
    EXPECT_DOUBLE_EQ(t.intro[0].start, 228.665);
    EXPECT_DOUBLE_EQ(t.intro[0].end, 246.498);
    ASSERT_EQ(t.credits.size(), 1u);
    EXPECT_DOUBLE_EQ(t.credits[0].start, 3432.884);
    EXPECT_LT(t.credits[0].end, 0.0);
    EXPECT_TRUE(t.recap.empty());
    EXPECT_FALSE(t.empty());
}

TEST(Skip, ANullStartIsTheBeginningAndAnIntroWithoutEndIsDropped)
{
    SkipTimes t;
    ASSERT_TRUE(parse_skip_answer(R"({"recap":[{"start_ms":null,"end_ms":40000}],)"
                                  R"("intro":[{"start_ms":60000,"end_ms":null}]})",
                                  &t));
    ASSERT_EQ(t.recap.size(), 1u);
    EXPECT_DOUBLE_EQ(t.recap[0].start, 0.0);
    EXPECT_DOUBLE_EQ(t.recap[0].end, 40.0);
    EXPECT_TRUE(t.intro.empty());
}

TEST(Skip, ASegmentEndingBeforeItStartsIsDropped)
{
    SkipTimes t;
    ASSERT_TRUE(parse_skip_answer(R"({"intro":[{"start_ms":90000,"end_ms":30000}]})", &t));
    EXPECT_TRUE(t.intro.empty());
}

TEST(Skip, ThePreviewKindIsIgnored)
{
    SkipTimes t;
    ASSERT_TRUE(parse_skip_answer(R"({"preview":[{"start_ms":1680000,"end_ms":1740000}]})", &t));
    EXPECT_TRUE(t.empty());
}

TEST(Skip, JunkAndTheNoDataAnswerAreNotTimes)
{
    SkipTimes t;
    EXPECT_FALSE(parse_skip_answer("<html>", &t));
    EXPECT_FALSE(parse_skip_answer("[1,2]", &t));
    // The 404 body parses as an object with no segments: that is "has none".
    EXPECT_TRUE(parse_skip_answer(
        R"({"error":"no submissions for this media","code":"no_submissions"})", &t));
    EXPECT_TRUE(t.empty());
}

TEST(Skip, TheCacheFileKeepsEverything)
{
    SkipTimes t = times_with({{228.665, 246.498}}, {{0.0, 40.0}}, {{3432.884, -1.0}});
    t.fetched = 1700000000;
    const std::string text = encode_skip(t);
    EXPECT_EQ(text, "skip 1 1700000000\nintro 228.665 246.498\nrecap 0 40\ncredits 3432.884 -\n");
    SkipTimes back;
    ASSERT_TRUE(decode_skip(text, &back));
    EXPECT_EQ(back.fetched, 1700000000);
    ASSERT_EQ(back.intro.size(), 1u);
    EXPECT_DOUBLE_EQ(back.intro[0].start, 228.665);
    EXPECT_DOUBLE_EQ(back.intro[0].end, 246.498);
    ASSERT_EQ(back.recap.size(), 1u);
    EXPECT_DOUBLE_EQ(back.recap[0].start, 0.0);
    EXPECT_DOUBLE_EQ(back.recap[0].end, 40.0);
    ASSERT_EQ(back.credits.size(), 1u);
    EXPECT_DOUBLE_EQ(back.credits[0].start, 3432.884);
    EXPECT_LT(back.credits[0].end, 0.0);
}

TEST(Skip, AnEmptyCacheFileMeansNone)
{
    SkipTimes t;
    ASSERT_TRUE(decode_skip("skip 1 5\n", &t));
    EXPECT_TRUE(t.empty());
    EXPECT_EQ(t.fetched, 5);
}

TEST(Skip, ACacheFileOfAnotherVersionIsRefused)
{
    SkipTimes t;
    EXPECT_FALSE(decode_skip("skip 2 5\n", &t));
    EXPECT_FALSE(decode_skip("", &t));
    EXPECT_FALSE(decode_skip("skip 1 5\nintro x y\n", &t));
}

TEST(Skip, SkipAtFindsTheSegmentThePositionIsIn)
{
    const SkipTimes t = times_with({{60.0, 105.0}}, {{0.0, 40.0}}, {});
    const auto at = [&](double position) { return skip_at(t, position, 2700.0); };
    ASSERT_TRUE(at(10.0));
    EXPECT_EQ(at(10.0)->kind, SkipKind::recap);
    EXPECT_DOUBLE_EQ(at(10.0)->segment.end, 40.0);
    ASSERT_TRUE(at(70.0));
    EXPECT_EQ(at(70.0)->kind, SkipKind::intro);
    EXPECT_FALSE(at(50.0));
    EXPECT_FALSE(at(104.0)); // its last 2 s
    EXPECT_FALSE(at(39.0));
}

TEST(Skip, SkipAtIgnoresShortSegments)
{
    const SkipTimes t = times_with({{60.0, 64.0}}, {}, {});
    EXPECT_FALSE(skip_at(t, 61.0, 2700.0));
}

TEST(Skip, SkipAtIgnoresSegmentsEndingPastTheFile)
{
    EXPECT_FALSE(skip_at(times_with({{60.0, 2700.0}}, {}, {}), 100.0, 2700.0));
    EXPECT_FALSE(skip_at(times_with({{60.0, 3000.0}}, {}, {}), 100.0, 2700.0));
}

TEST(Skip, CreditsStartIsTheLastSegmentThatRunsToTheEnd)
{
    EXPECT_DOUBLE_EQ(credits_start(times_with({}, {}, {{2580.0, -1.0}}), 2700.0), 2580.0);
    EXPECT_DOUBLE_EQ(credits_start(times_with({}, {}, {{2580.0, 2695.0}}), 2700.0), 2580.0);
    EXPECT_DOUBLE_EQ(credits_start(times_with({}, {}, {{2400.0, 2500.0}, {2600.0, -1.0}}), 2700.0),
                     2600.0);
    // A scene follows these credits: they are not the end credits.
    EXPECT_DOUBLE_EQ(credits_start(times_with({}, {}, {{2400.0, 2500.0}}), 2700.0), -1.0);
    EXPECT_DOUBLE_EQ(credits_start(times_with({}, {}, {}), 2700.0), -1.0);
}

TEST(Skip, CreditsStartIgnoresTimesPastTheFile)
{
    EXPECT_DOUBLE_EQ(credits_start(times_with({}, {}, {{2800.0, -1.0}}), 2700.0), -1.0);
}

TEST(Skip, EmptyAnswersAreAskedAgainSoonerThanFoundOnes)
{
    constexpr std::int64_t kDay = 86400;
    SkipTimes none;
    EXPECT_FALSE(skip_stale(none, 7 * kDay - 1));
    EXPECT_TRUE(skip_stale(none, 7 * kDay));
    const SkipTimes found = times_with({{60.0, 105.0}}, {}, {});
    EXPECT_FALSE(skip_stale(found, 7 * kDay));
    EXPECT_FALSE(skip_stale(found, 60 * kDay - 1));
    EXPECT_TRUE(skip_stale(found, 60 * kDay));
}

// ---- the service

std::string temp_directory()
{
    char pattern[] = "/tmp/mediathek-skip-XXXXXX";
    EXPECT_NE(mkdtemp(pattern), nullptr);
    return pattern;
}

// Plays TheIntroDB: answers every request with `body`, or fails with `error` when it is set.
struct FakeIntroDb
{
    std::mutex mutex;
    std::string body = kAnswer;
    std::string error;
    std::vector<std::string> urls;
    std::size_t max_bytes = 0;

    HttpGet get()
    {
        return [this](const Request &request, std::size_t max, std::string *out, std::string *why)
        {
            const std::lock_guard<std::mutex> lock(mutex);
            urls.push_back(request.url);
            max_bytes = max;
            if (!error.empty())
            {
                *why = error;
                return false;
            }
            *out = body;
            return true;
        };
    }
    std::size_t calls()
    {
        const std::lock_guard<std::mutex> lock(mutex);
        return urls.size();
    }
};

SkipService::Lookup wait_for(const SkipService &service, const std::string &id)
{
    SkipService::Lookup lookup = service.peek(id);
    for (int i = 0; i < 400 && lookup.state == SkipService::State::pending; ++i)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
        lookup = service.peek(id);
    }
    return lookup;
}

std::int64_t fixed_clock()
{
    return 1700000000;
}

TEST(SkipService, AFoundAnswerIsReadyAndKeptOnDisk)
{
    const std::string dir = temp_directory();
    FakeIntroDb web;
    {
        SkipService service(web.get(), dir, fixed_clock, 0.0);
        service.request("e1", 1396, 1, 2);
        const SkipService::Lookup lookup = wait_for(service, "e1");
        ASSERT_EQ(lookup.state, SkipService::State::ready);
        ASSERT_TRUE(lookup.times);
        EXPECT_EQ(lookup.times->intro.size(), 1u);
        ASSERT_EQ(web.calls(), 1u);
        EXPECT_EQ(web.urls[0], skip_request(1396, 1, 2).url);
    }
    std::string text;
    ASSERT_TRUE(hui::save::read_file(dir + "/e1.skip", &text));
    // A later start finds it on disk and asks nothing.
    FakeIntroDb down;
    down.error = "Connection refused";
    SkipService again(down.get(), dir, fixed_clock, 0.0);
    again.request("e1", 1396, 1, 2);
    EXPECT_EQ(wait_for(again, "e1").state, SkipService::State::ready);
    EXPECT_EQ(down.calls(), 0u);
}

TEST(SkipService, NoSubmissionsIsStoredAsNone)
{
    const std::string dir = temp_directory();
    FakeIntroDb web;
    web.error = "Server returned 404 Not Found";
    SkipService service(web.get(), dir, fixed_clock, 0.0);
    service.request("e1", 1396, 1, 2);
    EXPECT_EQ(wait_for(service, "e1").state, SkipService::State::none);
    std::string text;
    ASSERT_TRUE(hui::save::read_file(dir + "/e1.skip", &text));
    SkipTimes stored;
    ASSERT_TRUE(decode_skip(text, &stored));
    EXPECT_TRUE(stored.empty());
    EXPECT_EQ(stored.fetched, fixed_clock());
    service.request("e1", 1396, 1, 2);
    EXPECT_EQ(wait_for(service, "e1").state, SkipService::State::none);
    EXPECT_EQ(web.calls(), 1u);
}

TEST(SkipService, AStaleFileIsAskedAgain)
{
    const std::string dir = temp_directory();
    ASSERT_EQ(hui::save::write_atomic(dir + "/e1.skip", "skip 1 0\n"), "");
    FakeIntroDb web;
    SkipService service(web.get(), dir, [] { return std::int64_t{8 * 86400}; }, 0.0);
    service.request("e1", 1396, 1, 2);
    EXPECT_EQ(wait_for(service, "e1").state, SkipService::State::ready);
    EXPECT_EQ(web.calls(), 1u);
}

TEST(SkipService, ARefusalIsNotStoredAndCanBeAskedAgain)
{
    const std::string dir = temp_directory();
    FakeIntroDb web;
    // What FFmpeg says for a 429.
    web.error = "Server returned 4XX Client Error, but not one of 40{0,1,3,4}";
    SkipService service(web.get(), dir, fixed_clock, 0.0);
    service.request("e1", 1396, 1, 2);
    EXPECT_EQ(wait_for(service, "e1").state, SkipService::State::none);
    std::string text;
    EXPECT_FALSE(hui::save::read_file(dir + "/e1.skip", &text));
    service.request("e1", 1396, 1, 2);
    wait_for(service, "e1");
    EXPECT_EQ(web.calls(), 2u);
}

TEST(SkipService, NothingIsAskedWithoutNumbers)
{
    FakeIntroDb web;
    SkipService service(web.get(), temp_directory(), fixed_clock, 0.0);
    service.request("a", 0, 1, 2);
    service.request("b", 1396, 0, 2);
    service.request("c", 1396, 1, 0);
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    EXPECT_EQ(web.calls(), 0u);
    EXPECT_EQ(service.peek("a").state, SkipService::State::unknown);
    EXPECT_EQ(service.peek("b").state, SkipService::State::unknown);
    EXPECT_EQ(service.peek("c").state, SkipService::State::unknown);
}

TEST(SkipService, AnEpisodeAskedTwiceIsFetchedOnce)
{
    FakeIntroDb web;
    SkipService service(web.get(), temp_directory(), fixed_clock, 0.0);
    service.request("e1", 1396, 1, 2);
    service.request("e1", 1396, 1, 2);
    EXPECT_EQ(wait_for(service, "e1").state, SkipService::State::ready);
    EXPECT_EQ(web.calls(), 1u);
}

TEST(SkipService, AnAnswerTooLargeIsRefused)
{
    FakeIntroDb web;
    SkipService service(web.get(), temp_directory(), fixed_clock, 0.0);
    service.request("e1", 1396, 1, 2);
    wait_for(service, "e1");
    EXPECT_EQ(web.max_bytes, 64u * 1024u);
}

TEST(SkipService, EachFetchIsLoggedOnce)
{
    const std::string dir = temp_directory();
    std::mutex mutex;
    std::vector<std::string> lines;
    const SkipService::Log log = [&](const std::string &line)
    {
        const std::lock_guard<std::mutex> lock(mutex);
        lines.push_back(line);
    };
    FakeIntroDb web;
    {
        SkipService service(web.get(), dir, fixed_clock, 0.0, log);
        service.request("e1", 1396, 1, 2);
        wait_for(service, "e1");
    }
    {
        SkipService service(web.get(), dir, fixed_clock, 0.0, log);
        service.request("e1", 1396, 1, 2);
        wait_for(service, "e1");
    }
    ASSERT_EQ(lines.size(), 1u);
    EXPECT_EQ(lines[0], "[HUI] skip: s1e2 intro 1 recap 0 credits 1");
}

} // namespace
