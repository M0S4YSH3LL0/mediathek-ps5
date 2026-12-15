// Mediathek - Network shares on the console: listing one over SMB and reading its files.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "media/network_share.hpp"

#include <string>
#include <vector>

struct smb2_context;

namespace hui::ps5
{

// The shares the viewer added, for opening a film by its path: the player and the probe only
// know "smb://server/share/...", and take the user and password from here. Safe from any thread.
void set_network_shares(std::vector<media::NetworkShare> shares);
bool network_share_of(const std::string &path, media::NetworkShare *out);

// Connects to the share a path or share root names, with the share's user and password, and
// waits at most `timeout_seconds` for each answer. Null on failure, with libsmb2's negative
// errno and message in *code and *message. The caller ends it with close_share.
smb2_context *connect_share(const media::NetworkShare &share, const std::string &share_name,
                            int timeout_seconds, int *code, std::string *message);
void close_share(smb2_context *context);

// Lists a share as the helper lists a drive: the videos below its folder (five folders deep),
// and the pictures and subtitle files beside them, which are copied into `copy_directory` so the
// app reads them like the helper's copies (again only when the size changed). Blocks for as long
// as the server takes; it runs on media::ShareService's thread.
media::ShareListing list_share(const media::NetworkShare &share, const std::string &copy_directory);

} // namespace hui::ps5
