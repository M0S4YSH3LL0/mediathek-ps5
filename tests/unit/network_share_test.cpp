// Mediathek - Tests for network shares: what was typed, the saved list, paths, errors, the worker.
// Copyright (C) 2026 BlackBearReloaded
// SPDX-License-Identifier: GPL-3.0-or-later

#include "core/i18n.hpp"
#include "media/library.hpp"
#include "media/network_share.hpp"
#include "media/share_service.hpp"

#include <gtest/gtest.h>

#include <atomic>
#include <cerrno>
#include <chrono>
#include <functional>
#include <string>
#include <thread>
#include <vector>

namespace
{

using namespace hui::media;

NetworkShare make_share(const char *server, const char *path)
{
    NetworkShare share;
    share.server = server;
    share.path = path;
    return share;
}

TEST(NetworkShare, TidiesTheServer)
{
    EXPECT_EQ(clean_share_server(" 192.168.1.20 "), "192.168.1.20");
    EXPECT_EQ(clean_share_server("nas"), "nas");
    EXPECT_EQ(clean_share_server("my-nas.home"), "my-nas.home");
    EXPECT_EQ(clean_share_server("smb://nas"), "nas");
    EXPECT_EQ(clean_share_server("SMB://nas/"), "nas");
    EXPECT_EQ(clean_share_server("\\\\nas"), "nas");
    std::string rest;
    EXPECT_EQ(clean_share_server("\\\\nas\\Media\\Movies", &rest), "nas");
    EXPECT_EQ(rest, "Media/Movies");
    EXPECT_EQ(clean_share_server("smb://192.168.1.20/Media/", &rest), "192.168.1.20");
    EXPECT_EQ(rest, "Media");
    EXPECT_EQ(clean_share_server("nas", &rest), "nas");
    EXPECT_EQ(rest, "");
}

TEST(NetworkShare, RefusesWhatCannotBeAServer)
{
    EXPECT_EQ(clean_share_server(""), "");
    EXPECT_EQ(clean_share_server("  "), "");
    EXPECT_EQ(clean_share_server("smb://"), "");
    EXPECT_EQ(clean_share_server("my nas"), "");
    EXPECT_EQ(clean_share_server("user@nas"), "");
    EXPECT_EQ(clean_share_server("nas:445"), "");
    EXPECT_EQ(clean_share_server(".nas"), "");
    EXPECT_EQ(clean_share_server("nas\t"), ""); // a tab would break the saved list
    EXPECT_EQ(clean_share_server(std::string(kMaxShareServerLength + 1, 'a')), "");
}

TEST(NetworkShare, TidiesThePath)
{
    EXPECT_EQ(clean_share_path("Media"), "Media");
    EXPECT_EQ(clean_share_path(" /Media//Movies/ "), "Media/Movies");
    EXPECT_EQ(clean_share_path("Media\\Film Night (Archive)"), "Media/Film Night (Archive)");
    EXPECT_EQ(clean_share_path(""), "");
    EXPECT_EQ(clean_share_path("/"), "");
    EXPECT_EQ(clean_share_path("Media/../Other"), "");
    EXPECT_EQ(clean_share_path("./Media"), "");
    EXPECT_EQ(clean_share_path("Media/ /Movies"), "");
    EXPECT_EQ(clean_share_path("Media\tMovies"), "");
    EXPECT_EQ(clean_share_path("a..b/c.d"), "a..b/c.d");
}

TEST(NetworkShare, TakesUserAndPassword)
{
    std::string out;
    EXPECT_TRUE(clean_share_user("  family ", &out));
    EXPECT_EQ(out, "family");
    EXPECT_TRUE(clean_share_user("", &out));
    EXPECT_EQ(out, "");
    EXPECT_TRUE(clean_share_user("HOME\\family", &out));
    EXPECT_FALSE(clean_share_user("a\tb", &out));
    EXPECT_TRUE(clean_share_password(" s3cret pass ", &out));
    EXPECT_EQ(out, " s3cret pass "); // kept exactly as typed
    EXPECT_FALSE(clean_share_password("line\nbreak", &out));
    EXPECT_FALSE(clean_share_password(std::string(kMaxSharePasswordLength + 1, 'x'), &out));
}

TEST(NetworkShare, PathsOnAShare)
{
    const NetworkShare share = make_share("192.168.1.20", "Media/Movies");
    EXPECT_EQ(share_root(share), "smb://192.168.1.20/Media/Movies");
    EXPECT_TRUE(is_network_path("smb://nas/Media/x.mkv"));
    EXPECT_FALSE(is_network_path("/mnt/usb0/movies/x.mkv"));

    SmbPath parts;
    ASSERT_TRUE(split_smb_path("smb://nas/Media/Movies/Film (2019).mkv", &parts));
    EXPECT_EQ(parts.server, "nas");
    EXPECT_EQ(parts.share, "Media");
    EXPECT_EQ(parts.inside, "Movies/Film (2019).mkv");
    ASSERT_TRUE(split_smb_path("smb://nas/Media", &parts));
    EXPECT_EQ(parts.share, "Media");
    EXPECT_EQ(parts.inside, "");
    EXPECT_FALSE(split_smb_path("smb://nas", &parts));
    EXPECT_FALSE(split_smb_path("smb:///Media", &parts));
    EXPECT_FALSE(split_smb_path("smb://nas/", &parts));
    EXPECT_FALSE(split_smb_path("/data/movies/x.mkv", &parts));
}

TEST(NetworkShare, FindsTheShareOfAPath)
{
    const std::vector<NetworkShare> shares = {
        make_share("nas", "Media"), make_share("nas", "Media/Kids"), make_share("pc", "Films")};
    EXPECT_EQ(share_for(shares, "smb://nas/Media/Movies/x.mkv"), &shares[0]);
    EXPECT_EQ(share_for(shares, "smb://nas/Media/Kids/x.mkv"), &shares[1]); // the deeper one
    EXPECT_EQ(share_for(shares, "smb://nas/MediaOther/x.mkv"), nullptr);
    EXPECT_EQ(share_for(shares, "smb://pc/Films/x.mkv"), &shares[2]);
    EXPECT_EQ(share_for(shares, "/data/movies/x.mkv"), nullptr);
}

TEST(NetworkShare, SavedListRoundTrips)
{
    NetworkShare first = make_share("192.168.1.20", "Media/Movies");
    first.user = "family";
    first.password = "p\xC3\xA4ss word\\#1";
    first.content = FolderContent::movies;
    NetworkShare second = make_share("nas", "Series");
    second.content = FolderContent::series;
    const std::vector<NetworkShare> shares = {first, second};

    const std::string text = format_network_shares(shares);
    EXPECT_EQ(text.find("word"), std::string::npos); // the password is not there as typed
    EXPECT_EQ(parse_network_shares(text), shares);
}

TEST(NetworkShare, SavedListDropsWhatIsNotClean)
{
    const std::string text = "mediathek-shares 1\n"
                             "nas\tMedia\tuser\t70\tmovies\n"
                             "nas\tmedia\tother\t\t\n"               // the same folder again
                             "bad server\tMedia\t\t\t\n"             // not a name
                             "pc\t../x\t\t\t\n"                      // not a path
                             "pc\tFilms\t\tzz\t\n"                   // not hex
                             "pc\tShows\t\t\tsomething-new\n"        // a word not known: Automatic
                             "short\tline\n"                         // too few parts
                             "a\tA\t\t\t\nb\tB\t\t\t\nc\tC\t\t\t\n"; // past the limit
    const std::vector<NetworkShare> shares = parse_network_shares(text);
    ASSERT_EQ(shares.size(), kMaxNetworkShares);
    EXPECT_EQ(shares[0].server, "nas");
    EXPECT_EQ(shares[0].password, "p");
    EXPECT_EQ(shares[0].content, FolderContent::movies);
    EXPECT_EQ(shares[1].path, "Shows");
    EXPECT_EQ(shares[1].content, FolderContent::automatic);
    EXPECT_EQ(shares[2].server, "a");
    EXPECT_EQ(shares[3].server, "b");
    EXPECT_TRUE(parse_network_shares("something else\nnas\tMedia\t\t\t\n").empty());
}

TEST(NetworkShare, ContentGoesByTheRoot)
{
    NetworkShare share = make_share("nas", "Series");
    share.content = FolderContent::series;
    const RootContents contents = share_contents({share, make_share("nas", "Media")});
    ASSERT_EQ(contents.size(), 1u);
    EXPECT_EQ(contents.at("smb://nas/Series"), FolderContent::series);
}

TEST(NetworkShare, ClassifiesErrors)
{
    EXPECT_EQ(classify_share_error(-ECONNREFUSED,
                                   "Session setup failed with (0xc000006d) STATUS_LOGON_FAILURE."),
              ShareError::denied);
    EXPECT_EQ(classify_share_error(
                  -ENOENT, "Tree Connect failed with (0xc00000cc) STATUS_BAD_NETWORK_NAME."),
              ShareError::no_share);
    EXPECT_EQ(classify_share_error(-ENOENT, "Opendir failed with (0xc0000034) "
                                            "STATUS_OBJECT_NAME_NOT_FOUND."),
              ShareError::no_folder);
    EXPECT_EQ(classify_share_error(-ETIMEDOUT, ""), ShareError::unreachable);
    EXPECT_EQ(classify_share_error(-EINVAL, "Invalid address:nas.local"), ShareError::unreachable);
    EXPECT_EQ(classify_share_error(-EIO, "Something odd"), ShareError::other);
}

TEST(NetworkShare, TriesAgainOnlyWhenTheShareItselfWasRefused)
{
    EXPECT_TRUE(refused_at_the_share(
        -EACCES, "Tree Connect failed with (0xc0000022) STATUS_ACCESS_DENIED. "));
    // A wrong password is not tried twice: some servers lock the account after a few.
    EXPECT_FALSE(refused_at_the_share(
        -ECONNREFUSED, "Session setup failed with (0xc000006d) STATUS_LOGON_FAILURE."));
    EXPECT_FALSE(refused_at_the_share(
        -EACCES, "Session setup failed with (0xc0000022) STATUS_ACCESS_DENIED."));
    EXPECT_FALSE(refused_at_the_share(
        -ENOENT, "Tree Connect failed with (0xc00000cc) STATUS_BAD_NETWORK_NAME."));
    EXPECT_FALSE(refused_at_the_share(-ETIMEDOUT, ""));
    EXPECT_FALSE(refused_at_the_share(0, ""));
}

TEST(NetworkShare, SaysWhatWentWrong)
{
    hui::i18n::set_language(hui::i18n::Language::english);
    const NetworkShare share = make_share("192.168.1.20", "Media/Movies");
    ShareListing listing;
    EXPECT_EQ(share_error_text(share, listing), "");
    listing.error = ShareError::no_share;
    EXPECT_EQ(share_error_text(share, listing), "The server has no share called Media.");
    listing.error = ShareError::unreachable;
    EXPECT_NE(share_error_text(share, listing).find("192.168.1.20"), std::string::npos);
    listing.error = ShareError::other;
    listing.detail = "odd";
    EXPECT_EQ(share_error_text(share, listing), "The server said: odd");
}

TEST(NetworkShare, NamesTheDriveAndCopies)
{
    hui::i18n::set_language(hui::i18n::Language::english);
    EXPECT_EQ(drive_label("smb://192.168.1.20/Media/x.mkv"), "Network");
    const std::string copy = network_copy_name("smb://nas/Media/Film/poster.JPG");
    EXPECT_EQ(copy.size(), 8u + 4u);
    EXPECT_EQ(copy.substr(8), ".jpg");
    EXPECT_NE(copy, network_copy_name("smb://nas/Media/Other/poster.JPG"));
    EXPECT_EQ(network_copy_name("smb://nas/Media/noextension").size(), 8u);
}

TEST(NetworkShare, SkipsTheNasOwnFolders)
{
    EXPECT_TRUE(skip_share_entry("@eaDir"));
    EXPECT_TRUE(skip_share_entry("#recycle"));
    EXPECT_TRUE(skip_share_entry("$RECYCLE.BIN"));
    EXPECT_TRUE(skip_share_entry(".DS_Store"));
    EXPECT_TRUE(skip_share_entry("System Volume Information"));
    EXPECT_FALSE(skip_share_entry("Movies"));
    EXPECT_FALSE(skip_share_entry("2001 (1968).mkv"));
}

TEST(NetworkShare, IndexRoundTripsAndScansMerge)
{
    ScanResult network;
    network.roots = {"smb://nas/Media"};
    FoundFile video;
    video.path = "smb://nas/Media/Night Train (2019)/Night Train (2019).mkv";
    video.readable = video.path;
    video.size = 123456789;
    video.mtime = 1700000000;
    network.videos.push_back(video);
    FoundFile poster;
    poster.path = "smb://nas/Media/Night Train (2019)/poster.jpg";
    poster.readable = "/download0/hui/net/0badf00d.jpg";
    network.images.push_back(poster);

    ScanResult parsed;
    ASSERT_TRUE(parse_index(format_index(network), &parsed));
    ASSERT_EQ(parsed.videos.size(), 1u);
    EXPECT_EQ(parsed.videos[0].path, video.path);
    EXPECT_EQ(parsed.videos[0].size, video.size);
    EXPECT_EQ(parsed.videos[0].mtime, video.mtime);
    ASSERT_EQ(parsed.images.size(), 1u);
    EXPECT_EQ(parsed.images[0].readable, poster.readable);
    EXPECT_EQ(parsed.roots, network.roots);

    ScanResult local;
    local.roots = {"/data/movies"};
    FoundFile own;
    own.path = "/data/movies/Harbour Lights.mkv";
    own.readable = own.path;
    local.videos.push_back(own);
    const ScanResult both = merge_scans(local, network);
    EXPECT_EQ(both.roots.size(), 2u);
    EXPECT_EQ(both.videos.size(), 2u);
    EXPECT_EQ(both.images.size(), 1u);

    // A kept listing keeps what is on a share still in the list, and nothing of the drives.
    const ScanResult kept = under_shares(both, {make_share("nas", "Media")});
    EXPECT_EQ(kept.roots, network.roots);
    EXPECT_EQ(kept.videos.size(), 1u);
    EXPECT_EQ(kept.images.size(), 1u);
    EXPECT_TRUE(under_shares(both, {make_share("nas", "Other")}).videos.empty());

    // A film on the share is a film like any other: its poster is the local copy, its
    // collection is named from the share's root, and a series folder in it holds series.
    FoundFile episode;
    episode.path = "smb://nas/Media/Series/Quiet Coast/Season 1/Quiet Coast S01E02.mkv";
    episode.readable = episode.path;
    episode.size = 1000;
    ScanResult with_series = both;
    with_series.videos.push_back(episode);
    const Library library = Library::from_scan(with_series);
    EXPECT_EQ(library.film_count(), 2u);
    EXPECT_EQ(library.show_count(), 1u);
    for (const Movie &movie : library.movies())
        if (movie.path == video.path)
        {
            EXPECT_EQ(movie.poster, poster.readable);
            EXPECT_EQ(movie.drive, "Network");
        }
}

TEST(NetworkShare, SameScanTellsWhetherAnythingChanged)
{
    const auto file = [](const char *path, std::uint64_t size)
    {
        FoundFile found;
        found.path = path;
        found.readable = path;
        found.size = size;
        found.mtime = 1700000000;
        return found;
    };
    ScanResult scan;
    scan.roots = {"smb://nas/m"};
    scan.videos = {file("smb://nas/m/One.mkv", 10), file("smb://nas/m/Two.mkv", 20)};
    scan.images = {file("smb://nas/m/One.jpg", 5)};
    scan.subtitles = {file("smb://nas/m/One.srt", 3)};
    EXPECT_TRUE(same_scan(ScanResult{}, ScanResult{}));
    EXPECT_TRUE(same_scan(scan, scan));
    EXPECT_FALSE(same_scan(scan, ScanResult{}));

    // The list kept for the next start says as much as the scan did.
    ScanResult kept;
    ASSERT_TRUE(parse_index(format_index(scan), &kept));
    EXPECT_TRUE(same_scan(scan, kept));

    ScanResult other = scan;
    other.videos.pop_back();
    EXPECT_FALSE(same_scan(scan, other));
    other = scan;
    other.videos[0].mtime += 1;
    EXPECT_FALSE(same_scan(scan, other));
    other = scan;
    other.roots.push_back("smb://nas/n");
    EXPECT_FALSE(same_scan(scan, other));
    // A poster replaced under the same name.
    other = scan;
    other.images[0].size = 6;
    EXPECT_FALSE(same_scan(scan, other));
    other = scan;
    other.subtitles.clear();
    EXPECT_FALSE(same_scan(scan, other));

    // An index of the scan helper, or of an earlier version: a picture may have been replaced.
    ScanResult old;
    ASSERT_TRUE(parse_index("mediathek-index 1\nR\t/data/movies\nV\t/data/movies/A.mkv\t9\t1\n"
                            "end\n",
                            &old));
    EXPECT_TRUE(same_scan(old, old));
    ASSERT_TRUE(
        parse_index("mediathek-index 1\nI\t/data/movies/A.jpg\t/data/art/1.jpg\nend\n", &old));
    ASSERT_EQ(old.images.size(), 1u);
    EXPECT_FALSE(same_scan(old, old));
}

TEST(ShareService, ScansAndChecksInTheBackground)
{
    std::atomic<int> calls{0};
    ShareService service(
        [&](const NetworkShare &share)
        {
            ++calls;
            ShareListing listing;
            if (share.server == "down")
                listing.error = ShareError::unreachable;
            else
                listing.scan.roots = {share_root(share)};
            return listing;
        });
    const auto wait_for = [](const std::function<bool()> &ready)
    {
        // ready() takes the answer: it is asked once per turn and its true is the result.
        for (int i = 0; i < 400; ++i)
        {
            if (ready())
                return true;
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        return false;
    };

    service.scan({make_share("nas", "Media"), make_share("down", "Media")});
    std::vector<ShareListing> listings;
    ASSERT_TRUE(wait_for([&] { return service.take_scan(&listings); }));
    ASSERT_EQ(listings.size(), 2u);
    EXPECT_TRUE(listings[0].ok());
    EXPECT_EQ(listings[0].scan.roots.front(), "smb://nas/Media");
    EXPECT_EQ(listings[1].error, ShareError::unreachable);
    EXPECT_FALSE(service.scanning());
    EXPECT_FALSE(service.take_scan(&listings)); // handed out once

    service.check(make_share("pc", "Films"));
    ShareListing checked;
    ASSERT_TRUE(wait_for([&] { return service.take_check(&checked); }));
    EXPECT_EQ(checked.scan.roots.front(), "smb://pc/Films");
    EXPECT_EQ(calls.load(), 3);
}

} // namespace
