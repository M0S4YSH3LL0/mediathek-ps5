// Mediathek - USB disks the console does not mount, read through the disk reader payload.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "platform/ps5/disk_helper.hpp"

#include "core/save_file.hpp"
#include "media/network_share.hpp"
#include "media/ntfs_scan.hpp"
#include "media/ntfs_volume.hpp"
#include "platform/ps5/payload.hpp"
#include "platform/ps5/system.hpp"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <unistd.h>

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace hui::ps5
{

namespace
{

constexpr int kDiskHelperPort = 9790; // PORT in helper/mt-disk.c
constexpr const char *kDiskHelperPath = "/app0/assets/helper/mt-disk.elf";
// A disk that stops answering ends the film or the listing instead of freezing it; a USB drive
// that spins up answers well within this.
constexpr int kTimeoutSeconds = 10;
// After the reader is sent, how long it may take to start listening.
constexpr int kStartTries = 30;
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

bool read_all(int fd, void *data, std::size_t size)
{
    auto *p = static_cast<std::uint8_t *>(data);
    while (size > 0)
    {
        const ssize_t got = ::read(fd, p, size);
        if (got < 0 && errno == EINTR)
            continue;
        if (got <= 0)
            return false;
        p += got;
        size -= static_cast<std::size_t>(got);
    }
    return true;
}

bool read_line(int fd, std::string *out)
{
    out->clear();
    char c = 0;
    while (out->size() < 512)
    {
        if (!read_all(fd, &c, 1))
            return false;
        if (c == '\n')
            return true;
        out->push_back(c);
    }
    return false;
}

int try_connect()
{
    const int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0)
        return -1;
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(kDiskHelperPort);
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (connect(fd, reinterpret_cast<sockaddr *>(&address), sizeof(address)) < 0)
    {
        close(fd);
        return -1;
    }
    timeval timeout{};
    timeout.tv_sec = kTimeoutSeconds;
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof timeout);
    setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof timeout);
    return fd;
}

// A connection to the reader, started first when it is not running.
int connect_helper()
{
    int fd = try_connect();
    if (fd >= 0)
        return fd;
    std::string elf;
    if (!save::read_file(kDiskHelperPath, &elf, 8u << 20) || elf.empty())
    {
        sys::log("[HUI] ntfs helper missing: %s", kDiskHelperPath);
        return -1;
    }
    const PayloadSent sent = send_payload(elf);
    if (sent != PayloadSent::ok)
    {
        sys::log("[HUI] ntfs helper not started: %s",
                 sent == PayloadSent::no_loader ? "no loader" : "loader failed");
        return -1;
    }
    for (int i = 0; i < kStartTries && fd < 0; ++i)
    {
        usleep(kStartPauseMicroseconds);
        fd = try_connect();
    }
    sys::log("[HUI] ntfs helper started %s", fd >= 0 ? "ok" : "but not answering");
    return fd;
}

// The local copy of a picture or subtitle file, made again only when its size changed.
std::string copy_of(media::NtfsVolume &volume, const std::string &path,
                    const media::NtfsEntry &entry, const std::string &copy_directory)
{
    const std::string local = copy_directory + "/" + media::network_copy_name(path);
    struct stat have = {};
    if (::stat(local.c_str(), &have) == 0 && static_cast<std::uint64_t>(have.st_size) == entry.size)
        return local;
    media::NtfsFile file;
    if (!file.open(&volume, entry.record))
        return std::string();
    std::string data(static_cast<std::size_t>(entry.size), '\0');
    std::size_t got = 0;
    while (got < data.size())
    {
        const int read = file.read(got, reinterpret_cast<std::uint8_t *>(&data[got]),
                                   static_cast<std::uint32_t>(std::min<std::size_t>(
                                       data.size() - got, media::kMaxBlockRead)));
        if (read <= 0)
            return std::string();
        got += static_cast<std::size_t>(read);
    }
    return save::write_atomic(local, data).empty() ? local : std::string();
}

} // namespace

HelperDisk::~HelperDisk()
{
    if (socket_ >= 0)
        close(socket_);
}

int HelperDisk::open(const std::string &disk)
{
    if (socket_ >= 0)
        close(socket_);
    socket_ = connect_helper();
    if (socket_ < 0)
        return -ECONNREFUSED;
    const std::string request = "OPEN " + disk + "\n";
    std::string reply;
    if (!write_all(socket_, request.data(), request.size()) || !read_line(socket_, &reply) ||
        reply != "OK")
    {
        sys::log("[HUI] ntfs %s: the helper could not open it (%s)", disk.c_str(), reply.c_str());
        close(socket_);
        socket_ = -1;
        const int code = reply.rfind("ERR ", 0) == 0 ? std::atoi(reply.c_str() + 4) : 0;
        return code > 0 ? -code : -EIO;
    }
    return 0;
}

int HelperDisk::read(std::uint64_t offset, std::uint8_t *buffer, std::uint32_t size)
{
    if (socket_ < 0)
        return -EBADF;
    std::uint8_t request[12];
    for (int i = 0; i < 8; ++i)
        request[i] = static_cast<std::uint8_t>(offset >> (8 * i));
    for (int i = 0; i < 4; ++i)
        request[8 + i] = static_cast<std::uint8_t>(size >> (8 * i));
    std::uint8_t header[4];
    if (!write_all(socket_, request, sizeof request) || !read_all(socket_, header, sizeof header))
        return -EIO;
    const auto got = static_cast<std::int32_t>(
        static_cast<std::uint32_t>(header[0]) | static_cast<std::uint32_t>(header[1]) << 8 |
        static_cast<std::uint32_t>(header[2]) << 16 | static_cast<std::uint32_t>(header[3]) << 24);
    if (got < 0)
        return got;
    if (static_cast<std::uint32_t>(got) > size ||
        !read_all(socket_, buffer, static_cast<std::size_t>(got)))
        return -EIO;
    return got;
}

std::vector<std::string> list_disks()
{
    std::vector<std::string> disks;
    const int fd = connect_helper();
    if (fd < 0)
        return disks;
    std::string line;
    if (write_all(fd, "LIST\n", 5) && read_line(fd, &line))
    {
        std::size_t at = 0;
        while (at < line.size())
        {
            const std::size_t end = std::min(line.find(' ', at), line.size());
            if (end > at)
                disks.push_back(line.substr(at, end - at));
            at = end + 1;
        }
    }
    close(fd);
    return disks;
}

NtfsListing list_ntfs(const std::vector<media::ScanFolder> &folders,
                      const std::string &copy_directory)
{
    NtfsListing listing;
    const std::vector<std::string> disks = list_disks();
    std::string names;
    for (const std::string &disk : disks)
        names += (names.empty() ? "" : " ") + disk;
    const std::vector<std::string> roots = media::ntfs_root_names(folders);
    save::ensure_directory(copy_directory);
    for (const std::string &disk_name : disks)
    {
        HelperDisk disk;
        if (disk.open(disk_name) != 0)
            continue;
        for (const media::NtfsSpot &spot : media::find_ntfs_volumes(disk))
        {
            const std::int64_t began = sys::monotonic_us();
            const std::string url = std::string(media::kNtfsScheme) + disk_name + spot.suffix;
            media::NtfsVolume volume;
            if (!volume.mount(&disk, spot.offset))
            {
                sys::log("[HUI] ntfs %s: not readable", url.c_str());
                continue;
            }
            ++listing.volumes;
            int refused = 0;
            const media::ScanResult found = media::list_ntfs_volume(
                volume, url, roots, [&](const std::string &path, const media::NtfsEntry &entry)
                { return copy_of(volume, path, entry, copy_directory); }, &refused);
            listing.refused += refused;
            sys::log("[HUI] ntfs %s \"%s\": %zu videos, %zu pictures and subtitles in %lld ms",
                     url.c_str(), volume.label().c_str(), found.videos.size(),
                     found.images.size() + found.subtitles.size(),
                     static_cast<long long>((sys::monotonic_us() - began) / 1000));
            listing.scan = media::merge_scans(std::move(listing.scan), found);
        }
    }
    sys::log("[HUI] ntfs disks=%s volumes=%d", names.empty() ? "none" : names.c_str(),
             listing.volumes);
    if (listing.refused > 0)
        sys::log("[HUI] ntfs refused %d videos (compressed, encrypted or too fragmented)",
                 listing.refused);
    return listing;
}

} // namespace hui::ps5
