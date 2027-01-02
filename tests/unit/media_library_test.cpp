// Mediathek - Tests for file-name parsing, the scan index, artwork pairing and resume points.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "media/library.hpp"
#include "media/progress.hpp"
#include "media/title.hpp"

#include <gtest/gtest.h>
#include <stdlib.h>
#include <unistd.h>

#include <algorithm>
#include <fstream>
#include <initializer_list>
#include <set>
#include <string>
#include <vector>

namespace
{

using namespace hui::media;

TEST(PictureCounts, BesideAVideoOrASeriesOwnAboveItsSeasons)
{
    const std::set<std::string> videos = {"smb://nas/m/tv/Night Shift/Night Shift Season 1",
                                          "smb://nas/m/Holiday/clips", "smb://nas/m/Film (2011)"};
    EXPECT_TRUE(picture_counts("smb://nas/m/Film (2011)/anything.jpg", videos));
    EXPECT_TRUE(picture_counts("smb://nas/m/tv/Night Shift/poster.jpg", videos));
    EXPECT_TRUE(picture_counts("smb://nas/m/tv/Night Shift/Fanart.JPG", videos));
    EXPECT_TRUE(picture_counts("smb://nas/m/tv/Night Shift/night shift-poster.png", videos));
    // An episode's still, even beside its video; a film's own "-thumb" is its poster.
    EXPECT_FALSE(picture_counts(
        "smb://nas/m/tv/Night Shift/Night Shift Season 1/Night Shift - S01E01-thumb.jpg", videos));
    EXPECT_FALSE(picture_counts(
        "smb://nas/m/tv/Night Shift/Night Shift Season 1/Night Shift - S01E02 - Dawn-thumb.jpg",
        videos));
    EXPECT_TRUE(picture_counts("smb://nas/m/Film (2011)/Film (2011)-thumb.jpg", videos));
    // Not a series' picture, or no video anywhere below it.
    EXPECT_FALSE(picture_counts("smb://nas/m/Holiday/IMG_0001.jpg", videos));
    EXPECT_FALSE(picture_counts("smb://nas/m/tv/Night/poster.jpg", videos));
    EXPECT_FALSE(picture_counts("smb://nas/m/Photos/poster.jpg", videos));
}

TEST(PictureCounts, ASeriesOnAShareGetsItsPosterFromAboveItsSeasons)
{
    const std::string show = "smb://nas/m/tv/Night Shift";
    ScanResult scan;
    scan.roots = {"smb://nas/m/tv"};
    FoundFile video;
    video.path = video.readable = show + "/Night Shift Season 1/Night.Shift.S01E01.mkv";
    video.size = 1000;
    scan.videos.push_back(video);
    FoundFile poster;
    poster.path = show + "/poster.jpg";
    poster.readable = "/download0/hui/net/1.jpg";
    ASSERT_TRUE(picture_counts(poster.path, {show + "/Night Shift Season 1"}));
    scan.images.push_back(poster);
    const Library library = Library::from_scan(scan, {{"smb://nas/m/tv", FolderContent::series}});
    ASSERT_EQ(library.size(), 1u);
    EXPECT_TRUE(library.movies()[0].show);
    EXPECT_EQ(library.movies()[0].poster, "/download0/hui/net/1.jpg");
}

TEST(MovieTitle, ReadsTheClassicNameWithYearInBrackets)
{
    const ParsedName name = parse_file_name("The Long Walk Home (2014).mkv");
    EXPECT_EQ(name.title, "The Long Walk Home");
    EXPECT_EQ(name.year, 2014);
    EXPECT_EQ(name.quality, "");
}

TEST(MovieTitle, ReadsASceneNameAndKeepsTheQuality)
{
    const ParsedName name = parse_file_name("the.long.walk.home.2014.1080p.BluRay.x264-GRP.mkv");
    EXPECT_EQ(name.title, "The Long Walk Home");
    EXPECT_EQ(name.year, 2014);
    EXPECT_EQ(name.quality, "1080p");
}

TEST(MovieTitle, AYearAsTheFirstWordIsTheTitle)
{
    const ParsedName name = parse_file_name("1917 (2019) 2160p.mp4");
    EXPECT_EQ(name.title, "1917");
    EXPECT_EQ(name.year, 2019);
    EXPECT_EQ(name.quality, "4K");
}

TEST(MovieTitle, ATitleThatContainsAYearKeepsIt)
{
    const ParsedName name = parse_file_name("2001 A Space Odyssey 1968.mkv");
    EXPECT_EQ(name.title, "2001 A Space Odyssey");
    EXPECT_EQ(name.year, 1968);
}

TEST(MovieTitle, UnderscoresAndBracketsAreSeparators)
{
    const ParsedName name = parse_file_name("night_train_[1987]_[4K].mp4");
    EXPECT_EQ(name.title, "Night Train");
    EXPECT_EQ(name.year, 1987);
    EXPECT_EQ(name.quality, "4K");
}

TEST(MovieTitle, ANameWithoutAnythingKnownStaysAsItIs)
{
    const ParsedName name = parse_file_name("Holiday Clips.avi");
    EXPECT_EQ(name.title, "Holiday Clips");
    EXPECT_EQ(name.year, 0);
}

TEST(MovieTitle, RecognisesVideoImageAndSubtitleFiles)
{
    EXPECT_TRUE(is_video_file("a.MKV"));
    EXPECT_TRUE(is_video_file("a.m2ts"));
    EXPECT_FALSE(is_video_file("a.jpg"));
    EXPECT_FALSE(is_video_file("noextension"));
    EXPECT_TRUE(is_image_file("poster.PNG"));
    EXPECT_TRUE(is_subtitle_file("a.en.srt"));
}

TEST(MovieTitle, SortKeyIgnoresArticlesAndPunctuation)
{
    EXPECT_EQ(sort_key("The Matrix"), "matrix");
    EXPECT_EQ(sort_key("A Quiet Place"), "quiet place");
    EXPECT_EQ(sort_key("Amélie"), "amlie");
    EXPECT_LT(sort_key("The Apartment"), sort_key("Brazil"));
}

constexpr const char *kIndex =
    "mediathek-index 1\n"
    "R\t/data/movies\n"
    "R\t/mnt/usb0/movies\n"
    "V\t/data/movies/Blue Harbor (2011).mkv\t4000000000\t1700000000\n"
    "I\t/data/movies/Blue Harbor (2011)-poster.jpg\t/data/mediathek/art/aa.jpg\n"
    "I\t/data/movies/Blue Harbor (2011)-fanart.jpg\t/data/mediathek/art/bb.jpg\n"
    "V\t/mnt/usb0/movies/Space Sagas/Saga One.mkv\t3000\t1600000000\n"
    "V\t/mnt/usb0/movies/Space Sagas/Saga Two.mkv\t3100\t1600000100\n"
    "S\t/data/movies/Blue Harbor (2011).en.srt\t/data/mediathek/art/cc.srt\n"
    "V\t/mnt/usb0/movies/Solo Film (2020)/video.mp4\t99\t1650000000\n"
    "I\t/mnt/usb0/movies/Solo Film (2020)/poster.jpg\n"
    "end\n";

TEST(MovieIndex, ParsesRootsAndFiles)
{
    ScanResult scan;
    ASSERT_TRUE(parse_index(kIndex, &scan));
    EXPECT_EQ(scan.roots.size(), 2u);
    EXPECT_EQ(scan.videos.size(), 4u);
    EXPECT_EQ(scan.images.size(), 3u);
    EXPECT_EQ(scan.subtitles.size(), 1u);
    EXPECT_EQ(scan.videos[0].size, 4000000000ull);
    EXPECT_EQ(scan.images[0].readable, "/data/mediathek/art/aa.jpg");
    EXPECT_EQ(scan.images[2].readable, scan.images[2].path); // no cache copy: same file
}

TEST(MovieIndex, RefusesAnIndexThatWasNotFinished)
{
    ScanResult scan;
    std::string text = kIndex;
    text.resize(text.size() - 4); // loses "end\n"
    EXPECT_FALSE(parse_index(text, &scan));
    EXPECT_FALSE(parse_index("something else\nend\n", &scan));
    EXPECT_FALSE(parse_index("", &scan));
}

TEST(MovieLibrary, PairsArtworkAndSubtitlesWithTheirMovie)
{
    ScanResult scan;
    ASSERT_TRUE(parse_index(kIndex, &scan));
    const Library library = Library::from_scan(scan);
    ASSERT_EQ(library.size(), 4u);

    const int blue = [&]
    {
        for (std::size_t i = 0; i < library.size(); ++i)
            if (library[i].title == "Blue Harbor")
                return static_cast<int>(i);
        return -1;
    }();
    ASSERT_GE(blue, 0);
    const Movie &movie = library[static_cast<std::size_t>(blue)];
    EXPECT_EQ(movie.year, 2011);
    EXPECT_EQ(movie.poster, "/data/mediathek/art/aa.jpg");
    EXPECT_EQ(movie.backdrop, "/data/mediathek/art/bb.jpg");
    ASSERT_EQ(movie.subtitles.size(), 1u);
    EXPECT_EQ(movie.subtitles[0].file, "/data/mediathek/art/cc.srt");
    EXPECT_EQ(movie.drive, "Internal");
    EXPECT_EQ(movie.collection, "");
}

TEST(MovieLibrary, ASoleFilmFolderGivesItsNameAndPosterButNoCollection)
{
    ScanResult scan;
    ASSERT_TRUE(parse_index(kIndex, &scan));
    const Library library = Library::from_scan(scan);
    for (const Movie &movie : library.movies())
    {
        if (movie.path.find("Solo Film") == std::string::npos)
            continue;
        EXPECT_EQ(movie.title, "Solo Film");
        EXPECT_EQ(movie.year, 2020);
        EXPECT_EQ(movie.poster, "/mnt/usb0/movies/Solo Film (2020)/poster.jpg");
        EXPECT_EQ(movie.collection, "");
        EXPECT_EQ(movie.drive, "USB 1");
        return;
    }
    FAIL() << "Solo Film missing";
}

TEST(MovieLibrary, ASharedFolderIsACollection)
{
    ScanResult scan;
    ASSERT_TRUE(parse_index(kIndex, &scan));
    const Library library = Library::from_scan(scan);
    int in_collection = 0;
    for (const Movie &movie : library.movies())
        if (movie.collection == "Space Sagas")
            ++in_collection;
    EXPECT_EQ(in_collection, 2);
}

TEST(MovieLibrary, ListsTheSameFileOnceAndSortsByTitle)
{
    ScanResult scan;
    ASSERT_TRUE(parse_index(kIndex, &scan));
    scan.videos.push_back(scan.videos[0]); // reachable through two roots
    const Library library = Library::from_scan(scan);
    ASSERT_EQ(library.size(), 4u);
    EXPECT_EQ(library[0].title, "Blue Harbor");
    EXPECT_EQ(library[1].title, "Saga One");
    EXPECT_GE(library.find(library[2].id), 0);
    EXPECT_EQ(library.find("nope"), -1);
}

// A folder per film with its subtitles in "subs", and the same movies folder
// reachable under a second name (a drive that ignores letter case does this).
TEST(MovieLibrary, ScansAFolderOnceWhateverItIsCalled)
{
    char pattern[] = "/tmp/mediathek-walk-XXXXXX";
    ASSERT_NE(mkdtemp(pattern), nullptr);
    const std::string base = pattern;
    const std::string movies = base + "/movies";
    for (const char *film : {"Aa (2001)", "Bb (2002)", "Cc (2003)"})
    {
        const std::string folder = movies + "/" + film;
        ASSERT_EQ(system(("mkdir -p '" + folder + "/subs'").c_str()), 0);
        std::ofstream(folder + "/" + film + ".mkv") << "x";
        std::ofstream(folder + "/subs/" + film + ".en.srt") << "x";
    }
    ASSERT_EQ(symlink(movies.c_str(), (base + "/Movies").c_str()), 0);

    const ScanResult scan = walk_folders({movies, base + "/Movies"});
    EXPECT_EQ(scan.roots.size(), 1u);
    EXPECT_EQ(scan.videos.size(), 3u);
    EXPECT_EQ(system(("rm -rf '" + base + "'").c_str()), 0);
}

TEST(MovieLibrary, FindsSubtitlesInASubsFolder)
{
    ScanResult scan;
    scan.roots = {"/data/movies"};
    const auto file = [](const char *path, const char *readable, std::uint64_t size)
    {
        FoundFile found;
        found.path = path;
        found.readable = readable;
        found.size = size;
        return found;
    };
    scan.videos = {file("/data/movies/Aa (2001)/Aa (2001).mkv", "", 10),
                   file("/data/movies/Bb (2002)/Bb (2002).mkv", "", 11),
                   file("/data/movies/Shared/One.mkv", "", 12),
                   file("/data/movies/Shared/Two.mkv", "", 13)};
    scan.subtitles = {
        file("/data/movies/Aa (2001)/Subs/2_French.srt", "/art/fr.srt", 0),
        file("/data/movies/Aa (2001)/Subs/3_English.srt", "/art/en.srt", 0),
        file("/data/movies/Bb (2002)/subs/Bb (2002).de.srt", "/art/de.srt", 0),
        file("/data/movies/Bb (2002)/subs/Bb (2002).de.forced.srt", "/art/def.srt", 0),
        file("/data/movies/Shared/subs/One.srt", "/art/one.srt", 0),
        file("/data/movies/Shared/subs/2_English.srt", "/art/other.srt", 0)};
    const Library library = Library::from_scan(scan);
    ASSERT_EQ(library.size(), 4u);
    for (std::size_t i = 0; i < library.size(); ++i)
    {
        const Movie &movie = library[i];
        // The language comes from the original file's name: the copy's name ("/art/en.srt" here,
        // a hash on a console) says nothing.
        if (movie.title == "Aa")
        {
            // alone: owns the folder, English first, then the rest in the order found
            ASSERT_EQ(movie.subtitles.size(), 2u);
            EXPECT_EQ(movie.subtitles[0].file, "/art/en.srt");
            EXPECT_EQ(movie.subtitles[0].language, "eng");
            EXPECT_EQ(movie.subtitles[1].file, "/art/fr.srt");
            EXPECT_EQ(movie.subtitles[1].language, "fre");
        }
        else if (movie.title == "Bb")
        {
            ASSERT_EQ(movie.subtitles.size(), 2u);
            EXPECT_EQ(movie.subtitles[0].file, "/art/de.srt");
            EXPECT_EQ(movie.subtitles[0].language, "ger");
            EXPECT_FALSE(movie.subtitles[0].forced);
            EXPECT_EQ(movie.subtitles[1].language, "ger");
            EXPECT_TRUE(movie.subtitles[1].forced);
        }
        else if (movie.title == "One")
        {
            ASSERT_EQ(movie.subtitles.size(), 1u); // shared: only its own name
            EXPECT_EQ(movie.subtitles[0].file, "/art/one.srt");
            EXPECT_EQ(movie.subtitles[0].language, "und"); // "One.srt" names no language
        }
        else
        {
            EXPECT_TRUE(movie.subtitles.empty()); // "Two" has none
        }
    }
}

TEST(MovieLibrary, SearchesMovieAndSeriesFoldersOnEveryDrive)
{
    const std::vector<std::string> roots = default_roots();
    const auto has = [&](const std::string &root)
    { return std::find(roots.begin(), roots.end(), root) != roots.end(); };
    for (const std::string drive :
         {"/data", "", "/mnt/usb0", "/mnt/usb7", "/mnt/ext0", "/mnt/ext1"})
    {
        EXPECT_TRUE(has(drive + "/movies")) << drive;
        EXPECT_TRUE(has(drive + "/Movies")) << drive;
        EXPECT_TRUE(has(drive + "/mediathek/movies")) << drive;
        EXPECT_TRUE(has(drive + "/mediathek/Movies")) << drive;
        EXPECT_TRUE(has(drive + "/tvshows")) << drive;
        EXPECT_TRUE(has(drive + "/series")) << drive;
        EXPECT_TRUE(has(drive + "/mediathek/tvshows")) << drive;
        EXPECT_TRUE(has(drive + "/mediathek/series")) << drive;
    }
    // helper/mt-scan.c keeps at most 256, and up to 8 extra folders on 12 drives come on top.
    EXPECT_EQ(roots.size(), 132u);
    EXPECT_LE(roots.size() + 8u * 12u, 256u);
}

// A collection folder is the first one under the root, also when the root is
// mediathek/movies, and the drive is still named from the path.
TEST(MovieLibrary, AMediathekMoviesFolderWorksLikeAMoviesFolder)
{
    ScanResult scan;
    scan.roots = {"/mnt/usb0/movies", "/mnt/usb0/mediathek/movies"};
    for (const char *path : {"/mnt/usb0/mediathek/movies/Space Sagas/Part One (2001).mkv",
                             "/mnt/usb0/mediathek/movies/Space Sagas/Part Two (2003).mkv",
                             "/mnt/usb0/movies/Blue Harbor (2011).mkv"})
    {
        FoundFile file;
        file.path = path;
        file.readable = path;
        scan.videos.push_back(file);
    }
    const Library library = Library::from_scan(scan);
    ASSERT_EQ(library.size(), 3u);
    int in_collection = 0;
    for (const Movie &movie : library.movies())
        if (movie.collection == "Space Sagas")
            ++in_collection;
    EXPECT_EQ(in_collection, 2);
    EXPECT_EQ(drive_label("/mnt/usb0/mediathek/movies/a.mkv"), "USB 1");
    EXPECT_EQ(drive_label("/data/mediathek/movies/a.mkv"), "Internal");
}

// A share or an extra folder often holds the usual folders itself: "Mediathek/Movies" and
// "Mediathek/TVShows". Its Movies folder is where the films are, as on a drive, not a
// collection named "Movies"; the collections are the folders below it.
TEST(MovieLibrary, AMoviesFolderInsideARootIsNotACollection)
{
    ScanResult scan;
    scan.roots = {"smb://nas/media/Mediathek", "/mnt/usb0/Media"};
    for (const char *path : {"smb://nas/media/Mediathek/Movies/Blue Harbor (2011).mkv",
                             "smb://nas/media/Mediathek/Movies/Quiet Fields (2015).mkv",
                             "smb://nas/media/Mediathek/Movies/Space Sagas/Part One (2001).mkv",
                             "smb://nas/media/Mediathek/Movies/Space Sagas/Part Two (2003).mkv",
                             "smb://nas/media/Mediathek/TVShows/Night Shift/S01E01.mkv",
                             "/mnt/usb0/Media/Filme/Paper Moons (2009).mkv",
                             "/mnt/usb0/Media/Filme/Long Roads (2012).mkv"})
    {
        FoundFile file;
        file.path = path;
        file.readable = path;
        scan.videos.push_back(file);
    }
    const Library library = Library::from_scan(scan);
    int films = 0;
    int in_saga = 0;
    for (const Movie &movie : library.movies())
    {
        if (movie.show)
            continue;
        ++films;
        EXPECT_NE(movie.collection, "Movies") << movie.path;
        EXPECT_NE(movie.collection, "Filme") << movie.path;
        if (movie.collection == "Space Sagas")
            ++in_saga;
    }
    EXPECT_EQ(films, 6);
    EXPECT_EQ(in_saga, 2);
}

TEST(MovieLibrary, NamesTheDrives)
{
    EXPECT_EQ(drive_label("/data/movies/a.mkv"), "Internal");
    EXPECT_EQ(drive_label("/mnt/usb0/movies/a.mkv"), "USB 1");
    EXPECT_EQ(drive_label("/mnt/usb3/movies/a.mkv"), "USB 4");
    EXPECT_EQ(drive_label("/mnt/ext1/movies/a.mkv"), "Drive 2");
    EXPECT_EQ(drive_label("ntfs://da0p1/Movies/a.mkv"), "NTFS drive");
}

TEST(MovieProgress, ResumesInTheMiddleAndForgetsTheCredits)
{
    ProgressStore store;
    EXPECT_FALSE(store.in_progress("a"));
    store.update("a", 5.0, 6000.0, 100); // too early to matter
    EXPECT_FALSE(store.in_progress("a"));
    store.update("a", 1500.0, 6000.0, 200);
    EXPECT_TRUE(store.in_progress("a"));
    EXPECT_DOUBLE_EQ(store.resume_position("a"), 1500.0);
    EXPECT_FLOAT_EQ(store.fraction("a"), 0.25f);
    store.update("a", 5600.0, 6000.0, 300); // 93 %: counts as watched
    EXPECT_TRUE(store.watched("a"));
    EXPECT_FALSE(store.in_progress("a"));
    EXPECT_DOUBLE_EQ(store.resume_position("a"), 0.0);
    store.update("a", 900.0, 6000.0, 400); // watched again from the start
    EXPECT_FALSE(store.watched("a"));
}

TEST(MovieProgress, ListsWhatIsInProgressNewestFirst)
{
    ProgressStore store;
    store.update("old", 600.0, 6000.0, 100);
    store.update("new", 600.0, 6000.0, 300);
    store.update("done", 5990.0, 6000.0, 200);
    const auto list = store.in_progress_recent();
    ASSERT_EQ(list.size(), 2u);
    EXPECT_EQ(list[0]->id, "new");
    EXPECT_EQ(list[1]->id, "old");
}

TEST(MovieProgress, SurvivesASaveAndRefusesAGarbledOne)
{
    ProgressStore store;
    store.update("aaaa1111", 1234.5, 7000.0, 1700000000);
    store.set_watched("bbbb2222", true, 1700000100);
    ProgressStore loaded;
    ASSERT_TRUE(loaded.decode(store.encode()));
    EXPECT_EQ(loaded.size(), 2u);
    EXPECT_NEAR(loaded.resume_position("aaaa1111"), 1234.5, 0.05);
    EXPECT_TRUE(loaded.watched("bbbb2222"));
    EXPECT_FALSE(loaded.dirty());
    EXPECT_FALSE(loaded.decode("garbage line\n"));
    EXPECT_EQ(loaded.size(), 0u);
}

TEST(MovieProgress, MarkingWatchedClearsTheResumePoint)
{
    ProgressStore store;
    store.update("a", 2000.0, 6000.0, 1);
    store.set_watched("a", true, 2);
    EXPECT_FALSE(store.in_progress("a"));
    store.set_watched("a", false, 3);
    EXPECT_FALSE(store.watched("a"));
    store.forget("a");
    EXPECT_EQ(store.find("a"), nullptr);
}

} // namespace

TEST(MediaSearch, FoldsCaseAccentsAndPunctuation)
{
    EXPECT_EQ(search_fold("Am\xC3\xA9lie"), "amelie");
    EXPECT_EQ(search_fold("\xC3\x9C"
                          "ber den D\xC3\xA4"
                          "chern"),
              "uber den dachern");
    EXPECT_EQ(search_fold("Stra\xC3\x9F"
                          "e"),
              "strasse");
    EXPECT_EQ(search_fold("  Spider-Man: Home!  "), "spider man home");
    EXPECT_EQ(search_fold(""), "");
}

TEST(MediaSearch, EveryWordMustMatchTheTitleAndNothingElse)
{
    Movie movie;
    movie.title = "Blue Harbor";
    movie.year = 2011;
    movie.collection = "Sea Stories";
    movie.genres = {35}; // Comedy
    EXPECT_TRUE(matches_search(movie, ""));
    EXPECT_TRUE(matches_search(movie, "harb"));
    EXPECT_TRUE(matches_search(movie, "BLUE harbor"));
    EXPECT_TRUE(matches_search(movie, "harbor blue"));
    EXPECT_FALSE(matches_search(movie, "blue red"));
    EXPECT_FALSE(matches_search(movie, "harbour"));
    // The year, the folder and the genres are not searched: a title does not turn up for them.
    EXPECT_FALSE(matches_search(movie, "2011"));
    EXPECT_FALSE(matches_search(movie, "sea"));
    EXPECT_FALSE(matches_search(movie, "comedy"));
}

TEST(MediaSearch, TheFileTitleStillFindsAFilmTmdbNamedOtherwise)
{
    Movie movie;
    movie.title = "Die Verurteilten";
    movie.file_title = "Shawshank";
    EXPECT_TRUE(matches_search(movie, "verurteilten"));
    EXPECT_TRUE(matches_search(movie, "shawshank"));
    EXPECT_FALSE(matches_search(movie, "redemption"));
}

TEST(MediaLibrary, KeepsTheFileTitleAndSortsAgainByNewTitles)
{
    ScanResult scan;
    scan.roots = {"/data/movies"};
    FoundFile a;
    a.path = "/data/movies/Alpha.mkv";
    a.size = 1;
    FoundFile b;
    b.path = "/data/movies/Beta.mkv";
    b.size = 2;
    scan.videos = {b, a};
    Library library = Library::from_scan(scan);
    ASSERT_EQ(library.size(), 2u);
    EXPECT_EQ(library[0].file_title, "Alpha");
    EXPECT_EQ(library[0].title, "Alpha");
    const std::string alpha = library[0].id;
    library.edit_all(
        [](Movie *movie)
        {
            if (movie->file_title == "Alpha")
                movie->title = "Zulu: The Return";
        });
    library.sort();
    EXPECT_EQ(library[0].title, "Beta");
    EXPECT_EQ(library[1].title, "Zulu: The Return");
    EXPECT_EQ(library[1].file_title, "Alpha");
    EXPECT_EQ(library.find(alpha), 1);
}

TEST(MediaGenreShelves, AFilmIsOnTheShelvesOfItsFirstTwoGenresAndNoOther)
{
    // Genre numbers: 18 Drama, 35 Comedy, 878 Science Fiction, 27 Horror, 28 Action.
    const std::vector<std::vector<int>> genres = {{18, 878, 28}, {878, 18}, {35, 18},
                                                  {27},          {},        {999999, 35, 27, 18}};
    std::vector<Movie> movies(genres.size());
    for (std::size_t i = 0; i < movies.size(); ++i)
        movies[i].genres = genres[i];

    EXPECT_EQ(main_genres(movies[0]), (std::vector<int>{18, 878}));
    EXPECT_TRUE(main_genres(movies[4]).empty());
    EXPECT_EQ(main_genres(movies[5]), (std::vector<int>{35, 27})); // the unnamed one is skipped

    const std::vector<GenreShelf> shelves = genre_shelves(movies);
    // Every genre that is a main one of some film has a shelf, even with a single film; Action
    // is only a third genre and has none.
    ASSERT_EQ(shelves.size(), 4u);
    EXPECT_EQ(shelves[0].genre, 18);
    EXPECT_EQ(shelves[0].movies, (std::vector<int>{0, 1, 2}));
    EXPECT_EQ(shelves[1].genre, 27); // Horror and Comedy and Sci-Fi: two films each ...
    EXPECT_EQ(shelves[1].movies, (std::vector<int>{3, 5}));
    EXPECT_EQ(shelves[2].genre, 35); // ... the lower genre number first
    EXPECT_EQ(shelves[2].movies, (std::vector<int>{2, 5}));
    EXPECT_EQ(shelves[3].genre, 878);
    EXPECT_EQ(shelves[3].movies, (std::vector<int>{0, 1}));
    EXPECT_TRUE(genre_shelves({}).empty());
}

std::vector<SubtitleChoice> files(std::initializer_list<const char *> languages)
{
    std::vector<SubtitleChoice> out;
    for (const char *language : languages)
    {
        SubtitleChoice choice;
        choice.language = language;
        out.push_back(choice);
    }
    return out;
}

SubtitleChoice track(const char *language, bool embedded, bool forced = false)
{
    SubtitleChoice choice;
    choice.language = language;
    choice.embedded = embedded;
    choice.forced = forced;
    return choice;
}

TEST(SubtitleOrder, ThePreferredLanguageComesFirstAndTheRestKeepTheirOrder)
{
    const std::vector<SubtitleChoice> languages = files({"eng", "ger", "fre", "ger"});
    EXPECT_EQ(subtitle_order(languages, "ger"), (std::vector<int>{1, 3, 0, 2}));
    EXPECT_EQ(subtitle_order(languages, "eng"), (std::vector<int>{0, 1, 2, 3}));
    EXPECT_EQ(subtitle_order(languages, ""), (std::vector<int>{0, 1, 2, 3}));
    EXPECT_EQ(subtitle_order(languages, "spa"), (std::vector<int>{0, 1, 2, 3})) << "none in it";
    EXPECT_TRUE(subtitle_order({}, "ger").empty());
}

TEST(SubtitleOrder, TheFilmsOwnTracksComeBeforeTheFilesBesideIt)
{
    // Two .srt files, then what the film holds.
    const std::vector<SubtitleChoice> tracks{track("ger", false), track("eng", false),
                                             track("eng", true), track("ger", true)};
    EXPECT_EQ(subtitle_order(tracks, "ger"), (std::vector<int>{3, 0, 2, 1}));
    EXPECT_EQ(subtitle_order(tracks, ""), (std::vector<int>{2, 3, 0, 1}));
}

// A forced track holds only a few lines: it shows on its own (below), Triangle never offers it.
TEST(SubtitleOrder, LeavesTheForcedTracksOut)
{
    const std::vector<SubtitleChoice> tracks{track("ger", true, true), track("ger", false),
                                             track("ger", true), track("eng", true),
                                             track("eng", false, true)};
    EXPECT_EQ(subtitle_order(tracks, "ger"), (std::vector<int>{2, 1, 3}));
    EXPECT_TRUE(subtitle_order({track("ger", true, true)}, "ger").empty());
}

TEST(ForcedSubtitle, TakesTheForcedTrackInTheLanguageTheFilmsOwnFirst)
{
    const std::vector<SubtitleChoice> tracks{track("ger", false), track("ger", false, true),
                                             track("eng", true), track("ger", true, true)};
    EXPECT_EQ(forced_subtitle(tracks, "ger"), 3);
    EXPECT_EQ(forced_subtitle({track("ger", false, true), track("eng", true, true)}, "ger"), 0);
    // No forced track in it, or no language: none.
    EXPECT_EQ(forced_subtitle(tracks, "eng"), -1);
    EXPECT_EQ(forced_subtitle(tracks, ""), -1);
    EXPECT_EQ(forced_subtitle({}, "ger"), -1);
}

AudioChoice sound(const char *language, bool default_track = false, bool extra = false,
                  bool best = false)
{
    AudioChoice choice;
    choice.language = language;
    choice.default_track = default_track;
    choice.extra = extra;
    choice.best = best;
    return choice;
}

TEST(AudioTrack, AutomaticTakesTheFilesChoice)
{
    // FFmpeg's pick, whatever its language.
    EXPECT_EQ(preferred_audio_track({sound("eng"), sound("ger", true, false, true)}, ""), 1);
    EXPECT_EQ(preferred_audio_track({sound("ger", true, false, true), sound("eng")}, ""), 0);
    // No pick: the track the file marks as its default, else the first.
    EXPECT_EQ(preferred_audio_track({sound("eng"), sound("fre", true)}, ""), 1);
    EXPECT_EQ(preferred_audio_track({sound("ger"), sound("eng")}, ""), 0);
    EXPECT_EQ(preferred_audio_track({}, ""), 0);
}

TEST(AudioTrack, ThePreferredLanguageWinsOverTheFilesDefault)
{
    const std::vector<AudioChoice> tracks{sound("eng", true, false, true), sound("ger"),
                                          sound("ger")};
    EXPECT_EQ(preferred_audio_track(tracks, "ger"), 1);
    EXPECT_EQ(preferred_audio_track(tracks, "eng"), 0);
    // None in that language: English, else the file's choice.
    EXPECT_EQ(preferred_audio_track({sound("und"), sound("eng")}, "ger"), 1);
    EXPECT_EQ(preferred_audio_track({sound("fre"), sound("ita", false, false, true)}, "ger"), 1);
    // Neither, and no pick: the file's default, else the first.
    EXPECT_EQ(preferred_audio_track({sound("und"), sound("fre", true)}, "ger"), 1);
    EXPECT_EQ(preferred_audio_track({sound("und"), sound("fre")}, "ger"), 0);
}

// A commentary or an audio description is never the film to start in when the film is there.
TEST(AudioTrack, AMainTrackComesBeforeACommentaryInTheSameLanguage)
{
    const std::vector<AudioChoice> tracks{sound("eng", true), sound("ger", false, true),
                                          sound("ger")};
    EXPECT_EQ(preferred_audio_track(tracks, "ger"), 2);
    // Within the language, the file's default first.
    EXPECT_EQ(preferred_audio_track({sound("ger"), sound("ger", true)}, "ger"), 1);
    // Only a commentary in it: still that one.
    EXPECT_EQ(preferred_audio_track({sound("eng", true), sound("ger", false, true)}, "ger"), 1);
}
