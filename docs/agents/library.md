# Library notes for agents

What is not obvious about the scan, the files the app writes, TMDB, series, network shares and
NTFS drives.
[AGENTS.md](../../AGENTS.md) points here; read it first.

**Extra folders reach the helper inside its own bytes.** The loader runs a payload with no
arguments, so `mt-scan.c` has a 20 KB `volatile` block `extra_roots` in its data that starts with
the mark `MT-EXTRA-ROOTS-1\n`; before sending, `Scanner::start` finds the mark and writes the roots
there, one a line (`media::embed_helper_roots`; the mark and the size are written in both files,
change both). The helper scans them after its own folders. The viewer's list (Settings > Library,
`Services::scan_folders`, at most 8) is kept in `/download0/hui/scan-folders.txt`, one a line: a
path starting with `/` is that folder, any other name is looked for on every drive
(`scan_folder_roots`). After a tab comes `movies` or `series` when the viewer chose what the
folder holds (`media::FolderContent`, left and right on its row; Cross there opens the remove
dialog, not the next choice); no tab is Automatic. `root_contents` turns that into a map of roots
for `Library::from_scan`; the helper never sees it. Automatic makes a series root of the first
folder below the root named like one (`is_series_folder`), so `Media/Serien/Show/...` works as
under `tvshows`; Movies makes no episodes at all. Two helpers at once would write the same index, so a change during a scan
waits for it. The log says `[HUI] scan extra roots=N embedded`; `NOT embedded` means an old helper.
A film's collection is named from the deepest root it is under, as an extra folder may hold a
`movies` folder; below a root not named like one, from the first folder that is
(`is_movies_folder`: movies, films, filme), so a share or extra folder holding `Movies` and
`TVShows` gives no collection named "Movies". This holds whatever the folder's content choice.

**Where things are written.** App-writable storage is `/download0/hui`: the local drive scan's
index (`mediathek-index.txt`) and art/subtitle copies (`art/`), covers, wallpapers and descriptions
in `covers/` (a description is `<id>.txt`; an empty
one is stored as `"\n"` so TMDB is not asked again, because `CoverStore::exists`
needs size > 0; likewise `<id>.rating` is `"0"` and `<id>.genres` is `"-"` when TMDB has
none, and `<id>.title` is `"\n"`, `<id>.year` `"0"`; a series adds `<id>.tmdb`, TMDB's number for it, and
`<id>-s<N>.txt` and `<id>-s<N>.year` per season, its episodes `<episode id>.txt` and `.title`), what a file contains in
`info/<id>.info` (an episode's under its own id), an episode's skip times in `skip/<id>.skip`, the extra scan folders in `scan-folders.txt`,
resume points beside them, and in `added.txt` when a scan first found each film and episode
(`media::AddedStore`, by id; `Movie::added` is that, not the file's time, which a copy keeps; the
first start with no file seeds it from the files' times, and entries are never dropped, so a
drive plugged in again is not "new"). Settings are read from
`/app0/mediathek.env`. When `/download0/hui/mediathek-index.txt` is missing (first start after
updating from 1.3.1 or earlier), `Scanner::load_cached` falls back once to
`/app0/mediathek-index.txt`; any old `/data/homebrew/PPSA66120/mediathek-index.txt` and `art/` stay
behind unused.

**TMDB.** A v3 key or a v4 token. One request per film brings the poster, the
wallpaper and the description (`overview`), and only for a film with no cover:
`missing_covers` skips every film that has a poster, its own or a fetched one
(fetched art is kept in `/download0/hui/covers` and filled back in at start-up),
so a rescan or restart asks TMDB about new films only; "Refresh cover and info"
is the way to fetch the rest. A film's genres are TMDB's list, up to four, in no
order of importance; the details page and the Home shelves use the first two
(`main_genres`). A film's title is TMDB's (`<id>.title`, filled in by `CoverStore::fill`, which
re-sorts nothing: `main.cpp` calls `Library::sort` after it, and the design finds the focused and
the playing film again by id); `Movie::file_title`, from the file name, is what TMDB is searched
with, what is shown until TMDB has answered or when it knows no title, and what search also
matches. A film's or series' year is the file or folder name's; only without one is TMDB's
(`<id>.year`: the release, or the first air date) used, and a season's year (`<id>-s<N>.year`, its
air date) is shown beside its name on the details page. Fetched pictures never replace
pictures the user put beside the film. The language follows the app unless
`TMDB_LANGUAGE` says otherwise. The app has its own DNS client and a CA bundle
in `assets/certs`; `DNS_SERVER` helps behind a router that blocks public DNS. A series is
searched on `/search/tv`, then each season is one request (`/tv/<id>/season/<n>`) for its
description and its episodes' names and descriptions; `missing_covers` asks again for a season
with no file or no year file or an episode with no description (one added since), and without searching, as
`<id>.tmdb` keeps the number. A season TMDB answers with 404 is stored empty. TV genres are
turned into film genres (`tv_genres_as_films`) so the shelves can mix both.

**Series.** A series is a `Movie` with `show` set: no file of its own, its episodes in
`seasons` (numbered seasons first, the specials last), its id `"tv"` and a hash of its name, so
nothing of a film's ever meets it; each `Episode` has an id made like a film's, and resume points,
file facts and descriptions are kept under it. `Library::from_scan` makes one of every video
under a series folder (`is_series_folder`), and of every file with an `SxxEyy` / `1x02` mark
anywhere else (`parse_episode_name`); a marked file with no name to file it under ("S01E02.mkv"
straight in `movies`) stays a film. The series is the first folder below a series root, else the
file's folder, or the one above a season folder (`season_of_folder`). The episode up next
(`media::show_progress`) is the one under way, else the first not seen after the last one
finished, else the first; the design keeps it per series in `show_states_`, rebuilt in `rebuild()`.
Playing an episode makes a `Movie` of it (`playing_item_`, the series' title, the episode's file),
so the stage, subtitles and resume points do not care; `playing_ref_` is where it is in the series.
R1 in the player plays `upcoming()`; L1 starts the film again, and a second L1 within
`kDoublePressSeconds` (1 s) plays `earlier()` (`media::previous_episode`) from its beginning; the last `kUpNextSeconds` (40) show a card, and the end starts
the next one. The preview's samples have series too (`tvshows/`, `series/` beside `movies/`); its
`SamplePlayer` (`host/snapshot_main.cpp`) gives episodes 45 minutes, and it writes a resume point
in an episode's last seconds, which the app itself never keeps (92 % is watched), to picture the card.

**When the library is made.** The three parts (drives, shares, NTFS) arrive one after another, and
`adopt` in `main.cpp` runs after each, on the thread that draws. It makes the library again only
when a part changed (`same_scan`), a folder's content or the language did; a large library takes
several frames. For this the kept lists carry the size and time of pictures and subtitles. The
scan helper's index does not, so a drive with pictures always counts as changed. A new way to change what
the library shows must set `stale`.

**Network shares.** A NAS is read over SMB 2/3 with libsmb2 (PacBrew, `PACBREW_PACKAGES` in the
`Makefile`, linked statically, LGPL), its sync API only. The helper never sees a share: the app
lists it itself on `media::ShareService`'s worker (`ps5::list_share`, 20 s timeout, 5 levels
deep), after the helper's own scan or alone. A file on a share is the path
`smb://server/share/folder/file.mkv` everywhere (library, ids, resume points), so a film's id does
not change with the drive; `ps5::MediaFile` opens it (its own connection per open, `smb2_pread`
at most the server's max read size) for the player and the probe, both through FFmpeg's custom
AVIO. Pictures and subtitles beside the films, and a series' own pictures in the folder above its
seasons (`picture_counts`, which leaves out episode stills), are copied into `/download0/hui/net/<crc>.<ext>`
(only when the size changed) and are their entries' `readable` path. The shares are kept in
`/download0/hui/network-shares.txt` (`mediathek-shares 1`, a tab between fields, the password in
hex: that hides it from a glance, it is not encryption; never log it), at most
`kMaxNetworkShares` (4), and their last listing in `/download0/hui/network-index.txt` (the
helper's index format), loaded at start so the films are there while the NAS wakes. A share that
does not answer keeps nothing of the old listing: its films go until the next scan, its row
says why (`Services::share_problems`). *Add network share* (Settings > Library) is four
`ui::InputPrompt` steps, then `Services::check_share` lists the share once (`take_check`) before
it is saved. A user left empty connects as `guest`; `DOMAIN\user` sets the domain. libsmb2 6.1
signs the tree connect of SMB 3.1.1 for a guest too, which Samba refuses, so `connect_share` then
tries once more over 3.0.2; drop that when PacBrew's libsmb2 has 3ac94fa. The server must
be an IP or a name the DNS server knows: `mt_getaddrinfo` has no mDNS or NetBIOS. libsmb2 brings
the imports `readv`, `writev`, `select`, `random`, `srandom` and `asprintf`; `getprotobyname` and
`getlogin_r` are answered in `libc_gaps.c` so no new module is needed. The preview fakes the check
(`192.168.1.99` fails, anything else finds 14 videos). The log: `[HUI] network shares=N`,
`[HUI] share <server>: N videos, M pictures and subtitles in T ms`, `connect failed (code) ...`,
`opened, N MB, reads of K KB`. Checked on the console: the app starts with libsmb2, adds a real
NAS and plays from it. Still open: whether a 4K remux reads fast enough (one request at a time, no
read-ahead).

**NTFS drives.** The console mounts exFAT and FAT32 sticks at `/mnt/usbN`; an NTFS disk is only
a raw `/dev/daN`, which a payload can read and the app's sandbox cannot even see. So the app reads
NTFS itself (`media::NtfsVolume`, `src/media/ntfs_volume.cpp`, ported from EVO Player's
`evo_ntfs.c`) through a second helper, `helper/mt-disk.c` (`assets/helper/mt-disk.elf`), sent to
the loader like `mt-scan.elf` (`ps5::send_payload`) when port 9790 does not answer, then tried
30 x 100 ms. The helper listens on 127.0.0.1 only and **never writes**: it opens whole disks
`daN` read-only. After `LIST` (the disk names) or `OPEN daN` (one line back, `OK` or why), a
client sends 12-byte requests (u64 offset, u32 length, little-endian), each answered with an i32
count and the bytes; offsets and lengths are 4 KiB aligned (`media::kBlockAlign`), at most 1 MiB
(`kMaxBlockRead`). A thread per client; it exits 30 s after its last client left, so the next
scan or film starts it again. `ps5::HelperDisk` is the client (10 s socket timeouts).
`find_ntfs_volumes` finds a volume on the whole disk, in an MBR partition (LBA x 512 or x 4096)
or a GPT one; an exFAT partition on the same disk is passed over. A file there is the path
`ntfs://da0p1/Movies/x.mkv` (`da0` for a volume on the whole disk; `media::split_ntfs_path`)
everywhere, as `smb://` is, and `drive_label` names it "NTFS drive". The listing runs on
`media::DriveService`'s worker after each scan (`ps5::list_ntfs`), looks for
`default_folder_names()` and the extra folders given by name (not those with a `/`), matched
case-insensitively through the volume's `$UpCase`, 5 levels deep; pictures (up to 16 MiB) and
subtitles (up to 4 MiB) beside a video are copied into `/download0/hui/net/<crc>.<ext>` as for a
share, and the listing is kept in `/download0/hui/ntfs-index.txt`, loaded at start.
`ps5::MediaFile` opens an `ntfs://` path with its own helper connection and volume (one helper
read per FFmpeg read). Everything read from the disk is capped, as a damaged or hostile disk must
fail cleanly on the fixed heap: 65536 runs, 100000 entries per folder, 32 levels, a 1 MiB
attribute list, records of 4 KiB; a run outside the volume is damage. Compressed and encrypted
files are refused (listed in the log, not in the library), as are files too fragmented for the
caps; sparse runs and the unwritten tail read as zeros. The tests read four small NTFS images in
`tests/fixtures/ntfs/` (`.sparse`: only the written sectors), made by
`tools/make-ntfs-fixtures.sh` (mkntfs and ntfs-3g, no root) and `tools/pack-sparse-image.py`. The
preview lists the *Space Sagas* collection as on `ntfs://da0p1/Movies`. The log:
`[HUI] ntfs disks=... volumes=N`, `[HUI] ntfs <volume> "<label>": N videos, M pictures and
subtitles in T ms`, `[HUI] ntfs refused N videos (...)`, `[HUI] ntfs helper started ok`,
`[HUI] ntfs <volume>: opened, N MB` or `open failed (why)`. Checked on the console in 1.3.0:
an NTFS USB drive with a few films is found and its films play.
