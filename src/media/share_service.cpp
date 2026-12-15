// Mediathek - Lists the network shares in the background: a scan of all, a check of a new one.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "media/share_service.hpp"

#include <optional>
#include <pthread.h>
#include <utility>

namespace hui::media
{

struct ShareService::Impl
{
    explicit Impl(Lister l) : lister(std::move(l))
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
            while (!stop && !check_wanted && !scan_wanted)
                pthread_cond_wait(&wake, &mutex);
            if (stop)
            {
                pthread_mutex_unlock(&mutex);
                return;
            }
            if (check_wanted)
            {
                NetworkShare share = std::move(*check_wanted);
                check_wanted.reset();
                pthread_mutex_unlock(&mutex);
                ShareListing listing = lister(share);
                pthread_mutex_lock(&mutex);
                check_done = std::move(listing);
                pthread_mutex_unlock(&mutex);
                continue;
            }
            std::vector<NetworkShare> shares = std::move(*scan_wanted);
            scan_wanted.reset();
            scan_done.reset(); // one that finished while this list waited is of the old list
            scan_running = true;
            pthread_mutex_unlock(&mutex);
            std::vector<ShareListing> listings;
            listings.reserve(shares.size());
            for (const NetworkShare &share : shares)
                listings.push_back(lister(share));
            pthread_mutex_lock(&mutex);
            scan_running = false;
            scan_done = std::move(listings);
            pthread_mutex_unlock(&mutex);
        }
    }

    Lister lister;
    pthread_t thread{};
    mutable pthread_mutex_t mutex;
    pthread_cond_t wake;
    std::optional<std::vector<NetworkShare>> scan_wanted;
    std::optional<NetworkShare> check_wanted;
    bool scan_running = false;
    std::optional<std::vector<ShareListing>> scan_done;
    std::optional<ShareListing> check_done;
    bool stop = false;
};

ShareService::ShareService(Lister lister) : impl_(std::make_unique<Impl>(std::move(lister)))
{
}

ShareService::~ShareService() = default;

void ShareService::scan(std::vector<NetworkShare> shares)
{
    pthread_mutex_lock(&impl_->mutex);
    impl_->scan_wanted = std::move(shares);
    impl_->scan_done.reset(); // an answer for an older list is of no use now
    pthread_cond_signal(&impl_->wake);
    pthread_mutex_unlock(&impl_->mutex);
}

void ShareService::check(NetworkShare share)
{
    pthread_mutex_lock(&impl_->mutex);
    impl_->check_wanted = std::move(share);
    impl_->check_done.reset();
    pthread_cond_signal(&impl_->wake);
    pthread_mutex_unlock(&impl_->mutex);
}

bool ShareService::scanning() const
{
    pthread_mutex_lock(&impl_->mutex);
    const bool busy = impl_->scan_wanted.has_value() || impl_->scan_running;
    pthread_mutex_unlock(&impl_->mutex);
    return busy;
}

bool ShareService::take_scan(std::vector<ShareListing> *out)
{
    pthread_mutex_lock(&impl_->mutex);
    // A scan that finished while a newer one waits is not handed out: its shares are not the
    // list any more, and the worker drops it when it starts the newer one.
    const bool ready =
        impl_->scan_done.has_value() && !impl_->scan_wanted.has_value() && !impl_->scan_running;
    if (ready)
    {
        *out = std::move(*impl_->scan_done);
        impl_->scan_done.reset();
    }
    pthread_mutex_unlock(&impl_->mutex);
    return ready;
}

bool ShareService::take_check(ShareListing *out)
{
    pthread_mutex_lock(&impl_->mutex);
    const bool ready = impl_->check_done.has_value();
    if (ready)
    {
        *out = std::move(*impl_->check_done);
        impl_->check_done.reset();
    }
    pthread_mutex_unlock(&impl_->mutex);
    return ready;
}

} // namespace hui::media
