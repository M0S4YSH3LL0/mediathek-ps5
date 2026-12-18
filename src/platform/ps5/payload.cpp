// Mediathek - Sending a payload to the console's ELF loader, which runs it outside the sandbox.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "platform/ps5/payload.hpp"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

namespace hui::ps5
{

namespace
{
constexpr int kLoaderPort = 9021;
} // namespace

PayloadSent send_payload(const std::string &elf)
{
    const int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0)
        return PayloadSent::no_socket;
    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_port = htons(kLoaderPort);
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (connect(fd, reinterpret_cast<sockaddr *>(&address), sizeof(address)) < 0)
    {
        close(fd);
        return PayloadSent::no_loader;
    }
    std::size_t sent = 0;
    while (sent < elf.size())
    {
        const ssize_t written = write(fd, elf.data() + sent, elf.size() - sent);
        if (written <= 0)
            break;
        sent += static_cast<std::size_t>(written);
    }
    close(fd);
    return sent == elf.size() ? PayloadSent::ok : PayloadSent::closed;
}

} // namespace hui::ps5
