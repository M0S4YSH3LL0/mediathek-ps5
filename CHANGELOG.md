# Changelog

## Unreleased

- New: **Skip credits**, a setting of its own beside *Skip intros* (Settings > Playback >
  Series). On *Automatically*, the next episode starts as soon as an episode's end credits do,
  as it would at the end of the file; after the last episode the player closes. *Up next* (the
  default) keeps the card from the start of the credits, *Off* shows it in the last 40 seconds.
  *Skip intros* now speaks for intros and recaps only. A settings file from before keeps its
  choice: *Off* turns both off. Thanks to SharkLicker (#3).
- Fixed: the picture stood still for a moment, up to three times, after every scan of a large library.
  The library is now made again only when the scan found something new.
- Fixed: the scanner timed out with "The scanner did not report back" when the app ran from USB
  or extended storage (for example through Kraken Mount). `mt-scan.elf` now sends the listing
  and copies of small pictures and subtitles back over `127.0.0.1:9791` instead of writing to
  `/data/homebrew/PPSA66120`, and the app keeps them in `/download0/hui`. The timeout message
  no longer blames the ELF loader once the scanner was sent.
- Fixed: on firmware 14.23 the two helpers crashed at once, and the app found nothing on local
  drives and no NTFS drives. Their startup code is now built from a newer commit of the PS5 Payload
  SDK, which knows 14.23, 14.40 and 14.42.

## 1.3.1 (01.000.131)

- The two helpers (`mt-scan.elf`, which lists the folders, and `mt-disk.elf`, which reads NTFS
  drives) are built with PS5 Payload SDK v0.50 instead of v0.42, so they can start on firmware
  14.00, 14.10, 14.20 and 14.22. With v0.42 they stopped before doing anything on 14.xx, and the
  app found no films. Firmware 14.23 is not in v0.50 yet. Checked on 12.70 only; reports from
  14.xx are welcome. Thanks to ZigZagBoi1 (#2).
- Building: the setup script replaces a cached SDK from an older pin. Delete
  `assets/helper/*.elf` once after such a change, as make does not rebuild them by itself.

## 1.3.0 (01.000.130)

- New: **NTFS drives.** A USB drive formatted as NTFS, which the PS5 does not mount, is read by
  the app itself: its `movies`, `TVShows` and other folders are found as on any drive, with
  their pictures and subtitles, and the films play and seek from it. Nothing is ever written to
  the drive. Files Windows compressed or encrypted are left out. A second small helper
  (`mt-disk.elf`) passes the drive's bytes to the app, read-only; the NTFS reader follows
  EVO Player's.
- Fixed: a film with **TrueHD** sound (5.1 or 7.1) stayed on the loading spinner.
  The sound's queue counted packets, and TrueHD's are so small that it was full after half a
  second, before the first picture.
- Fixed: a network share or extra folder holding a `Movies` folder (beside `TVShows`) showed
  every film in a collection named "Movies". Such a folder now works as on a drive: the folders
  inside it are the collections.
- Leaving the player with Circle makes the same soft, short click as the tabs, a little lower,
  instead of the second-long swell.

## 1.2.0 (01.000.120)

- New: **network shares.** Films and series on a NAS or a computer play straight from it over
  SMB. *Add network share* in Settings > Library asks for the server (its IP address), the share
  and folder, the user and the password, tries the share before adding it, and says why when it
  cannot (nothing answers, the password is refused, no such share or folder). Each share has the
  Automatic, Movies or Series choice of a folder; posters and `.srt` files beside the films are
  copied into the app's storage at each scan. A NAS that is off leaves its films out until it
  answers again. Up to four shares; built with libsmb2.
- New: **Skip intro** for series. While an episode's opening titles or its recap play, a
  *Skip intro* or *Skip recap* button shows at the bottom right, and Cross jumps past them;
  the *Up next* card appears when the end credits start, and Cross on it plays the next
  episode. The times come from [TheIntroDB](https://theintrodb.org) (no key; the series needs
  TMDB's number, so a TMDB key) when an episode starts, and are kept in
  `/download0/hui/skip`. *Skip intros* in Settings > Playback: Button, Automatically or Off.
  Settings > About names TheIntroDB.
- New: the app opens with a short intro. The *MEDIATHEK* wordmark assembles letter by letter in
  the middle of a dark screen, the welcome chime lands as it locks, and the word then flies up
  into its place in the top bar while Home comes in beneath it (about 2.7 s). Under the word
  stands one of five slogans, another at each start ("You’ll own everything and be happy.",
  "Nothing expires.", ...), and the version and author sit small at the foot. Any button skips to the end.
- Moving between the shelves on Home and switching tabs with L1 and R1 makes a soft, short
  click instead of the longer swelling sound.

## 1.1.0 (01.000.110)

- The details page uses more of the screen: a larger cover and a taller column of text, so a
  film's description has room for about nine lines instead of five. On a series' page the
  episode's description keeps the lines it needs (up to four) and the season's takes what is
  left, up to four lines, instead of one line and two.
- A series or film whose folder or file name gives no year takes TMDB's: the first air date of
  a series, the release of a film. Each season's heading on the details page shows the year it
  aired ("SEASON 2 · 2016"). A year in the name still wins. Films and series fetched before ask
  TMDB once more, for their year and each season's.
- New: AV1 films play, 1080p and 4K, HDR10 and HLG included. They are decoded on the CPU by
  dav1d, as VLC's PS5 port does it (the console's hardware decoder is not known to take AV1),
  and shown, tone-mapped or sent as HDR10, as the other films are. A 1080p HDR film plays and seeks
  smoothly on the console; whether 4K keeps up on its CPU is not known yet. Building from
  source now needs `nasm`.
- In the player, L1 starts the film or episode from the beginning (it jumped back a minute
  before; L2 still does). Pressed twice within a second in a series, it plays the episode before,
  from its beginning, back into the season before at the start of one.

## 1.0.0 (01.000.100)

- H.264 and HEVC films of every size now play on the console's hardware decoder, as in VLC's
  PS5 port, not only those beyond 1080p: it leaves the CPU and the app's memory free, and plays
  1080p 10-bit HEVC that is heavy for the CPU. FFmpeg still decodes every other codec, and takes
  over from where the film is when the hardware refuses one or gives up on it. `HW_DECODE=0`
  still keeps everything on FFmpeg.
- When the graphics chip cannot convert the hardware's pictures and the CPU does it instead, a
  film shown at its own size is no longer softened by half a pixel.
- New: subtitles inside the film. Text tracks (SubRip, ASS/SSA as plain text, mov_text, WebVTT)
  are drawn as `.srt` files are, picture tracks (PGS from Blu-rays, VobSub from DVDs, DVB) where
  the disc puts them, above the controls while those show. Triangle steps through the film's own
  tracks and the `.srt` files together, the preferred language first and in it the film's own
  before the files. *Force subtitles* starts with the first of them. The message says where each
  is from and what kind it is ("German · embedded", "German · SRT", "English · SDH · embedded").
  The details page lists the languages of both. The file information each film keeps is read
  once more, for its subtitle tracks.
- New: forced subtitles (only the lines in another language than the film's: a sign, a scene
  abroad) show by themselves while no full subtitles are on, in the *Subtitle language*, or with
  None in the language of the sound track playing. A forced track inside the film comes before a
  file named so (`Film.de.forced.srt`). Triangle no longer offers forced tracks, and the details
  page leaves a language with only a forced track out (the file information is read once more).
- New: *Subtitle source* under Settings > Playback: Automatic (both, the film's own first),
  Embedded only or SRT only. Triangle, *Force subtitles* and the details page follow it. The
  settings file gains one byte (format version 7); earlier files load as Automatic.
- New: HDR output. On a TV the console already sends HDR to, an HDR film (HDR10 or HLG) is
  sent as HDR10 while it plays, as VLC's PS5 port does it, instead of being tone-mapped to SDR;
  the controls, subtitles and messages are drawn over it at their usual brightness. The screen
  switches back to SDR when the film stops. *HDR output* under Settings > Playback (Automatic,
  Off) turns it off. The settings file gains one byte (format version 8); earlier files load as
  Automatic.
- New: 5.1 and 7.1 sound. A film's surround track now plays on the console's 8-channel output
  instead of being mixed down to stereo, as VLC's PS5 port does it; the console mixes it down
  itself for a TV or headset with two channels. Menu sounds play in front. *Audio output* under
  Settings > Playback (Automatic, Stereo) keeps the app's own stereo mix, from the next film. The
  settings file gains one byte (format version 9); earlier files load as Automatic.
- New: *Audio language* under Settings > Playback: Automatic, German or English. A film starts
  with the main track in that language (a commentary or audio description only when there is no
  other), else in English, else the one the file chooses. Automatic leaves the choice to the
  file, as before. From the next film. The settings file gains one byte (format version 10);
  earlier files load as Automatic.
- Settings > Playback is grouped under Subtitles, Audio and Video, as Library is.

## 0.9.0 (01.000.090)

- New: series. A *Series* tab between Movies and Settings lists them with search and sorting,
  and Home mixes them in with the films: *Continue Watching* (with the episode up next),
  *Recently Added*, the genre and decade shelves, and an *All Series* shelf below *All Movies*.
  Series go into a `tvshows` or `series` folder (`TV Shows`, `mediathek/tvshows` and `mediathek/series` too),
  one folder per series, with or without season folders (`Season 1`, `Season1`, `season 01`,
  `Staffel 1`, `S01`, `Specials`). The episode comes from the name (`S01E02`, `1x02`,
  `S01 E02`) or, in a season folder, from a number (`E05`, `Episode 5`, `05 - Title`). A file
  with such a mark is an episode in a movies folder too.
- The details page of a series has *Season* and *Episode* rows (left and right choose) and
  shows the season's description above the chosen episode's. Play starts or resumes the
  episode up next: the one under way, else the first not seen after the last one finished.
  *Mark as watched* marks the chosen episode; Triangle on Home marks the whole series.
- The player plays a series on: R1 starts the next episode (the next season's first at the end
  of one), a card counts down the last 40 seconds of an episode, and the next one starts when
  it ends.
- TMDB: a series is searched as one, and its seasons are asked for one request each, for their
  descriptions and the names and descriptions of their episodes (`<id>-s<N>.txt` for a season,
  `<id>.txt` and `<id>.title` for an episode, `<id>.tmdb` for TMDB's number, so a season added
  later is fetched without searching again). TV genres become the film genres they mean
  (*Action & Adventure* is both, *Sci-Fi & Fantasy* both), so series and films share shelves.
- Fixed: *Recently Added* (and the grid's date sort) followed the files' modification times,
  which a copy usually keeps, so a film copied today could sort among the oldest. The app now
  remembers when a scan first found each film and episode (`/download0/hui/added.txt`) and
  orders by that; a moved file keeps its date. At the first start with this version every file
  keeps its own time, as before; what arrives after that is new.
- Fixed: a long title on the Home billboard lost its end ("The Clockmaker's Gui...") although it
  had been shrunk to fit; captions turn umlauts and accents into capitals too ("KOMÖDIE",
  "ALS NÄCHSTES", which read "KOMöDIE"); the billboard's *Abspielen* button is wide enough
  for its word.
- New in Settings, under Library: *Media folders*. Add folders to search besides the default
  ones, either a path (`/mnt/usb0/Media`) or a name looked for on every drive (`Media`), up to
  eight; choose one to remove it. Left and right choose what each holds: *Automatic* (the
  default) finds series in a `series`, `Serien` or `tvshows` folder anywhere inside it and
  episodes by their mark, *Movies* makes every video a film, *Series* every video an episode
  with the first folder below as its series. Every change scans again. The list is kept in
  `/download0/hui/scan-folders.txt` (a chosen content after a tab), and the scan helper gets it
  written into its own bytes.
- The empty screen, now "No media found", points to Settings > Library, and Cross there opens *Add folder*.
  It says where both films (`movies`) and series (`tvshows`) go; on the Movies and Series tabs
  its title is "No movies found" and "No series found". It and the empty Series tab no longer
  explain how to name the files.
- Films are shown with their title from TMDB, colons, commas and dashes included, instead of
  the one read from the file name, which loses them. The file
  name's title is still what TMDB is asked for, what shows until TMDB has answered or when it
  does not know the film, and what search also finds. Films fetched before are asked once more,
  for their title only (`<id>.title` beside the covers). Cards without a poster wrap the
  title over three lines at most, so a long one no longer runs into the year.
- The controller's light bar is red. It took the screen's coral accent, which the LED showed
  as pink.

## 0.8.0 (01.000.080)

- HDR films up to 1080p (and any that FFmpeg decodes, such as VP9 or a film the hardware
  decoder will not take) are now tone-mapped like those on the hardware decoder, instead of
  looking grey and washed out. Their pictures go to the graphics chip as planes rather than
  through swscale, which cannot tone-map. Films in a layout other than 8- or 10-bit 4:2:0 are
  converted as before; the klog line `[HUI] hdr picture in ...` names them.
- New in Settings, under Playback: *Force subtitles* (off by default) starts a film that has
  subtitles with them on, and *Subtitle language* (None, German, English) picks which ones,
  forced or switched on with Triangle. The settings file gains two bytes (format version 6);
  earlier files load with both off.
- Changed: Settings has new categories. Appearance (Fixed billboard, Shelves on Home, Wallpaper on
  the details page), Playback (the subtitle settings), General (App language, UI sounds), Library
  and About (Version, Author, Debug info); Language, Sound and Developer are gone.
- The details page counts where it is, at the top right ("2 / 4"), like the shelves on Home:
  which film of the shelf or of the Movies grid it shows, the films L1 and R1 step through.
- Changed: Home shows one shelf at a time. The shelf below no longer peeks in, and the chosen
  shelf has no title of its own while *Fixed billboard* is on, as the billboard's red line names
  it; with the setting off the title stays. A d-pad hint, *Shelves*, leads the button
  row; its up or down arm is dimmed at the first or last shelf.
- Changed: the Home billboard gives only the film's year under its title; quality, size and drive
  are on the details page and in the player as before.
- Changed: the button hints at the bottom of every screen sit 12 px lower.
- Changed: the red line above a film's title on its details page shows only its genres. The
  drive the film is on has moved to the line under FILE: "FILE · USB 1 · 7.7 GB". The
  collection name is no longer shown there; its shelf on Home still has it.
- Changed: a film no longer starts with its first subtitle file showing. Subtitles are off
  until Triangle switches them on, unless *Force subtitles* is on.

## 0.7.0 (01.000.070)

- Films are also found below a `mediathek/movies` folder (or `mediathek/Movies`) on the
  internal drive, USB drives and extended storage, beside the `movies` folder as before. Its
  subfolders become collections in the same way.
- Films beyond 1080p (H.264 up to High, HEVC Main and Main10, up to 3840 x 2176) now decode on
  the console's hardware decoder, `libSceVideodec2`, instead of on the CPU, which cannot keep up
  with 4K: a 4K 59.94 fps 10-bit film got about 31 fps however it was tuned. FFmpeg still reads the
  file and decodes the sound, and it still plays everything up to 1080p. If the hardware will
  not take a film, or gives up on one mid-way, FFmpeg takes over. `HW_DECODE=0` in
  `mediathek.env` keeps every film on FFmpeg. The picture is still shown at 1080p, the app's output.
  On the owner's console two 4K HEVC HDR films play smoothly.
- HDR films (HDR10's PQ and HLG) on the hardware decoder are tone-mapped for an ordinary
  screen instead of looking grey and washed out. Their BT.2020 colours are mapped into
  BT.709. The CPU now only copies the decoder's picture, with 4K's brightness plane halved to
  1080p; a shader in the app's renderer does the colour conversion. The tone mapping follows
  VLC's PS5 port: BT.2390's curve, HDR's 203-nit reference white as the screen's white, and
  the film's peak from its content light level or mastering data (1000 nits when it has none).
  The klog line `[HUI] hdr ...` says what was read. If the graphics chip cannot convert, the CPU
  does it as before, without tone mapping. Films up to 1080p are not tone-mapped yet.
- The hardware decoder now works more like VLC's PS5 port does:
  - Its library and compute queue are made once, while the app starts, and its working memory
    is kept for the next film.
  - HEVC is opened at level 5.2 for 4K films at high bit rates, with 5.1 as the fallback, and
    with a pipeline of four pictures, falling back to one.
  - After a stream error it starts again from the next key frame (up to five times in a row)
    instead of giving the film to FFmpeg.
  - Dolby Vision's second layer is left out, so profile 7 films play their HDR10 base layer.
  - A picture buffer is not written again until the player has shown what was in it.
  - The klog times each step of opening the decoder.
- Fixed: the sound started alone when the first picture took over 2 s, so a 4K film's picture
  began seconds in and stood still. The sound now waits for it, up to 15 s.
- Fixed: leaving a film on the hardware decoder could be taken for the hardware failing, and
  started FFmpeg for a film that was closing.
- Fixed: after a seek or a resume the picture stood still until the next key frame while the sound
  played on. A seek lands on the key frame before its target, and the player took the decoder's
  way from there for lag and skipped it. The klog line `[HUI] picture ... jumping to a key frame`
  now names every real jump.
- The app asks the console for 1 GiB of flexible memory (`kernel.flexibleMemorySize` in
  `param.json`), and the heap leaves 64 MiB of it free rather than 24: the decoder's working
  memory comes from the same pool.
- Fixed: a 4K film (HEVC above all, and 10-bit most) crashed the app. The picture decoder
  runs on up to four threads and each holds frames of its own, which at 4K is more than
  the fixed heap has left. The player now works out what the heap has left when a film opens
  and uses as many threads as fit (a 4K 10-bit film gets fewer), keeps smaller queues for
  pictures above 1080p, and shows "This film is too big for the memory the app has" in place
  of running the heap out. The klog line `[HUI] decoder ...` says what was chosen. Fewer
  threads means slower decoding, so a big 4K film may still not play smoothly.
- A 4K film that fits only one frame thread now decodes on four slice threads instead.
  They need no frames of their own (same memory) and speed up streams coded for them, which
  is x265's default (3x on a test clip); a stream without them is no faster than before.
- A decoder that cannot keep up with the sound used to show a picture every few seconds: it
  decoded every frame and fell further behind, and when the picture ran dry the clock stood
  still while the sound played on, so the next pictures were always too late. The clock now
  follows the sound while the picture catches up. A decoder on one thread drops the frames
  nothing else is predicted from when it is 0.25 s behind; with several frame threads it keeps
  them (they are what runs in parallel: a 4K 59.94 fps sample decodes at 47 fps on one thread,
  75 on two and 121 on four, but at 32 on any number without them). A decoder 0.8 s behind
  jumps to the next key frame near the sound. The klog `stall` and `playing` lines now say when the
  file was opened, when the first picture was ready, and where the video thread spends its time.
- The memory estimate for the picture decoder was too cautious (it assumed 204 MB for one
  thread of a 4K 10-bit film, the console used under 150): such a film now gets two frame
  threads instead of one.
- The app asked the console for a 384 MiB heap, got nothing and fell back to 256. It now
  tries every size in between (8 MiB steps) and takes the largest the console grants, less
  a 24 MiB margin, which gives a 4K film the room it needs where the console allows it.
- Known gap: AV1 does not play, at 1080p or 4K. FFmpeg's own AV1 decoder needs hardware
  behind it, this FFmpeg build has no software one (dav1d or libaom), and no AV1 mode of the
  console's hardware decoder is known. Such films are listed but will not play.

## 0.6.4 (01.000.064)

- *Shelves on Home* gains a fourth option, *Decades only*, and *Genres* is now *Genres only*: it
  shows the genre shelves without the decades. Decades appear under *All* and *Decades only*.
- Continue Watching now stays on Home under every option; 0.6.3 hid it under *Genres*. If *Genres
  only* or *Decades only* has no shelf of its own (no film has a genre yet, or fewer than 12
  films), All Movies is added so the films are still there.
- *Reload all covers and infos* now shows its progress in a message at the bottom: "Fetching 3/26
  covers and infos...", then "Finished fetching covers and infos". The count comes from the
  download queue, so it includes covers still on their way from a scan. Other messages show first,
  and while a film plays the message waits until the player closes. A reload that TMDB stops shows
  the problem instead of "Finished".

## 0.6.3 (01.000.063)

- The Settings page is rebuilt in two panes. On the left is a list of categories (Sound,
  Appearance, Language, Library, Developer); on the right, the settings of the one you are on.
  Right or Cross moves into the settings; Left or Circle moves back to the list, and Circle
  there goes to Home. Both sides scroll when they are too long.
- Switches on the Settings page change with Cross only. Left and right no longer flip them,
  because Left is now the way back to the list. A row with several options, such as *App
  language*, still uses left and right, so Circle is the way back from there.
- A new setting, *Shelves on Home* (Settings, under Appearance; All by default). *Own collections
  only* shows Continue Watching, Recently Added, your folder collections and All Movies; *Genres*
  shows the genre and decade shelves. Home changes at once. If *Genres* would leave Home empty
  (no film has a genre yet and the library is small), it shows All Movies instead. The settings
  file gains one byte (format version 5); earlier files load as All.
- The version and build time moved from the bottom left of the Settings page to a read-only
  *Version* row under Developer.

## 0.6.2 (01.000.062)

- While the film is paused, the Cross hint in the player reads "Resume" ("Fortsetzen") instead of
  "Pause".
- A new setting, *Wallpaper on the details page* (Settings, under Appearance; on by default).
  Off, the details page shows only the film's colour with its glow and fades, as it does for a
  film without a wallpaper. The Home heading of the settings is now called Appearance, and *Reload all covers and infos*
  now sits above *Debug info*. The
  settings file gains one byte (format version 4); earlier files load with the wallpaper on.
- A new setting, *App language* (Settings, under Language): Automatic (the console's language,
  or UI_LANGUAGE in mediathek.env), English or Deutsch. It changes every text at once, shelves
  and Settings page included. A choice made there wins over UI_LANGUAGE. Descriptions fetched
  from TMDB follow the new language after the next start. The settings file gains one byte
  (format version 3); earlier files load as Automatic.

## 0.6.1 (01.000.061)

- *Fixed billboard* is on by default. A settings file saved by 0.6.0 keeps whatever it holds.
- The Home billboard has only the Play (or Resume) button: the Details button next to it is gone
  (Cross on a film still opens the details page, and the hint at the bottom says so).
- The Settings page shows the version and the date and time of the build at the bottom left, to
  tell which build the console runs.
- "Found N movies" after a scan is now the app's own small message at the bottom, after
  "Looking for movies...", instead of a console notification. The scan helper only posts a
  notification when the scan fails.

## 0.6.0 (01.000.060)

- Subtitle files get a language the same way films get their sound languages. A name that says
  it ("Film.de.srt", "2_English.srt") still wins, and now so does a short name that starts with
  the language ("English.srt", "Deutsch.forced.srt", "ger.srt") as found in "Subs" folders. A
  file whose name says nothing ("Film (2011).srt") was listed as "Unknown language"; its text is
  now read once, when the film's page opens or the film starts, and the language is guessed from
  its common words (English, German, French, Spanish, Italian, Portuguese, Dutch) when the
  result is clear. The details page and the Triangle toast use it.
- Holding left or right in the player now seeks faster the longer you hold: a tap is 10 s, a
  hold starts at 30 s and adds 30 s per second held, up to 5 minutes per step.
- A seek that takes long (over 0.3 s) or reads a lot of the file (over 16 MB) is now named in
  the klog with its container and how many seek points the file has. Films whose file has no
  index (an MKV without Cues, say) make FFmpeg read through the file up to the point you jump
  to, so the farther the jump the longer the wait; the line tells those from a slow drive.
- A film whose file does not say what language its sound is in (no tag, or "unknown"), or that
  could not be read, is now listed in the language its file name names: "Film (2011) German
  DL.mkv" shows German instead of "Unknown language" (or "Not available"). The file's own tags
  still win, only the words after the title count ("The English Patient" is not English), and a
  language named as subtitles ("Eng.Sub") is none. It applies to the details page at once,
  without a refresh. A rescan of the folders does not read the files again; "Refresh cover and
  info" and "Reload all covers and infos" do.
- A new setting, *Fixed billboard* (Settings, under Home; off by default): the Home billboard
  with the art, title, Play and Details stays in place while you scroll down through the
  shelves, and shows whichever film is focused. Off, it collapses once you leave the first
  shelf, as before. The settings file gains one byte (format version 2); a file from an
  earlier version still loads, with the setting off.
- The toolchain is LLVM 19 (Makefile, scripts, docs and the GitHub workflow). CI had used
  clang-format 18, which lays out a few constructs differently from 19, so the Build workflow
  failed at "Lint source and metadata" for every release since 0.3.0 while `make lint` passed
  on a machine with 19.

## 0.5.0 (01.000.050)

- A Settings page: the gear at the top right, a third tab after Home and Movies (L1/R1).
  *UI sounds* (on by default) switch the menu sounds off, *Debug info* (off by default)
  shows the frame rate and drawing statistics, and *Reload all covers and infos* asks,
  then fetches cover, wallpaper and description of every film again and re-reads every
  file; pictures beside a film are left alone. Changes apply at once and are saved by
  themselves. The saved choice now also applies at start-up.
- `tools/prepare-assets.sh` works on Debian: without PowerShell it converts the icon and
  backgrounds with Python (Pillow, NumPy), see `docs/platform/PRESENTATION_ASSETS.md`.
- New icon, and a new selection and launch background (`sce_sys/background-source.png`,
  which is also the README's header picture).

## 0.4.0 (01.000.040)

- On the details page L1/R1 and left/right step to the previous or next film of the
  shelf or grid the page was opened from; the page fades the new film in. At either
  end the pad refuses. Back returns to the film that was last shown.
- The red line naming the shelf is back above the billboard title for every shelf,
  also *Your Movies* and *All Movies*.
- Home gets a shelf per TMDB genre, between the collections and the decades (which stay).
  A film is on the shelves of the two genres its details page names, and only those, so
  every genre named there has a shelf, even with one film; the fullest shelves come
  first. Genres come with the TMDB answer, so a library without a key or without fetched
  info has none.
- The Movies page has a search: Triangle opens an on-screen keyboard (Triangle is a
  space, Square deletes, Options is Done). Every word must be in the title,
  ignoring case and accents; Done with an empty line clears it.
  Back clears an active search before it leaves the page. Sorting moved to R3.
- A film can have several subtitle files (up to eight; English first, then in the
  order found). In the player Triangle steps through them and then off, and says
  which one is on ("Subtitles: Deutsch (2/3)"); with one file it is the old on/off
  switch. The details page lists the languages of all of them. Square still steps
  through the audio tracks.
- The home screen gets a proper selection and launch background (`sce_sys/pic0.dds`,
  `pic1.dds`: the same picture, 3840x2160 BC7), made from `sce_sys/background-source.png`.
- Moving between shelves plays the same sound on every row; it used to drop in pitch
  the further down you went.

## 0.3.0 (01.000.030)

- The details page shows more: genres next to the collection above the title, chips
  for the year, TMDB's user score (out of 10), length, video format (codec,
  resolution, container) and sound format, and rows for the audio languages (the
  tracks the app can decode) and the subtitle language (the `.srt` beside the film). The
  length, formats and languages are read from the file with FFmpeg when the page
  opens and kept in `/download0/hui/info`; the score and genres come with the
  TMDB search answer. Films that already had a cover are asked once for their score
  and genres. The size moved to the file line.

- Covers, wallpapers and descriptions are fetched only for films that have no
  cover. A rescan or restart no longer asks TMDB about films that already have
  one (their own or a fetched one), so films TMDB has no wallpaper or description
  for are not searched for again. "Refresh cover and info" still fetches
  everything for one film.

## 0.2.0 (01.000.020)

- The details sheet is now a full-screen page: the film's wallpaper behind it,
  the cover on the left, title, year, quality and size in the middle with a
  description, and the actions on the right. The description is fetched from
  TMDB with the cover and kept with it (one request per film, also for films
  that already have their pictures). "Fetch cover again" became "Refresh cover
  and info".
- The app speaks English and German. It follows the console's language setting
  (German on a German console, English otherwise); `UI_LANGUAGE=en` or `de` in
  `mediathek.env` overrides that. Descriptions from TMDB come in the same
  language unless `TMDB_LANGUAGE` is set. The fonts now cover Latin-1 and
  Latin-Extended-A, Greek and Cyrillic, so umlauts and accented film titles
  draw.
- On the details page the file name and status sit lower, and a long
  description now ends with an ellipsis above them instead of running into them.
- The billboard no longer shows a red "Your Movies" / "All Movies" line above the title.
- Fixed: the console language was read from the wrong system parameter (the
  date format), so a German console showed English.
- Playback: a bigger memory budget (up to 384 MiB, scaled to what the console
  grants) and larger read buffers fix glitches in big 1080p files.

Release tags are the exact `contentVersion` of `sce_sys/param.json`; the version
shown in the app is the short form.

## 0.1.0 (01.000.010)

The first release.

- Home with a billboard (wallpaper or poster) and shelves: Continue Watching,
  Recently Added, collections, decades, All Movies. A Movies grid with sorting.
  A details sheet. A player with seeking, pause, audio tracks and `.srt`
  subtitles, resume points and a watched mark.
- Finds films below `movies` folders on the internal drive, USB drives and
  extended storage, up to six levels deep, with subtitles beside the film or in
  a `subs` folder. A helper payload sent to the ELF loader on `127.0.0.1:9021`
  does the listing the sandbox does not allow.
- Fetches posters and wallpapers from TMDB for films without pictures, with
  your own free key in `mediathek.env`, and a "Fetch cover again" action.
- Circle goes back; on the first film of Home, pressing it twice exits.
- Playback of large files: the film is read through a 4 MB buffer instead of
  FFmpeg's 32 KB, and the app takes the biggest heap the console grants (up to
  384 MiB, at least 128) with packet queues sized to it. The 128 MiB heap ran
  out during a busy 1080p H.264 film and caused blocks, smears and jumps.
  FFmpeg's "fast" decoding flag is off for the same kind of glitch.
- Pausing silences the sound; resuming starts again from the same spot.
- The log (klog) gets one `[HUI] playing …` line every ten seconds while a film
  plays, and a `[HUI] stall …` line when the picture runs dry.
