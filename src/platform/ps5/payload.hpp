// Mediathek - Sending a payload to the console's ELF loader, which runs it outside the sandbox.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <cstdint>
#include <string>

namespace hui::ps5
{

enum class PayloadSent : std::uint8_t
{
    ok,
    no_socket,
    no_loader, // nothing answers on the loader's port
    closed,    // the loader stopped reading before the end
};

// Sends an ELF's bytes to the loader on 127.0.0.1:9021 (etaHEN's), which runs it as root. The
// app's two helpers go this way: the folder scanner (helper/mt-scan.c) and the disk reader
// (helper/mt-disk.c).
PayloadSent send_payload(const std::string &elf);

} // namespace hui::ps5
