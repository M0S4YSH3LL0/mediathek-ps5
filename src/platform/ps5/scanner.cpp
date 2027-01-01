// Mediathek - Finding the movies: the helper payload that lists folders for the sandboxed app.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "platform/ps5/scanner.hpp"

#include "core/i18n.hpp"
#include "core/save_file.hpp"
#include "media/network_share.hpp"
#include "media/scan_folders.hpp"
#include "platform/ps5/payload.hpp"
#include "platform/ps5/system.hpp"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <pthread.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string_view>

namespace hui::ps5
{

namespace
{

constexpr int kScanHelperPort = 9791; // SCAN_PORT in helper/mt-scan.c
constexpr const char *kIndexPath = "/download0/hui/mediathek-index.txt";
constexpr const char *kOldIndexPath = "/app0/mediathek-index.txt";
constexpr const char *kArtDir = "/download0/hui/art";
// The build copies assets/ into the app, and the helper is built into assets/helper.
constexpr const char *kHelperPath = "/app0/assets/helper/mt-scan.elf";
constexpr std::size_t kMaxIndexBytes = 64u << 20;
constexpr std::size_t kMaxLineBytes = 4096;
constexpr std::size_t kMaxImageBytes = 8u << 20;
constexpr std::size_t kMaxSubtitleBytes = 2u << 20;
constexpr int kTimeoutSeconds = 30;
constexpr int kStartTries = 300; // 30 s, matching WAIT_SECONDS in helper/mt-scan.c
constexpr int kStartPauseMicroseconds = 100000;

bool write_all(int fd, const void *data, std::size_t size)
{
    const auto *p = static_cast<const std::uint8_t *>(data);
    while (size > 0)
    {
        const ssize_t written = ::write(fd, p, size);
        if (written < 0 && errno == EINTR)
            continue;
        if (written <= 0)
            return false;
        p += written;
        size -= static_cast<std::size_t>(written);
    }
    return true;
}

class SocketReader
{
  public:
    explicit SocketReader(int fd) : fd_(fd)
    {
    }

    bool read_line(std::string *out, std::size_t max_bytes)
    {
        out->clear();
        for (;;)
        {
            while (pos_ < end_)
            {
                const char c = buffer_[pos_++];
                if (c == '\n')
                    return true;
                if (out->size() >= max_bytes)
                    return false;
                out->push_back(c);
            }
            if (!refill())
                return false;
        }
    }

    bool read_exact(char *data, std::size_t size)
    {
        std::size_t done = 0;
        while (done < size)
        {
            if (pos_ == end_ && !refill())
                return false;
            const std::size_t take = std::min(size - done, end_ - pos_);
            std::memcpy(data + done, buffer_ + pos_, take);
            pos_ += take;
            done += take;
        }
        return true;
    }

  private:
    bool refill()
    {
        pos_ = 0;
        end_ = 0;
        for (;;)
        {
            const ssize_t got = ::read(fd_, buffer_, sizeof buffer_);
            if (got < 0 && errno == EINTR)
                continue;
            if (got <= 0)
                return false;
            end_ = static_cast<std::size_t>(got);
            return true;
        }
    }

    int fd_ = -1;
    std::size_t pos_ = 0;
    std::size_t end_ = 0;
    char buffer_[16384]{};
};

int connect_helper(const std::atomic<bool> &cancel)
{
    for (int i = 0; i < kStartTries && !cancel.load(); ++i)
    {
        const int fd = socket(AF_INET, SOCK_STREAM, 0);
        if (fd < 0)
            return -1;
        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_port = htons(kScanHelperPort);
        address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        if (connect(fd, reinterpret_cast<sockaddr *>(&address), sizeof(address)) == 0)
        {
            timeval timeout{};
            timeout.tv_sec = kTimeoutSeconds;
            setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof timeout);
            setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof timeout);
            return fd;
        }
        close(fd);
        usleep(kStartPauseMicroseconds);
    }
    return -1;
}

bool parse_size(std::string_view text, std::size_t *out)
{
    if (text.empty())
        return false;
    std::size_t value = 0;
    for (char c : text)
    {
        if (c < '0' || c > '9')
            return false;
        const auto digit = static_cast<std::size_t>(c - '0');
        if (value > (kMaxIndexBytes - digit) / 10)
            return false;
        value = value * 10 + digit;
    }
    *out = value;
    return true;
}

bool fetch_art(int fd, SocketReader *reader, std::vector<media::FoundFile> *files,
               std::size_t max_bytes, const std::atomic<bool> &cancel, std::size_t *copied)
{
    for (media::FoundFile &file : *files)
    {
        if (cancel.load())
            return false;
        const std::string local = std::string(kArtDir) + "/" + media::network_copy_name(file.path);
        struct stat have{};
        long long have_size = -1;
        long long have_mtime = 0;
        if (::stat(local.c_str(), &have) == 0 && have.st_size >= 0)
        {
            have_size = static_cast<long long>(have.st_size);
            have_mtime = static_cast<long long>(have.st_mtime);
        }
        const std::string request = "GET " + std::to_string(have_size) + " " +
                                    std::to_string(have_mtime) + " " + file.path + "\n";
        std::string reply;
        if (!write_all(fd, request.data(), request.size()) ||
            !reader->read_line(&reply, kMaxLineBytes))
            return false;
        if (reply == "SAME")
        {
            file.readable = local;
            continue;
        }
        if (reply.rfind("OK ", 0) == 0)
        {
            std::size_t size = 0;
            if (!parse_size(std::string_view(reply).substr(3), &size) || size > max_bytes)
                return false;
            std::string data(size, '\0');
            if (size > 0 && !reader->read_exact(data.data(), size))
                return false;
            if (save::write_atomic(local, data).empty())
            {
                file.readable = local;
                ++(*copied);
            }
            continue;
        }
        // ERR from the helper: leave file.readable as file.path and keep going.
    }
    return true;
}

} // namespace

struct Scanner::Impl
{
    Impl()
    {
        pthread_mutex_init(&mutex, nullptr);
    }

    ~Impl()
    {
        stop();
        pthread_mutex_destroy(&mutex);
    }

    void stop()
    {
        cancel.store(true);
        join();
    }

    void join()
    {
        if (thread_started)
        {
            pthread_join(thread, nullptr);
            thread_started = false;
        }
    }

    static void *run(void *self)
    {
        static_cast<Impl *>(self)->work();
        return nullptr;
    }

    void finish(Status outcome, media::ScanResult found, std::string message)
    {
        pthread_mutex_lock(&mutex);
        result = std::move(found);
        note = std::move(message);
        state = outcome;
        pthread_mutex_unlock(&mutex);
    }

    void work()
    {
        const int fd = connect_helper(cancel);
        if (fd < 0)
        {
            if (!cancel.load())
                sys::log("[HUI] scan helper not answering on port %d", kScanHelperPort);
            finish(Status::failed, {}, i18n::tr(i18n::Text::scan_silent));
            return;
        }
        SocketReader reader(fd);
        std::string raw;
        if (!write_all(fd, "SCAN\n", 5))
        {
            close(fd);
            sys::log("[HUI] scan helper closed before sending the index");
            finish(Status::failed, {}, i18n::tr(i18n::Text::scan_silent));
            return;
        }
        std::string line;
        bool ended = false;
        while (!cancel.load() && reader.read_line(&line, kMaxLineBytes))
        {
            if (raw.size() + line.size() + 1 > kMaxIndexBytes)
                break;
            raw.append(line);
            raw.push_back('\n');
            if (line == "end")
            {
                ended = true;
                break;
            }
        }
        media::ScanResult found;
        if (!ended || !media::parse_index(raw, &found))
        {
            close(fd);
            if (!cancel.load())
                sys::log("[HUI] scan helper returned invalid index");
            finish(Status::failed, {}, i18n::tr(i18n::Text::scan_silent));
            return;
        }
        save::ensure_directory(kArtDir);
        std::size_t copied = 0;
        const bool art_ok = fetch_art(fd, &reader, &found.images, kMaxImageBytes, cancel, &copied);
        if (art_ok)
            fetch_art(fd, &reader, &found.subtitles, kMaxSubtitleBytes, cancel, &copied);
        close(fd);
        if (cancel.load())
        {
            finish(Status::failed, {}, {});
            return;
        }
        const std::string error = save::write_atomic(kIndexPath, media::format_index(found));
        if (!error.empty())
            sys::log("[HUI] scan index not saved: %s", error.c_str());
        sys::log("[HUI] scan helper: %zu videos, %zu pictures and subtitles (%zu copied)",
                 found.videos.size(), found.images.size() + found.subtitles.size(), copied);
        finish(Status::done, std::move(found), {});
    }

    pthread_mutex_t mutex{};
    pthread_t thread{};
    bool thread_started = false;
    std::atomic<bool> cancel{false};
    Status state = Status::idle;
    media::ScanResult result;
    std::string note;
};

Scanner::Scanner() : impl_(std::make_unique<Impl>())
{
}

Scanner::~Scanner() = default;

bool Scanner::load_cached(media::ScanResult *out)
{
    std::string text;
    if (save::read_file(kIndexPath, &text, kMaxIndexBytes))
        return media::parse_index(text, out);
    // First start after updating from a release that wrote beside the app.
    return save::read_file(kOldIndexPath, &text, kMaxIndexBytes) && media::parse_index(text, out);
}

bool Scanner::start(const std::vector<std::string> &extra_roots)
{
    impl_->stop();
    status_ = Status::failed;
    std::string elf;
    if (!save::read_file(kHelperPath, &elf, 8u << 20) || elf.empty())
    {
        note_ = i18n::tr(i18n::Text::scan_missing);
        return false;
    }
    // Written every time, also with no folders: the block is then empty.
    const bool embedded = media::embed_helper_roots(&elf, extra_roots);
    sys::log("[HUI] scan extra roots=%zu %s", extra_roots.size(),
             embedded ? "embedded" : "NOT embedded (old helper or too many)");
    switch (send_payload(elf))
    {
    case PayloadSent::ok:
        break;
    case PayloadSent::no_socket:
        note_ = i18n::tr(i18n::Text::scan_no_socket);
        return false;
    case PayloadSent::no_loader:
        note_ = i18n::tr(i18n::Text::scan_no_loader);
        return false;
    case PayloadSent::closed:
        note_ = i18n::tr(i18n::Text::scan_loader_closed);
        return false;
    }
    impl_->cancel.store(false);
    impl_->state = Status::running;
    impl_->result = media::ScanResult{};
    impl_->note.clear();
    if (pthread_create(&impl_->thread, nullptr, &Impl::run, impl_.get()) != 0)
    {
        note_ = i18n::tr(i18n::Text::scan_silent);
        return false;
    }
    impl_->thread_started = true;
    note_ = i18n::tr(i18n::Text::scan_running);
    status_ = Status::running;
    return true;
}

Scanner::Status Scanner::poll(float dt, media::ScanResult *out)
{
    (void)dt;
    if (status_ != Status::running)
        return status_;
    pthread_mutex_lock(&impl_->mutex);
    const Status state = impl_->state;
    pthread_mutex_unlock(&impl_->mutex);
    if (state == Status::running)
        return status_;
    impl_->join();
    if (state == Status::done)
    {
        *out = std::move(impl_->result);
        note_.clear();
        status_ = Status::done;
    }
    else
    {
        note_ = impl_->note;
        status_ = Status::failed;
    }
    return status_;
}

} // namespace hui::ps5
