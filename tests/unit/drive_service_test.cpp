// Mediathek - Tests for the worker that lists drives the console does not mount.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "media/drive_service.hpp"

#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <thread>

namespace
{

using hui::media::DriveService;
using hui::media::ScanResult;

ScanResult with_root(const char *root)
{
    ScanResult scan;
    scan.roots.push_back(root);
    return scan;
}

// Waits up to two seconds for the worker to hand a result over.
bool wait_take(DriveService &service, ScanResult *out)
{
    for (int i = 0; i < 200; ++i)
    {
        if (service.take(out))
            return true;
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }
    return false;
}

TEST(DriveService, RunsTheJobOffTheCallersThread)
{
    DriveService service;
    std::atomic<bool> elsewhere{false};
    const std::thread::id caller = std::this_thread::get_id();
    service.scan(
        [&]
        {
            elsewhere = std::this_thread::get_id() != caller;
            return with_root("ntfs://da0/Movies");
        });
    ScanResult got;
    ASSERT_TRUE(wait_take(service, &got));
    EXPECT_TRUE(elsewhere);
    EXPECT_EQ(got.roots, std::vector<std::string>{"ntfs://da0/Movies"});
    EXPECT_FALSE(service.scanning());
}

TEST(DriveService, TakeIsFalseUntilDoneAndOnlyOnce)
{
    DriveService service;
    std::atomic<bool> release{false};
    service.scan(
        [&]
        {
            while (!release)
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            return with_root("a");
        });
    ScanResult got;
    EXPECT_TRUE(service.scanning());
    EXPECT_FALSE(service.take(&got));
    release = true;
    ASSERT_TRUE(wait_take(service, &got));
    EXPECT_FALSE(service.take(&got));
}

// The folders changed while a listing ran: only the newer listing counts.
TEST(DriveService, AScanAskedForWhileOneRunsFollowsIt)
{
    DriveService service;
    std::atomic<bool> release{false};
    std::atomic<int> runs{0};
    service.scan(
        [&]
        {
            ++runs;
            while (!release)
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
            return with_root("old");
        });
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    service.scan(
        [&]
        {
            ++runs;
            return with_root("new");
        });
    release = true;
    ScanResult got;
    ASSERT_TRUE(wait_take(service, &got));
    EXPECT_EQ(got.roots, std::vector<std::string>{"new"});
    EXPECT_EQ(runs, 2);
}

} // namespace
