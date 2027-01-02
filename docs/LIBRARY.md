# Your library

Where Mediathek looks for films and series, how it names them, and where their pictures and
subtitles go.

## Films

Put films anywhere below a `movies` or `mediathek/movies` folder (`Movies` works too), up to
six levels deep:

```
/data/movies/Blue Harbor (2011)/Blue Harbor (2011).mkv
/mnt/usb0/mediathek/movies/Space Sagas/Orbital Dawn (2010).mkv
```

It searches `movies` and `mediathek/movies`, and the [series folders](#series), on `/data`,
`/`, `/mnt/usb0-7` and `/mnt/ext0-1`, and on [NTFS drives](#ntfs-drives). Press **Options** to
scan again.

Messy names are read too: `blue.harbor.2011.2160p.BluRay.x265-GRP.mkv` is
*Blue Harbor (2011)*.

- **Collections:** a subfolder with two or more films becomes its own shelf.
- **Pictures:** `<film>-poster.jpg` and `<film>-fanart.jpg` beside the film. A film
  alone in its folder can also use `poster.jpg`, `folder.jpg` or `cover.jpg`, and
  `fanart.jpg` or `backdrop.jpg`. Your own pictures always win over fetched ones.
- **Audio language:** if a file does not say, its name can: `Film (2011) German DL.mkv`
  is listed as German.

## Other folders

Films or series somewhere else? Add the folder in **Settings > Library > Add folder**: a full
path such as `/mnt/usb0/Media`, or just a name such as `Media`, which is then looked for on
every drive. Up to eight. Left and right on a folder choose what it holds:

- **Automatic** (the default): a `series`, `Serien`, `tvshows` or `TV Shows` folder anywhere
  inside it holds series, one folder per series; a file with an episode mark is an episode;
  everything else is a film. A `movies`, `Movies`, `films` or `Filme` folder inside it is
  where the films are, as on a drive: its subfolders are the collections, not the folder itself.
- **Movies:** every video in it is a film, episode marks or not.
- **Series:** every video in it is an episode, and the first folder below it is the series,
  as in `tvshows`.

Choose a folder to remove it. Cross on the "No media found" screen goes straight there.

## Network shares

Films and series on a NAS or a computer are played straight from it, over SMB (the Windows
file sharing that NAS boxes offer). Add one in **Settings > Library > Add network share**; the
keyboard asks for four things, one after another:

1. **Server:** its IP address, such as `192.168.1.20`. A name works when your router's DNS
   knows it; `nas.local` and Windows network names mostly do not, so the IP address is the
   safe choice. `192.168.1.20/Media/Movies` typed whole fills in the next step too.
2. **Share and folder:** the share's name, and a folder in it if you like: `Media` or
   `Media/Movies`.
3. **User name:** empty for guest access; `DOMAIN\name` names a domain.
4. **Password:** empty when there is none.

**Connect** then looks at the share once before it is added: it says when nothing answers,
when the user or the password is refused, or when the share or the folder is not there, and
**Edit** goes back with what you typed. Up to four shares; each is listed again at every scan,
and left and right choose what it holds, as for a folder (Automatic, Movies, Series).

- **Pictures and subtitles:** posters, wallpapers and `.srt` files beside the films are
  copied into the app's storage at each scan (only those that changed), so they show as for a
  film on a drive.
- **A NAS that is off:** its films and series are left out until it answers again; a message
  says so after the scan, and its row in Settings tells why. The last list is kept, so they
  are there at once at the next start while the NAS wakes up.
- **The password** is kept in the app's own storage (`/download0/hui/network-shares.txt`),
  which only the app reads. A user with read access to the media share is enough.
- **Speed:** a film is read over the network as it plays. A wired connection is the safe
  choice for 4K remuxes.

## NTFS drives

The PS5 itself reads USB drives formatted as exFAT or FAT32. A drive formatted as NTFS (as
Windows formats large drives) is read by Mediathek on its own, without changing anything on it:
plug it in and press **Options**. The same folders count as on any drive (`movies`, `Movies`,
`TVShows`, `mediathek/movies` ...), and so do [other folders](#other-folders) given by name. A
film from it says *NTFS drive* on its details page.

- **Read only:** Mediathek never writes to the drive; resume points and covers are kept in the
  app's storage as for every film.
- **Not read:** files compressed or encrypted by Windows (the blue or green names in Explorer),
  and a file in an extreme number of pieces. They are left out of the library; copy them
  without compression to play them.
- **A drive with several partitions:** each NTFS partition on it is read.

## Series

Put series in a `tvshows` or `series` folder (also `TV Shows`, `mediathek/tvshows` and
`mediathek/series`), one folder per series, with season folders inside or not:

```
/data/tvshows/Tidewater County/Season 1/Tidewater.County.S01E01.mkv
/mnt/usb0/series/Starfall Station/season2/Starfall Station - 2x03 - Ballast.mkv
```

- **Episodes:** the name gives the season and the episode: `S01E02`, `s1e2`, `1x02` or
  `S01 E02`. Without one, a season folder (`Season 1`, `Season1`, `season 01`, `Staffel 1`,
  `S01`, `Specials`) gives the season and a number in the name (`E05`, `Episode 5`,
  `05 - Title`) the episode.
- **Anywhere else:** a file whose name has such a mark is an episode in any searched folder,
  of the series its folder is named after (or the name before the mark).
- **Pictures:** `poster.jpg` and `fanart.jpg` in the series' folder.
- **Watched:** Triangle on Home marks a whole series watched, or unwatched again; an episode
  is marked on its own on the details page.
- **Up next:** in the player, R1 starts the next episode, and in an episode's last 40 seconds
  a card counts down to it; L1 starts the episode again, and L1 twice in a row the one before.

![Up next in the player](screenshots/up-next.jpg)

## Subtitles

- **Where they come from:** the tracks inside the film (text: SubRip, ASS, mov_text,
  WebVTT; pictures: PGS, VobSub, DVB), and `.srt` files named after the film, beside it or
  in a `subs` folder (a film alone in its folder owns all of `subs`; up to eight). A file's
  language comes from the name (`Film.de.srt`, `English.srt`) or else from the words inside.
- **Switching:** a film starts without subtitles unless *Force subtitles* is on; Triangle
  switches them on and steps through them all, the preferred language first, and in it
  the film's own tracks before the files. Its message says which: "German · embedded",
  "German · SRT", "English · SDH · embedded".
- **Forced subtitles:** a forced track holds only the lines in another language than the
  film's: a sign, a scene abroad. While no full subtitles are on, it shows by itself, in the
  *Subtitle language*, or with None in the language of the sound track playing (it follows
  Square). The film's own forced track comes before a file (`Film.de.forced.srt`). Triangle
  does not offer forced tracks: switching full subtitles off brings them back.

## How it finds your files

A sandboxed PS5 title can open a file by its path but cannot list a folder. So
Mediathek sends a small helper (`helper/mt-scan.c`) to the ELF loader on `127.0.0.1:9021`.
The helper walks the folders and hands the listing and copies of small pictures and
subtitles back over `127.0.0.1`, read-only. The app saves them under `/download0/hui`
(`mediathek-index.txt` and `art/`), so it works from any drive or mount, and reads the
last index at start-up, which is why the library opens at once. NTFS drives are read
through a second helper (`helper/mt-disk.c`), which only hands the app the drive's raw
bytes, read-only, on `127.0.0.1`.

Covers, descriptions and file facts live in `/download0/hui` and survive a rescan, as
does the day each film and episode was first found (`added.txt`), which is what
*Recently Added* goes by: a copied file often keeps its old modification time.
