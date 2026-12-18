// Mediathek - Tests for listing the films on an NTFS volume.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "media/ntfs_scan.hpp"
#include "sparse_image.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <string>
#include <vector>

namespace
{

using namespace hui::media;
using hui::test::SparseImage;

std::vector<std::string> paths_of(const std::vector<FoundFile> &files)
{
    std::vector<std::string> paths;
    for (const FoundFile &file : files)
        paths.push_back(file.path);
    return paths;
}

TEST(NtfsScan, SplitsAPath)
{
    NtfsPath parts;
    ASSERT_TRUE(split_ntfs_path("ntfs://da0p1/Movies/a.mkv", &parts));
    EXPECT_EQ(parts.disk, "da0");
    EXPECT_EQ(parts.volume, "da0p1");
    EXPECT_EQ(parts.inside, "/Movies/a.mkv");
    ASSERT_TRUE(split_ntfs_path("ntfs://da12/x", &parts));
    EXPECT_EQ(parts.disk, "da12");
    EXPECT_EQ(parts.volume, "da12");
    EXPECT_EQ(parts.inside, "/x");
    ASSERT_TRUE(split_ntfs_path("ntfs://da1p2", &parts));
    EXPECT_EQ(parts.inside, "/");
    EXPECT_FALSE(split_ntfs_path("smb://nas/share/a.mkv", &parts));
    EXPECT_FALSE(split_ntfs_path("/mnt/usb0/movies/a.mkv", &parts));
    EXPECT_FALSE(split_ntfs_path("ntfs://sda1/a.mkv", &parts)); // the helper opens daN only
    EXPECT_FALSE(split_ntfs_path("ntfs://da0q1/a.mkv", &parts));
    EXPECT_FALSE(split_ntfs_path("ntfs://da0p/a.mkv", &parts));
    EXPECT_TRUE(is_ntfs_path("ntfs://da0/a.mkv"));
    EXPECT_FALSE(is_ntfs_path("smb://nas/a.mkv"));
}

TEST(NtfsScan, LooksForTheUsualFoldersThenTheNamedExtraOnes)
{
    std::vector<ScanFolder> folders(2);
    folders[0].path = "Filme";
    folders[1].path = "/mnt/usb0/Media"; // a path names a mounted drive, not an NTFS one
    const std::vector<std::string> names = ntfs_root_names(folders);
    ASSERT_GE(names.size(), 2u);
    EXPECT_EQ(names.front(), "movies");
    EXPECT_EQ(names.back(), "Filme");
    EXPECT_EQ(std::count(names.begin(), names.end(), "/mnt/usb0/Media"), 0);
}

TEST(NtfsScan, ListsTheUsualFoldersOnceAsTheDiskSpellsThem)
{
    SparseImage disk("whole");
    NtfsVolume volume;
    ASSERT_TRUE(volume.mount(&disk, 0));
    int refused = 0;
    const ScanResult scan = list_ntfs_volume(
        volume, "ntfs://da0", ntfs_root_names({}),
        [](const std::string &, const NtfsEntry &) { return std::string(); }, &refused);
    EXPECT_EQ(scan.roots, (std::vector<std::string>{"ntfs://da0/Movies", "ntfs://da0/TVShows"}));
    EXPECT_EQ(paths_of(scan.videos),
              (std::vector<std::string>{"ntfs://da0/Movies/Blue Harbor (2011).mkv",
                                        "ntfs://da0/TVShows/Night Shift/S01E01.mkv"}));
    ASSERT_EQ(scan.videos.size(), 2u);
    EXPECT_EQ(scan.videos[0].size, 307200u);
    EXPECT_EQ(scan.videos[0].readable, scan.videos[0].path); // played in place
    EXPECT_GT(scan.videos[0].mtime, 0);
    EXPECT_EQ(refused, 0);
}

TEST(NtfsScan, CopiesPicturesAndSubtitlesBesideAVideo)
{
    SparseImage disk("gpt");
    NtfsVolume volume;
    ASSERT_TRUE(volume.mount(&disk, 2048u * 512u));
    std::vector<std::string> copied;
    int refused = 0;
    std::vector<ScanFolder> folders(1);
    folders[0].path = "Big Folder"; // text files only: nothing in it is copied
    const ScanResult scan = list_ntfs_volume(
        volume, "ntfs://da1p1", ntfs_root_names(folders),
        [&](const std::string &path, const NtfsEntry &entry)
        {
            copied.push_back(path);
            EXPECT_GT(entry.size, 0u);
            return "/download0/hui/net/" + std::to_string(copied.size());
        },
        &refused);
    EXPECT_EQ(copied, (std::vector<std::string>{"ntfs://da1p1/Movies/Blue Harbor (2011).de.srt",
                                                "ntfs://da1p1/Movies/Blue Harbor (2011).jpg"}));
    ASSERT_EQ(scan.images.size(), 1u);
    EXPECT_EQ(scan.images[0].path, "ntfs://da1p1/Movies/Blue Harbor (2011).jpg");
    EXPECT_EQ(scan.images[0].readable, "/download0/hui/net/2");
    ASSERT_EQ(scan.subtitles.size(), 1u);
    EXPECT_EQ(scan.subtitles[0].readable, "/download0/hui/net/1");
    EXPECT_NE(std::find(scan.roots.begin(), scan.roots.end(), "ntfs://da1p1/Big Folder"),
              scan.roots.end());
}

TEST(NtfsScan, LeavesOutCompressedFilmsAndCountsThem)
{
    SparseImage disk("whole");
    NtfsVolume volume;
    ASSERT_TRUE(volume.mount(&disk, 0));
    std::vector<ScanFolder> folders(1);
    folders[0].path = "packed"; // case as typed does not matter
    int refused = 0;
    const ScanResult scan = list_ntfs_volume(
        volume, "ntfs://da0", ntfs_root_names(folders),
        [](const std::string &, const NtfsEntry &) { return std::string(); }, &refused);
    EXPECT_EQ(refused, 1);
    for (const FoundFile &video : scan.videos)
        EXPECT_EQ(video.path.find("Packed"), std::string::npos) << video.path;
    EXPECT_NE(std::find(scan.roots.begin(), scan.roots.end(), "ntfs://da0/Packed"),
              scan.roots.end());
}

TEST(NtfsScan, ExtraFolderContentsReachTheirNtfsRoots)
{
    std::vector<ScanFolder> folders(2);
    folders[0].path = "packed";
    folders[0].content = FolderContent::series;
    folders[1].path = "Movies"; // Automatic: no entry
    ScanResult scan;
    scan.roots = {"ntfs://da0/Movies", "ntfs://da0/Packed", "ntfs://da1p2/PACKED",
                  "/mnt/usb0/packed"};
    const RootContents contents = ntfs_contents(folders, scan);
    EXPECT_EQ(contents.size(), 2u);
    EXPECT_EQ(contents.at("ntfs://da0/Packed"), FolderContent::series);
    EXPECT_EQ(contents.at("ntfs://da1p2/PACKED"), FolderContent::series);
}

TEST(NtfsScan, TheLibraryMakesFilmsAndSeriesFromIt)
{
    SparseImage disk("mbr63");
    NtfsVolume volume;
    ASSERT_TRUE(volume.mount(&disk, 63u * 512u));
    int refused = 0;
    const ScanResult scan = list_ntfs_volume(
        volume, "ntfs://da0p1", ntfs_root_names({}),
        [](const std::string &path, const NtfsEntry &) { return path; }, &refused);
    const Library library = Library::from_scan(scan);
    ASSERT_EQ(library.size(), 2u);
    const Movie *film = nullptr;
    const Movie *show = nullptr;
    for (const Movie &movie : library.movies())
        (movie.show ? show : film) = &movie;
    ASSERT_NE(film, nullptr);
    ASSERT_NE(show, nullptr);
    EXPECT_EQ(film->title, "Blue Harbor");
    EXPECT_EQ(film->year, 2011);
    EXPECT_EQ(film->size, 307200u);
    EXPECT_EQ(film->poster, "ntfs://da0p1/Movies/Blue Harbor (2011).jpg");
    EXPECT_EQ(show->title, "Night Shift");
}

} // namespace
