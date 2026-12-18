// Mediathek - Tests for reading NTFS volumes from raw disks.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later
//
// The disks are real NTFS images made with mkntfs and ntfs-3g (tools/make-ntfs-fixtures.sh); the
// files in them and their contents are what that script writes.

#include "media/ntfs_volume.hpp"
#include "sparse_image.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <cctype>
#include <string>
#include <vector>

namespace
{

using hui::media::find_ntfs_volumes;
using hui::media::NtfsEntry;
using hui::media::NtfsFile;
using hui::media::NtfsRefusal;
using hui::media::NtfsSpot;
using hui::media::NtfsVolume;
using hui::test::fixture_byte;
using hui::test::SparseImage;

constexpr std::uint64_t kMovieSize = 307200;
constexpr std::uint64_t kFragSize = 899 * 512;

std::vector<std::string> names_of(const std::vector<NtfsEntry> &entries)
{
    std::vector<std::string> names;
    for (const NtfsEntry &entry : entries)
        names.push_back(entry.name);
    return names;
}

std::string upper(std::string text)
{
    for (char &c : text)
        c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return text;
}

// The whole bytes of a file, read in steps of `step`.
std::vector<std::uint8_t> read_all(NtfsFile &file, std::uint32_t step)
{
    std::vector<std::uint8_t> bytes(file.size());
    std::uint64_t at = 0;
    while (at < bytes.size())
    {
        const int got = file.read(at, bytes.data() + at, step);
        if (got <= 0)
            break;
        at += static_cast<std::uint64_t>(got);
    }
    bytes.resize(at);
    return bytes;
}

TEST(NtfsVolume, FindsTheWholeDiskVolume)
{
    SparseImage disk("whole");
    const std::vector<NtfsSpot> spots = find_ntfs_volumes(disk);
    ASSERT_EQ(spots.size(), 1u);
    EXPECT_EQ(spots[0].suffix, "");
    EXPECT_EQ(spots[0].offset, 0u);
}

TEST(NtfsVolume, FindsAnMbrPartitionAtSector63)
{
    SparseImage disk("mbr63");
    const std::vector<NtfsSpot> spots = find_ntfs_volumes(disk);
    ASSERT_EQ(spots.size(), 1u);
    EXPECT_EQ(spots[0].suffix, "p1");
    EXPECT_EQ(spots[0].offset, 63u * 512u);
}

TEST(NtfsVolume, FindsAGptPartition)
{
    SparseImage disk("gpt");
    const std::vector<NtfsSpot> spots = find_ntfs_volumes(disk);
    ASSERT_EQ(spots.size(), 1u);
    EXPECT_EQ(spots[0].suffix, "p1");
    EXPECT_EQ(spots[0].offset, 2048u * 512u);
}

// An exFAT partition has the same MBR type as NTFS; the console mounts it itself.
TEST(NtfsVolume, PassesOverExfat)
{
    SparseImage disk("exfat");
    EXPECT_TRUE(find_ntfs_volumes(disk).empty());
    NtfsVolume volume;
    EXPECT_FALSE(volume.mount(&disk, 2048u * 512u));
}

TEST(NtfsVolume, ListsTheRootWithoutSystemFiles)
{
    for (const char *name : {"whole", "mbr63", "gpt"})
    {
        SCOPED_TRACE(name);
        SparseImage disk(name);
        const std::vector<NtfsSpot> spots = find_ntfs_volumes(disk);
        ASSERT_EQ(spots.size(), 1u);
        NtfsVolume volume;
        ASSERT_TRUE(volume.mount(&disk, spots[0].offset));
        EXPECT_EQ(volume.label(), "MTTEST");
        std::vector<NtfsEntry> root;
        ASSERT_TRUE(volume.list(NtfsVolume::kRootRecord, &root));
        const std::vector<std::string> names = names_of(root);
        for (const char *want : {"Big Folder", "Movies", "Packed", "TVShows", "tiny.txt"})
            EXPECT_NE(std::find(names.begin(), names.end(), want), names.end()) << want;
        for (const std::string &got : names)
        {
            EXPECT_NE(got.front(), '$') << got;
            EXPECT_NE(got, "gone.txt"); // deleted
            EXPECT_NE(got, ".");
        }
    }
}

TEST(NtfsVolume, FindsCaseInsensitively)
{
    SparseImage disk("whole");
    NtfsVolume volume;
    ASSERT_TRUE(volume.mount(&disk, 0));
    NtfsEntry exact;
    NtfsEntry folded;
    ASSERT_TRUE(volume.find("/Movies/Blue Harbor (2011).mkv", &exact));
    ASSERT_TRUE(volume.find("movies/BLUE HARBOR (2011).MKV", &folded));
    EXPECT_EQ(exact.record, folded.record);
    EXPECT_EQ(folded.name, "Blue Harbor (2011).mkv"); // as on the disk
    EXPECT_FALSE(exact.folder);
    NtfsEntry missing;
    EXPECT_FALSE(volume.find("/Movies/Nothing.mkv", &missing));
    EXPECT_FALSE(volume.find("/tiny.txt/inside", &missing));
    NtfsEntry root;
    ASSERT_TRUE(volume.find("/", &root));
    EXPECT_TRUE(root.folder);
    EXPECT_EQ(root.record, NtfsVolume::kRootRecord);
}

// Sixty names do not fit in the folder's own record: the index has blocks of its own.
TEST(NtfsVolume, ListsAFolderWithIndexBlocksInOrder)
{
    SparseImage disk("whole");
    NtfsVolume volume;
    ASSERT_TRUE(volume.mount(&disk, 0));
    NtfsEntry folder;
    ASSERT_TRUE(volume.find("/Big Folder", &folder));
    ASSERT_TRUE(folder.folder);
    std::vector<NtfsEntry> entries;
    ASSERT_TRUE(volume.list(folder.record, &entries));
    ASSERT_EQ(entries.size(), 60u);
    const std::vector<std::string> names = names_of(entries);
    EXPECT_TRUE(std::is_sorted(names.begin(), names.end(),
                               [](const std::string &a, const std::string &b)
                               { return upper(a) < upper(b); }));
    EXPECT_NE(std::find(names.begin(), names.end(), "file_60.txt"), names.end());
}

TEST(NtfsVolume, SizesAndTimesComeFromTheFile)
{
    SparseImage disk("whole");
    NtfsVolume volume;
    ASSERT_TRUE(volume.mount(&disk, 0));
    NtfsEntry movies;
    ASSERT_TRUE(volume.find("/Movies", &movies));
    std::vector<NtfsEntry> entries;
    ASSERT_TRUE(volume.list(movies.record, &entries));
    ASSERT_EQ(entries.size(), 3u);
    EXPECT_EQ(entries[0].name, "Blue Harbor (2011).de.srt");
    EXPECT_EQ(entries[2].name, "Blue Harbor (2011).mkv");
    EXPECT_EQ(entries[2].size, kMovieSize);
    EXPECT_GT(entries[2].mtime, 1700000000); // made after 2023
}

TEST(NtfsVolume, ReadsAResidentFile)
{
    SparseImage disk("whole");
    NtfsVolume volume;
    ASSERT_TRUE(volume.mount(&disk, 0));
    NtfsEntry entry;
    ASSERT_TRUE(volume.find("/tiny.txt", &entry));
    NtfsFile file;
    ASSERT_TRUE(file.open(&volume, entry.record));
    ASSERT_EQ(file.size(), 6u);
    const std::vector<std::uint8_t> bytes = read_all(file, 4096);
    EXPECT_EQ(std::string(bytes.begin(), bytes.end()), "hello\n");
}

TEST(NtfsVolume, ReadsAFileByteForByteOnEveryDisk)
{
    for (const char *name : {"whole", "mbr63", "gpt"})
    {
        SCOPED_TRACE(name);
        SparseImage disk(name);
        const std::vector<NtfsSpot> spots = find_ntfs_volumes(disk);
        ASSERT_EQ(spots.size(), 1u);
        NtfsVolume volume;
        ASSERT_TRUE(volume.mount(&disk, spots[0].offset));
        NtfsEntry entry;
        ASSERT_TRUE(volume.find("/Movies/Blue Harbor (2011).mkv", &entry));
        NtfsFile file;
        ASSERT_TRUE(file.open(&volume, entry.record));
        ASSERT_EQ(file.size(), kMovieSize);
        const std::vector<std::uint8_t> bytes = read_all(file, 1u << 20);
        ASSERT_EQ(bytes.size(), kMovieSize);
        for (std::size_t i = 0; i < bytes.size(); ++i)
            ASSERT_EQ(bytes[i], fixture_byte(i, 1)) << "at " << i;
    }
}

// frag.bin is 899 pieces with holes between, each before the last on the disk: more than one
// record holds, so an attribute list leads to extension records.
TEST(NtfsVolume, ReadsAFragmentedSparseFileByteForByte)
{
    SparseImage disk("whole");
    NtfsVolume volume;
    ASSERT_TRUE(volume.mount(&disk, 0));
    NtfsEntry entry;
    ASSERT_TRUE(volume.find("/frag.bin", &entry));
    EXPECT_EQ(entry.size, kFragSize);
    for (const std::uint32_t step : {1u << 20, 4097u, 512u})
    {
        SCOPED_TRACE(step);
        NtfsFile file;
        ASSERT_TRUE(file.open(&volume, entry.record));
        const std::vector<std::uint8_t> bytes = read_all(file, step);
        ASSERT_EQ(bytes.size(), kFragSize);
        for (std::size_t i = 0; i < bytes.size(); ++i)
        {
            const std::uint8_t want = (i / 512) % 2 == 0 ? fixture_byte(i, 5) : 0;
            ASSERT_EQ(bytes[i], want) << "at " << i;
        }
    }
}

TEST(NtfsVolume, ReadsAcrossTheEnd)
{
    SparseImage disk("whole");
    NtfsVolume volume;
    ASSERT_TRUE(volume.mount(&disk, 0));
    NtfsEntry entry;
    ASSERT_TRUE(volume.find("/Movies/Blue Harbor (2011).mkv", &entry));
    NtfsFile file;
    ASSERT_TRUE(file.open(&volume, entry.record));
    std::uint8_t buffer[100] = {};
    EXPECT_EQ(file.read(kMovieSize - 10, buffer, 100), 10);
    EXPECT_EQ(buffer[9], fixture_byte(kMovieSize - 1, 1));
    EXPECT_EQ(file.read(kMovieSize, buffer, 100), 0);
    EXPECT_EQ(file.read(kMovieSize + 5000, buffer, 100), 0);
}

TEST(NtfsVolume, RefusesACompressedFile)
{
    SparseImage disk("whole");
    NtfsVolume volume;
    ASSERT_TRUE(volume.mount(&disk, 0));
    NtfsEntry entry;
    ASSERT_TRUE(volume.find("/Packed/c.mkv", &entry));
    EXPECT_EQ(volume.refusal(entry.record), NtfsRefusal::compressed);
    NtfsFile file;
    EXPECT_FALSE(file.open(&volume, entry.record));
    NtfsEntry movie;
    ASSERT_TRUE(volume.find("/Movies/Blue Harbor (2011).mkv", &movie));
    EXPECT_EQ(volume.refusal(movie.record), NtfsRefusal::none);
}

TEST(NtfsVolume, FindsUnicodeNames)
{
    SparseImage disk("gpt");
    NtfsVolume volume;
    ASSERT_TRUE(volume.mount(&disk, 2048u * 512u));
    NtfsEntry entry;
    ASSERT_TRUE(volume.find("/\xC3\x9Cn\xC3\xAF"
                            "c\xC3\xB6"
                            "d\xC3\xA9/\xE3\x83\x95\xE3\x82\xA1\xE3\x82\xA4\xE3\x83\xAB.txt",
                            &entry));
    NtfsFile file;
    ASSERT_TRUE(file.open(&volume, entry.record));
    const std::vector<std::uint8_t> bytes = read_all(file, 4096);
    EXPECT_EQ(std::string(bytes.begin(), bytes.end()), "uni\n");
    // NTFS folds case beyond ASCII too: "ü" finds "Ü".
    ASSERT_TRUE(volume.find("/\xC3\xBCn\xC3\xAF"
                            "c\xC3\xB6"
                            "d\xC3\xA9",
                            &entry));
    EXPECT_TRUE(entry.folder);
}

// The record of the root, with the check bytes at the end of its first sector changed: as if
// the drive was pulled while it was written.
TEST(NtfsVolume, ADamagedRootFailsCleanly)
{
    SparseImage disk("whole");
    std::vector<std::uint8_t> &bytes = disk.bytes();
    const std::uint64_t mft =
        (static_cast<std::uint64_t>(bytes[0x30]) | static_cast<std::uint64_t>(bytes[0x31]) << 8) *
        512;
    const std::uint64_t root = mft + NtfsVolume::kRootRecord * 1024;
    bytes[root + 510] ^= 0xFF;
    NtfsVolume volume;
    EXPECT_FALSE(volume.mount(&disk, 0));
}

// A run that points past the end of the volume, in the movie's record: reading fails, nothing
// else does.
TEST(NtfsVolume, ADamagedFileFailsCleanly)
{
    SparseImage disk("whole");
    NtfsVolume clean;
    ASSERT_TRUE(clean.mount(&disk, 0));
    NtfsEntry entry;
    ASSERT_TRUE(clean.find("/Movies/Blue Harbor (2011).mkv", &entry));
    std::vector<std::uint8_t> &bytes = disk.bytes();
    const std::uint64_t mft =
        (static_cast<std::uint64_t>(bytes[0x30]) | static_cast<std::uint64_t>(bytes[0x31]) << 8) *
        512;
    std::uint8_t *record = bytes.data() + mft + entry.record * 1024;
    // Walk to the $DATA attribute and make its first run's start huge (8-byte offset field
    // would not fit; set every offset byte to 0x7F instead).
    std::size_t at = record[0x14] | (record[0x15] << 8);
    bool changed = false;
    while (at + 8 < 1024 && !changed)
    {
        const std::uint32_t type = record[at] | (record[at + 1] << 8) | (record[at + 2] << 16) |
                                   (static_cast<std::uint32_t>(record[at + 3]) << 24);
        const std::uint32_t length = record[at + 4] | (record[at + 5] << 8);
        if (type == 0xFFFFFFFFu || length == 0)
            break;
        if (type == 0x80 && record[at + 8] != 0)
        {
            const std::size_t runs = at + (record[at + 0x20] | (record[at + 0x21] << 8));
            const int offset_bytes = record[runs] >> 4;
            const int length_bytes = record[runs] & 0x0F;
            for (int i = 0; i < offset_bytes; ++i)
                record[runs + 1 + static_cast<std::size_t>(length_bytes + i)] = 0x7F;
            changed = true;
        }
        at += length;
    }
    ASSERT_TRUE(changed);
    NtfsVolume volume;
    ASSERT_TRUE(volume.mount(&disk, 0));
    NtfsFile file;
    if (file.open(&volume, entry.record))
    {
        std::uint8_t buffer[4096];
        EXPECT_LT(file.read(0, buffer, sizeof(buffer)), 0);
    }
    std::vector<NtfsEntry> root;
    EXPECT_TRUE(volume.list(NtfsVolume::kRootRecord, &root));
}

} // namespace
