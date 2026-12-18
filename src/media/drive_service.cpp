// Mediathek - Lists the drives the console does not mount (NTFS) in the background.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "media/drive_service.hpp"

#include <optional>
#include <pthread.h>
#include <utility>

namespace hui::media
{

struct DriveService::Impl
{
    Impl()
    {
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

    void loop()
    {
        for (;;)
        {
            pthread_mutex_lock(&mutex);
            while (!stop && !wanted)
                pthread_cond_wait(&wake, &mutex);
            if (stop)
            {
                pthread_mutex_unlock(&mutex);
                return;
            }
            Job job = std::move(wanted);
            wanted = nullptr;
            done.reset(); // one that finished while this waited is of the old folders
            running = true;
            pthread_mutex_unlock(&mutex);
            ScanResult result = job();
            pthread_mutex_lock(&mutex);
            running = false;
            done = std::move(result);
            pthread_mutex_unlock(&mutex);
        }
    }

    pthread_t thread{};
    mutable pthread_mutex_t mutex;
    pthread_cond_t wake;
    Job wanted;
    bool running = false;
    std::optional<ScanResult> done;
    bool stop = false;
};

DriveService::DriveService() : impl_(std::make_unique<Impl>())
{
}

DriveService::~DriveService() = default;

void DriveService::scan(Job job)
{
    pthread_mutex_lock(&impl_->mutex);
    impl_->wanted = std::move(job);
    impl_->done.reset();
    pthread_cond_signal(&impl_->wake);
    pthread_mutex_unlock(&impl_->mutex);
}

bool DriveService::scanning() const
{
    pthread_mutex_lock(&impl_->mutex);
    const bool busy = static_cast<bool>(impl_->wanted) || impl_->running;
    pthread_mutex_unlock(&impl_->mutex);
    return busy;
}

bool DriveService::take(ScanResult *out)
{
    pthread_mutex_lock(&impl_->mutex);
    const bool ready = impl_->done.has_value() && !impl_->wanted && !impl_->running;
    if (ready)
    {
        *out = std::move(*impl_->done);
        impl_->done.reset();
    }
    pthread_mutex_unlock(&impl_->mutex);
    return ready;
}

} // namespace hui::media
