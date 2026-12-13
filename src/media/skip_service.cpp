// Mediathek - Fetches an episode's skip times from TheIntroDB in the background and keeps them.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "media/skip_service.hpp"

#include "core/save_file.hpp"

#include <cmath>
#include <deque>
#include <map>
#include <pthread.h>
#include <time.h>
#include <utility>

namespace hui::media
{

namespace
{
// An answer lists a few segments; anything near this size is not one.
constexpr std::size_t kMaxAnswer = 64 * 1024;
constexpr std::size_t kMaxCacheFile = 16 * 1024;

struct Job
{
    std::string id;
    int tmdb_id = 0;
    int season = 0;
    int episode = 0;
};

std::string counts(const SkipTimes &times)
{
    return "intro " + std::to_string(times.intro.size()) + " recap " +
           std::to_string(times.recap.size()) + " credits " + std::to_string(times.credits.size());
}
} // namespace

struct SkipService::Impl
{
    Impl(HttpGet g, std::string dir, Clock c, double backoff, Log l)
        : get(std::move(g)), directory(std::move(dir)), clock(std::move(c)),
          backoff_seconds(backoff), log(std::move(l))
    {
        save::ensure_directory(directory);
        pthread_mutex_init(&mutex, nullptr);
        pthread_cond_init(&wake, nullptr);
        pthread_create(&thread, nullptr, &Impl::run, this);
    }
    ~Impl()
    {
        pthread_mutex_lock(&mutex);
        stop = true;
        pthread_cond_signal(&wake);
        pthread_mutex_unlock(&mutex);
        pthread_join(thread, nullptr);
        pthread_cond_destroy(&wake);
        pthread_mutex_destroy(&mutex);
    }

    static void *run(void *self)
    {
        static_cast<Impl *>(self)->loop();
        return nullptr;
    }

    std::string cache_path(const std::string &id) const
    {
        return directory + "/" + id + ".skip";
    }

    // Waits out a refusal; false when the service is being stopped. Called with the mutex held.
    bool wait_backoff()
    {
        while (!stop && backoff_until.tv_sec != 0)
        {
            timespec now{};
            clock_gettime(CLOCK_REALTIME, &now);
            if (now.tv_sec > backoff_until.tv_sec ||
                (now.tv_sec == backoff_until.tv_sec && now.tv_nsec >= backoff_until.tv_nsec))
                backoff_until = timespec{};
            else
                pthread_cond_timedwait(&wake, &mutex, &backoff_until);
        }
        return !stop;
    }

    void start_backoff()
    {
        if (backoff_seconds <= 0.0)
            return;
        timespec until{};
        clock_gettime(CLOCK_REALTIME, &until);
        const double whole = std::floor(backoff_seconds);
        until.tv_sec += static_cast<time_t>(whole);
        until.tv_nsec += static_cast<long>((backoff_seconds - whole) * 1e9);
        if (until.tv_nsec >= 1000000000L)
        {
            until.tv_sec += 1;
            until.tv_nsec -= 1000000000L;
        }
        backoff_until = until;
    }

    // The answer on disk, when there is one young enough to trust.
    bool cached(const std::string &id, SkipTimes *out) const
    {
        std::string text;
        return save::read_file(cache_path(id), &text, kMaxCacheFile) && decode_skip(text, out) &&
               !skip_stale(*out, clock());
    }

    void loop()
    {
        for (;;)
        {
            pthread_mutex_lock(&mutex);
            while (!stop && queue.empty())
                pthread_cond_wait(&wake, &mutex);
            if (stop)
            {
                pthread_mutex_unlock(&mutex);
                return;
            }
            const Job job = std::move(queue.front());
            queue.pop_front();
            pthread_mutex_unlock(&mutex);

            auto times = std::make_shared<SkipTimes>();
            bool stored = cached(job.id, times.get());
            if (!stored)
            {
                pthread_mutex_lock(&mutex);
                const bool going = wait_backoff();
                pthread_mutex_unlock(&mutex);
                if (!going)
                    return;
                stored = fetch(job, times.get());
            }

            pthread_mutex_lock(&mutex);
            Entry &entry = entries[job.id];
            entry.stored = stored;
            if (stored && !times->empty())
            {
                entry.state = State::ready;
                entry.times = std::move(times);
            }
            else
            {
                entry.state = State::none;
            }
            pthread_mutex_unlock(&mutex);
        }
    }

    // Asks TheIntroDB; true when an answer (with times or without) was kept on disk.
    bool fetch(const Job &job, SkipTimes *times)
    {
        const std::string label =
            "[HUI] skip: s" + std::to_string(job.season) + "e" + std::to_string(job.episode) + " ";
        std::string body;
        std::string error;
        bool answered = false;
        if (get(skip_request(job.tmdb_id, job.season, job.episode), kMaxAnswer, &body, &error))
        {
            answered = parse_skip_answer(body, times);
            if (!answered)
                error = "not an answer";
        }
        else if (error.find("404") != std::string::npos)
        {
            *times = SkipTimes(); // no submissions for this episode
            answered = true;
        }
        else if (error.find("4XX") != std::string::npos)
        {
            // FFmpeg's word for a 4xx it has no name for; from TheIntroDB that is 429.
            pthread_mutex_lock(&mutex);
            start_backoff();
            pthread_mutex_unlock(&mutex);
        }
        if (!answered)
        {
            if (log)
                log(label + "none (" + error + ")");
            return false;
        }
        times->fetched = clock();
        save::write_atomic(cache_path(job.id), encode_skip(*times));
        if (log)
            log(label + (times->empty() ? std::string("none (404)") : counts(*times)));
        return true;
    }

    struct Entry
    {
        State state = State::unknown;
        std::shared_ptr<const SkipTimes> times;
        bool stored = false; // the answer is on disk: no need to ask again this session
    };

    HttpGet get;
    std::string directory;
    Clock clock;
    double backoff_seconds = 0.0;
    Log log;
    pthread_t thread{};
    mutable pthread_mutex_t mutex;
    pthread_cond_t wake;
    std::deque<Job> queue;
    std::map<std::string, Entry> entries;
    timespec backoff_until{};
    bool stop = false;
};

SkipService::SkipService(HttpGet get, std::string directory, Clock clock, double backoff_seconds,
                         Log log)
    : impl_(std::make_unique<Impl>(std::move(get), std::move(directory), std::move(clock),
                                   backoff_seconds, std::move(log)))
{
}

SkipService::~SkipService() = default;

void SkipService::request(const std::string &episode_id, int tmdb_id, int season, int episode)
{
    if (tmdb_id <= 0 || season <= 0 || episode <= 0 || episode_id.empty())
        return;
    pthread_mutex_lock(&impl_->mutex);
    Impl::Entry &entry = impl_->entries[episode_id];
    if (entry.state == State::unknown || (entry.state == State::none && !entry.stored))
    {
        entry.state = State::pending;
        impl_->queue.push_front({episode_id, tmdb_id, season, episode});
        pthread_cond_signal(&impl_->wake);
    }
    pthread_mutex_unlock(&impl_->mutex);
}

SkipService::Lookup SkipService::peek(const std::string &episode_id) const
{
    Lookup lookup;
    pthread_mutex_lock(&impl_->mutex);
    const auto found = impl_->entries.find(episode_id);
    if (found != impl_->entries.end())
    {
        lookup.state = found->second.state;
        lookup.times = found->second.times;
    }
    pthread_mutex_unlock(&impl_->mutex);
    return lookup;
}

} // namespace hui::media
