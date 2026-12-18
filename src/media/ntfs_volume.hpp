// Mediathek - Reading NTFS volumes the console does not mount: partitions, folders, files.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The PS5 mounts exFAT and FAT32 USB drives at /mnt/usbN; an NTFS drive shows up only as a raw
// disk (/dev/daN) that a root payload can open. This reads such a disk through a BlockDevice:
// the partition table, then the volume's own structures. Read-only: nothing is ever written.
//
// Ported from EVO Player's reader (src/evo_ntfs.c, github.com/sainsaji/EVO-PLAYER-PS5, by
// sainsaji, GPL-3.0-or-later), which was written from the NTFS on-disk layout: the boot sector,
// MFT records with update-sequence fixups, attributes and attribute lists, data runs (fragmented
// and sparse files), resident data and $I30 directory indexes.
//
// There are no exceptions on the console and its heap is fixed: everything read from the disk
// is checked before it is used, and the sizes it may claim are capped. A damaged structure
// fails the file or folder it belongs to, never the app.

#pragma once

#include "media/block_device.hpp"

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace hui::media
{

// Where an NTFS volume starts on a disk, and its part of the path: "" for a volume on the whole
// disk ("ntfs://da0/..."), "p1" for the first partition ("ntfs://da0p1/...").
struct NtfsSpot
{
    std::string suffix;
    std::uint64_t offset = 0; // in bytes
};

// The NTFS volumes on a disk: one on the whole disk, or those in its MBR or GPT. Others (an
// exFAT partition, which the console mounts itself) are passed over.
std::vector<NtfsSpot> find_ntfs_volumes(BlockDevice &disk);

// Why a file cannot be read.
enum class NtfsRefusal
{
    none,
    compressed,
    encrypted,
    too_fragmented, // more runs than kMaxNtfsRuns
    damaged,
};

struct NtfsEntry
{
    std::string name; // UTF-8
    bool folder = false;
    std::uint64_t size = 0;   // the file's data: its $DATA attribute when details were asked for
    std::int64_t mtime = 0;   // seconds since 1970, when details were asked for
    std::uint64_t record = 0; // its MFT record number
    NtfsRefusal refusal = NtfsRefusal::none; // when details were asked for
};

// The caps on what a disk may claim.
inline constexpr std::size_t kMaxNtfsRuns = 65536;     // pieces of one file
inline constexpr std::size_t kMaxNtfsEntries = 100000; // names in one folder
inline constexpr int kMaxNtfsDepth = 32;               // index levels, path parts
inline constexpr std::uint32_t kMaxNtfsAttributeList = 1u << 20;

class NtfsVolume
{
  public:
    NtfsVolume();
    ~NtfsVolume();
    NtfsVolume(const NtfsVolume &) = delete;
    NtfsVolume &operator=(const NtfsVolume &) = delete;

    // Reads the boot sector at `offset` and the MFT's own map; the root must list. The disk
    // stays the caller's and must outlive the volume.
    bool mount(BlockDevice *disk, std::uint64_t offset);
    // The volume's name, empty when it has none.
    const std::string &label() const;

    // A file or folder by its path inside the volume ("/Movies/a.mkv"; "" or "/" is the root),
    // with its details. A name matches exactly, else as NTFS matches it, ignoring case.
    // `spelled`, when given, is the path as the disk spells it ("/Movies/a.mkv").
    bool find(std::string_view path, NtfsEntry *out, std::string *spelled = nullptr);
    // A folder's entries in name order, without "." , names only DOS knows, and the root's
    // "$" system files. With details, a file's size and time come from its own record (the
    // index's copy can be old); without, from the index.
    bool list(std::uint64_t folder, std::vector<NtfsEntry> *out, bool details = true);
    // Whether a file's data can be read, and why not.
    NtfsRefusal refusal(std::uint64_t record);

    static constexpr std::uint64_t kRootRecord = 5;

  private:
    friend class NtfsFile;
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

// One open file of a volume, which must outlive it. Used from one thread at a time.
class NtfsFile
{
  public:
    NtfsFile();
    ~NtfsFile();
    NtfsFile(const NtfsFile &) = delete;
    NtfsFile &operator=(const NtfsFile &) = delete;

    // False when the record is no file or cannot be read (NtfsVolume::refusal says why).
    bool open(NtfsVolume *volume, std::uint64_t record);
    std::uint64_t size() const;
    // Up to `size` bytes at `at` (sparse pieces and those past the written part read as zeros):
    // the bytes read, 0 at the end, a negative errno on failure.
    int read(std::uint64_t at, std::uint8_t *buffer, std::uint32_t size);

  private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace hui::media
