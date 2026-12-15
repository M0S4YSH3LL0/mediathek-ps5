# Instructions for AI agents

This file is for coding agents (and people in a hurry). It says what this
repository is, where to look, how to work in it, and what "done" means here.

## What this is

**Mediathek**: a Netflix-style library and player for movies and series on the PS5, a native
C++20 app drawn with OpenGL 4.6 (title id `PPSA66120`, version in
`sce_sys/param.json`). It finds films in `movies` and `mediathek/movies` folders, and series in
`tvshows` and `series` folders, on the internal drive,
USB and extended storage, shows a billboard, shelves and a grid, fetches covers,
wallpapers and descriptions from TMDB, plays files with FFmpeg and remembers
where you stopped. The UI is English or German.

It is built on the [ps5-homebrew-ui](https://github.com/blackbearreloaded/ps5-homebrew-ui)
kit: its component library, themes, mixer and PC preview are all still here, but
the gallery of demo designs was removed. `src/concepts/mediathek.cpp` is the one
design. Do not add another rendering path: everything on screen goes through the
kit's OpenGL renderer.

## Repository map

```
src/concepts/mediathek.cpp   the whole UI: home, grid, details page, player screen
src/main.cpp                 start-up: env file, language, library, services, cover jobs
src/media/                   the movie side, no platform code (mediainfo: languages,
                               runtime, the cache text of what a file contains, and the
                               audio language a film's name says when its file does not, and the
                               language of a subtitle file from its name or, failing that, its text;
                               info_service: reads files in the background):
                               library (scan index -> Movie list, a film's subtitle
                               files, series grouped into seasons, genre shelves, search
                               matching), title (file name -> title, year, quality; an
                               episode's SxxEyy mark; search_fold), progress (resume
                               points, watched), show_progress (a series' episode up next),
                               skip + skip_service (an episode's intro, recap and credits
                               times from TheIntroDB, kept per episode),
                               subtitles (.srt), embedded_subtitles (a film's own tracks: ASS
                               text, palette pictures, their timing), tmdb + cover_service
                               (poster, wallpaper, description), poster_cache,
                               hw_stream, yuv_picture (feeding the hardware decoder, its pictures to RGBA),
                               picture_pool (memory blocks for dav1d's pictures),
                               network_share + share_service (NAS shares: the saved list,
                               smb:// paths, the network index, the worker that lists them),
                               player.hpp (the interface), simulated_player (PC preview)
src/core/i18n*               texts: i18n_texts.inc is THE table (English, German)
src/platform/ps5/            ffmpeg_player, hw_decoder (the console's picture decoder), av1_decoder (dav1d, no
                             system calls: the tests run it), direct_memory, media_probe (stream list of a file, no
                             decoding), scanner (talks to the helper), display, video_out (HDR10 output),
                             pad, audio_out, http + dns (own TLS client), system, smb (libsmb2:
                             connect, list a share), media_file (a local or smb:// file for FFmpeg)
src/runtime/app_heap.c       the app's own heap (see "Memory" below)
helper/mt-scan.c             the scan helper payload, built into assets/helper/mt-scan.elf
src/ui/, src/gfx/, src/audio/  the kit: components, themes, renderer, mixer
host/                        the PC preview (Mesa, off-screen): snapshot_main.cpp
tests/unit/                  GoogleTest, no OpenGL; sources.txt lists what is compiled
tools/                       build.sh, host-snapshots.sh, make-sample-movies.py, build-dav1d.sh,
                             fetch-posters.py (PC poster tool), bake-fonts.sh
sce_sys/                     what the home screen shows (the owner's artwork)
docs/                        the user guides (LIBRARY, PLAYBACK, SETTINGS, FAQ, STATUS, BUILD),
                               the kit's guides; docs/screenshots are the README's pictures
```

The kit's guides still apply when you touch the UI: [docs/CRAFT.md](docs/CRAFT.md)
(quality bar, read it before any UI work), [docs/COMPONENT_INDEX.md](docs/COMPONENT_INDEX.md)
(find a component before hand-rolling one), [docs/KIT.md](docs/KIT.md),
[docs/THEMES.md](docs/THEMES.md), [docs/PERFORMANCE.md](docs/PERFORMANCE.md),
[docs/CONSOLE_VALIDATION.md](docs/CONSOLE_VALIDATION.md).

## The loop

Work on a PC first. A console is only for the final check.

```bash
export HOST_CXX=clang++-19 HOST_CC=clang-19 USE_CCACHE=0   # LLVM 19 is the default, in CI too
# nasm must be installed: the build makes dav1d from source (tools/build-dav1d.sh)

tools/host-snapshots.sh build/snapshots mediathek    # PC preview: PNG frames of every screen
HUI_LANG=de tools/host-snapshots.sh build/snapshots-de mediathek   # the same in German
make test-unit                                       # GoogleTest, sanitizers on
make format-check                                    # clang-format (make format fixes)
make                                                 # the PS5 app folder in dist/PPSA66120
make lint                                            # lists files with git, takes minutes
```

1. Change code.
2. Render the preview and **look at the pictures** in `build/snapshots/`. A build
   that compiles proves nothing about a UI. Look at German too when text changes:
   it is longer.
3. Run the tests, then build for the PS5 (no warnings).
4. Lint.

The preview takes the library from `build/sample-movies/movies` (made by
`python3 tools/make-sample-movies.py`; `HUI_MOVIES=<folder>` points it elsewhere)
and invents descriptions in `host/snapshot_main.cpp`. What a picture shows is
decided by the design's `tour()` (`kTour` in `mediathek.cpp`): a named picture
is taken *before* its own step's input acts. To photograph a state that has none,
change the tour temporarily and restore it. The preview has no sound, no video
(a simulated player draws a moving test picture) and no network.

`make lint` lists its files with `git ls-files` (tracked and new ones), so it needs this
folder's git repository and takes more than two minutes; use a long timeout.

## Rules

**Code**

- C++20. The PS5 build has no exceptions and no RTTI: no `try`, `throw`,
  `dynamic_cast` or `typeid`.
- No warnings. Tests build with `-Wall -Wextra -Wpedantic -Werror` under
  ASan/UBSan; lint runs clang-tidy with warnings as errors.
- Every source file starts with three header lines: name and purpose, copyright,
  SPDX identifier. Lint checks it.
- Comments explain *why* (the technique, the constraint, the trap), not what.
- `concept` is a C++20 keyword. Name variables `design`.
- `src/media/` stays free of platform and GL code so the tests can cover it.
  Platform behaviour goes behind an interface (`media::Player`, the scanner).

**Texts and languages**

- Every string the viewer can see goes through `src/core/i18n_texts.inc`:
  `HUI_TEXT(id, english, german)`. Then `tr(Text::id)`, or `i18n::format(...)`
  where a `{}` marks a time, name or number. There is no text without its German.
- UTF-8 in the table is written as hex escapes. A `\xBC` followed by a letter
  a-f swallows it as a hex digit, so split the literal: `"Zur\xC3\xBC" "ck"`.
- The language comes from the console (`sys::console_language()`: the system
  parameter `1`, German = value `4`), English otherwise; `UI_LANGUAGE=en|de` in
  `mediathek.env` overrides it ("Automatic"); *App language* on the Settings page
  (`Settings::ui_language`: 0 automatic, 1 English, 2 German) wins over both and switches
  at once (`change_language()` rebuilds the shelves, the search prompt and the form; TMDB
  descriptions follow the language at the next start). The log line
  `[HUI] language console=... env=... settings=... ui=...` says what happened. Parameter id `2` is the date format, not the language.
- The fonts are baked with a Latin / Greek / Cyrillic glyph set
  (`tools/bake-fonts.sh`, `make fonts`) so umlauts and accented film titles draw.
  Check a new text fits its button or column in German before calling it done.

**UI**

- 1920 x 1080 virtual canvas, inside the safe area (96 px at the sides). Text is
  positioned by its baseline.
- `update()` owns state and animation, driven by `dt`; `draw()` is `const` and
  pure. Springs need a `snap()` at start-up.
- Use `Action::confirm` and `Action::back`, never physical buttons. L1/R1 switch
  tabs here.
- Honour `settings.reduced_motion`; every action has a cue.
- Content is invented: no real product names, brands or artwork in code, tests,
  previews or screenshots. The sample films are made up.

**Secrets**

- The TMDB key belongs in the owner's `.env` (and from there in
  `dist/PPSA66120/mediathek.env`) or in `mediathek.env` on the console. The build
  copies only `TMDB_API_KEY`, `TMDB_LANGUAGE`, `DNS_SERVER`, `UI_LANGUAGE` and `HW_DECODE`, and
  never into the `.zip`. Never print, log or paste the key; `.env` and `dist/` are
  git-ignored.

**Assets**

- `sce_sys/` (icon, backgrounds, music) is the owner's artwork: do not replace it
  unasked. `docs/screenshots` come from the preview with invented films.
- Sound effects and music: reuse what is in `assets/audio`; do not generate new
  ones unless asked.
- Third-party code, fonts and data go into `THIRD_PARTY_NOTICES.md` with their
  licence. The project is GPL-3.0-or-later.

**Git**

- Do not commit, tag or push unless the owner asks. A release is the owner's call: the
  commit, the tag, the push and the GitHub release (zip and `.sha256` from `dist/release`).
  When asked: small commits, one-line imperative subject.
- A release tag must equal `sce_sys/param.json` `contentVersion` exactly
  (`01.000.100` is the app's 1.0.0); the app shows the short form (`kAppVersion` in
  `mediathek.cpp`). Change both, `README.md` (badge and Status), `docs/STATUS.md` and `CHANGELOG.md` together.
- Never commit build output, console evidence, addresses of machines, personal
  paths or credentials.

## Things that are not obvious

**A sandboxed title cannot list a folder.** The app sends `mt-scan.elf` to an ELF
loader on `127.0.0.1:9021`; it walks the `movies`, `tvshows`, `series` folders (and their
spellings, and those below `mediathek/`) of each drive (`MOVIE_FOLDERS` in `mt-scan.c`, the same
list as `default_roots()` in `library.cpp`; change both, and `MAX_ROOTS` with them), copies small pictures
and subtitles next to the app and writes `mediathek-index.txt`, which the app
reads as `/app0/mediathek-index.txt`. Without a loader the app starts and finds
nothing. The install folder `/data/homebrew/PPSA66120` is `/app0` inside the app.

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
`movies` folder.

**The scan helper is silent.** It posts a console notification only when it fails. The "Found N
movies" message after a scan is the app's own toast at the bottom (`Services::scan_found`).

**Where things are written.** App-writable storage is `/download0/hui`: covers,
wallpapers and descriptions in `covers/` (a description is `<id>.txt`; an empty
one is stored as `"\n"` so TMDB is not asked again, because `CoverStore::exists`
needs size > 0; likewise `<id>.rating` is `"0"` and `<id>.genres` is `"-"` when TMDB has
none, and `<id>.title` is `"\n"`, `<id>.year` `"0"`; a series adds `<id>.tmdb`, TMDB's number for it, and
`<id>-s<N>.txt` and `<id>-s<N>.year` per season, its episodes `<episode id>.txt` and `.title`), what a file contains in
`info/<id>.info` (an episode's under its own id), an episode's skip times in `skip/<id>.skip`, the extra scan folders in `scan-folders.txt`,
resume points beside them, and in `added.txt` when a scan first found each film and episode
(`media::AddedStore`, by id; `Movie::added` is that, not the file's time, which a copy keeps; the
first start with no file seeds it from the files' times, and entries are never dropped, so a
drive plugged in again is not "new"). Settings are read from
`/app0/mediathek.env`.

**The launch intro.** The app opens with the wordmark assembling in the middle of a dark screen
(`draw_intro`, `update_intro` in `mediathek.cpp`, timings `kIntro*`), and it flies into the top
bar's wordmark (`kWordmark*`; the bar's own one is drawn outside its fade, so the landing is
seamless) while Home's entrance (`age_`) runs beneath it. It takes every input; any button skips
to the hand-over, the d-pad does not. The shell's welcome chime is left to it
(`Concept::greets_itself`), so the chime lands as the word locks. Only the app and the preview
turn it on (`Services::launch_intro`); tests build the design without it. The band of light is
the word again inside clips of whole pixels (strips between pixels show as lines). Reduce motion
makes it a fade. The tour's first picture (`01-mediathek.png`, at 1.6 s) is the intro, and
`intro-hand-over` the word on its way up. Under the word stands a slogan (`kSlogans`, the
`slogan_*` texts, no quotation marks) picked by `Services::intro_seed`: the time at start on the
console, 0 in the preview; `HUI_INTRO_SLOGAN=<n>` photographs another. A test checks each fits in
both languages. The version and `kAuthor` stand small at the foot. Moving between Home's shelves and L1/R1 between tabs
play `tick`: the paper set's `tick_*.wav` copied into `assets/audio/sfx/glass` (the design plays
from one set), a short soft click in place of the swelling `tab`.

**The settings page.** The gear tab (`Tab::settings` in `mediathek.cpp`) is a `ui::ListView` of
categories on the left and a `ui::Form` with the chosen category's rows on the right, rebuilt
when the list's focus moves (`build_settings_form`). Right or Cross enters the form; Left or Back
returns, except that a choice row keeps left and right for itself. Switches change with Cross only.
It edits the kit's `Settings`: *UI sounds* is `ui_volume` (0 off, else the default), *Debug
info* is `show_fps` (the shell's overlay), *Fixed billboard* is `pin_billboard` (on by default; keeps
`hero_` open on every shelf, `animate()`; the settings file is format version 11, older ones still
load with the defaults; *App language* is `ui_language`, *Wallpaper on the details page* is
`details_wallpaper`, read by `draw_details_art`; *Shelves on Home* is `home_shelves`, read by
`rebuild`: Continue Watching always, then all, own (Recently Added, collections, All Movies, All Series), genres
or decades, with the All Movies and Series shelves as the fallback when the choice has no shelf of its own);
*Force subtitles* is `force_subtitles` and *Subtitle language* `subtitle_language` (0 none,
1 German, 2 English): a film starts with no subtitles unless forced, and Triangle steps through
`media::subtitle_order`, the preferred language first, in it the film's own tracks before the
`.srt` files, and never a forced one. While no full track is chosen (`subtitle_track_` -1),
`show_subtitles` shows the forced one `media::forced_subtitle` finds in `forced_language()`: the
Subtitle language, else the language of the sound track playing (`Track::language`), so Square
calls it too; `shown_subtitle_` keeps a track already showing from being chosen again, which would
drop what the player decoded. `subtitle_entries_` holds the files, then the
player's tracks (`Player::subtitle_tracks`, known only once the film is open), so the forced
choice is made in `add_embedded_subtitles` when the player leaves `opening`, unless Triangle was
pressed before. *Subtitle source* is `subtitle_source` (0 automatic, 1 embedded only, 2 `.srt`
only, `SubtitleSource`): `list_subtitles` leaves the other kind out, and the details page lists
only the languages the player will offer. *HDR output* is `hdr_output` (0 automatic, 1 off;
see "HDR output" below), *Audio output* `audio_output` (0 automatic, 1 stereo; "Surround sound"),
*Audio language* `audio_language` (0 automatic, 1 German, 2 English; `Settings::language_code` turns
it and `subtitle_language` into `ger`/`eng`): the player picks the track when it opens a film
(`media::preferred_audio_track`: the wanted language's main track before a commentary or audio
description, the default-flagged one first; else English; else, and for Automatic, FFmpeg's
`av_find_best_stream`, then the default flag, then the first track), from the
next film; `[HUI] audio: track N of M (lang), wanted ...` logs it. Playback's rows sit under the
headers Subtitles, Audio and Video (`Form::add_header`, never focused).
A value is added within format version 5: an older build reading 3 clamps it to genres. The categories are Appearance, Playback, General, Library and About (`SettingsCategory`). A read-only *Version* row under About shows
the version and `build_time()` (`core/build_info.cpp`, `__DATE__`/`__TIME__`; `tools/build.sh` touches the file so every build
stamps it). A change sets `context_.settings_changed`;
the shell saves `/download0/hui/settings.bin` 0.75 s after the last one, and `main.cpp`
(`apply_ui_sounds`, also at start-up) mutes the `ui` and `sfx` mixer buses. The music bus
is deliberately left at its tuned gain; do not route the kit's volume curve through it.
*Reload all* calls `refetch_cover` for every film, as the details page does for one; its toast counts
the jobs with `Services::cover_jobs` ("Fetching 3/26 ...", `update_reload_progress`) and waits while a film plays.

**Memory.** FFmpeg needs far more than the kit's original 128 MiB heap; a 1080p
H.264 MKV ran it out ("failures=260" in the log) and showed as blocks and frame
jumps. `src/runtime/app_heap.c` tries 384 MiB down to 128 in 8 MiB steps (the author's console grants
256: the 384 request fails), keeps a 24 MiB margin above 256, and
`hui_heap_capacity()` lets the player scale its queues to what it got. The log
lines `[HUI] heap ...` and `[HUI] playing/stall` are the evidence to ask for.

**Seeking.** The demux thread seeks with `av_seek_frame`. A file with no index (an MKV without
Cues; FFmpeg's matroska demuxer cannot seek by byte either, tested) is read from the last known
point up to the target, so the wait grows with the jump and with a slow drive. A seek that took
over 0.3 s or read over 16 MiB logs `[HUI] seek to ... took ... and read ... MB (container, N seek
points)`: few seek points and many MB mean such a file. Remuxing it (`ffmpeg -i in.mkv -c copy
out.mkv`) writes the index.

**The hardware decoder.** Every H.264 and HEVC film that `media::hw_mode` accepts, at any size, goes to
`libSceVideodec2` (`src/platform/ps5/hw_decoder.cpp`), as in VLC's PS5 port: the CPU tops out near 31 fps on
a 4K60 10-bit film, and the hardware leaves the CPU and the heap free at 1080p too. FFmpeg still demuxes,
decodes the sound and decodes the pictures of every other film, and of one the hardware refuses at
open or gives up on mid-way (`[HUI] hw decoder: FFmpeg takes over`, from where the film is). A codec
it has no mode for logs `[HUI] hw decoder: not for <codec>`. No public documentation exists: the structures and
the call order come from EVO Player and ps5-hardware-video-decoding-research. The SDK has no stub, so
`tools/build.sh` builds one from `tooling/native/stubs/videodec2_stub.c` and links it *before*
`--as-needed`. Every name in it must exist on the console, or the app does not start at all (no log,
CE-108255-1), so list only what is called. The decoder takes access units in start-code form
(`hevc_mp4toannexb`, rebuilt per seek, or the parameter sets are not repeated) and cleaned of what it
refuses (`media::clean_hevc_unit`); after a random access RASL pictures stay out (`media::HevcEntry`). A
seek makes a new decoder on the same memory, because `Reset` leaves some 4K streams unable to restart.
The pictures carry no time and come in display order, so each takes the earliest outstanding stamp
(`media::PendingStamps`). They are 4:2:0 in two planes in direct memory, 10-bit as low-aligned 16-bit words
(not P010). A converter thread copies them (`media::copy_planes`, 4K luma halved to 1080p, 10 bits moved to
the top of the word), and on the frame thread `gfx::VideoConverter` draws the planes into the player's
RGBA texture with a shader: matrix, range, and for HDR (PQ, HLG) VLC's BT.2390 tone mapping with 203 nits
as white, BT.2020 into BT.709. The kit's renderer then shows that texture as ever (no second rendering
path); the converter puts back the GL state it changes. The hook is `VideoSurface::update_yuv`; if it fails
once, the player goes back to `media::yuv_to_rgba` on the CPU (no tone mapping) for the app's life.
`HUI_SIM_HDR=1 tools/host-snapshots.sh ...` makes the preview's simulated player send a 10-bit PQ test
card through the same converter (add `HUI_HDR_OUT=1` for HDR output). The peak comes from the stream's content light level, else its mastering
display, else 1000 nits (`media::hdr_peak_nits`); `[HUI] hdr ...` logs it. Its working memory is
flexible memory (`kernel.flexibleMemorySize`, which is why the heap leaves room), its pictures direct
memory, so it does not touch the heap. The klog names each step *before* it enters the system's code
(`[HUI] hw decoder: ...`): a bad value there can kill the process without returning. `HW_DECODE=0` in
`mediathek.env` switches it off. Do not skip the 1 MiB stack on the video thread: the decoder overflows
the default one. Evidence to ask for: `[HUI] heap` (`of=` shows whether the bigger pool applied),
`[HUI] hw decoder`, and `(hardware)` with the times in `[HUI] playing/stall`.

**Playback.** The fallback, and every codec but H.264 and HEVC: software decode on up to 4 frame threads, an audio-clock-driven
`StreamRing`, a 4 MB AVIO read buffer. Pausing and resuming re-seeks. 4K on this path is not
expected to be smooth. HDR (PQ, HLG) leaves swscale out: `show_planes` copies FFmpeg's three planes
(`yuv420p`, `yuv420p10le`) into the hardware decoder's layout (`media::copy_planes` interleaves U and
V) and the same `gfx::VideoConverter` tone-maps it; SDR stays on swscale to RGBA, and so does HDR in
any other layout (logged once as `[HUI] hdr picture in ...`).

**HDR output.** On a TV the console already sends HDR to, an HDR film is shown as HDR10, as VLC's
PS5 port does it (`patches/mesa/0001-videoout-hdr10.patch` there). ps5-opengl owns the scan-out and
keeps its handle private, but it calls `sceVideoOutOpen` directly, so `tools/build.sh` links with
`--wrap=sceVideoOutOpen` and `src/platform/ps5/video_out.cpp` keeps the handle (`[HUI] video out
handle=N`). `video_out::set_hdr` changes the format of ps5-opengl's two buffers in place
(`sceVideoOutSetBufferAttribute2` with pixel format `0x8100070400000000`, A2R10G10B10 with blue in
the low bits, then `sceVideoOutSubmitChangeBufferAttribute2`; `0x8000000000000000` is the 8-bit
format back), after `glFinish` and the pending flip; it applies from the next flip. GL still draws
into an 8-bit BGRA surface, so while HDR is on, `gfx::HdrComposer` makes the frame: the kit's
renderer draws everything but the film into a layer of its own (no second rendering path), and one
pass puts the film under it in PQ and writes each pixel's 10-bit word into the 8-bit channels (GL
red = bits 16-23 of the word, `media::hdr10_word`). The interface's white is 203 nits, BT.709 into
BT.2020, and its coverage is corrected so a shade darkens the film as on an SDR screen (VLC's
`ui_pq.frag`). The design names the film's picture in `Frame::video` and leaves it, and the black
behind it, out of its draw list when `Services::hdr_output` says the frame is HDR. While HDR is on,
`gfx::VideoConverter` writes PQ (BT.2020) into an `RGB10_A2` texture instead of tone-mapping; PQ
passes through, HLG is turned into PQ. The output goes HDR only when the setting allows it, the
console reports HDR (`sceVideoOutGetOutputStatus`, its second word: 1 SDR, 2 HDR; logged as
`[HUI] video out range=N`), the player shows a picture and it is HDR; `media::HdrSwitch` waits for
the wish to hold 0.4 s (on) or 1 s (off), and does not ask again after a refusal until the wish
changes. The app switches back before it quits. `HUI_SIM_HDR=1 HUI_HDR_OUT=1 tools/host-snapshots.sh`
takes the preview through the composer and turns the words back into SDR for the PNG (highlights
above 203 nits clip there; on a TV they do not). Evidence to ask for: `[HUI] video out handle`,
`[HUI] video out range`, `[HUI] hdr output on|off: 0x... (waited N ms for a flip)`. The owner saw it
look right on an HDR TV after 0.9.0; a blue or red cast would mean the channel order is swapped.

**Surround sound.** A film's sound reaches the mixer through `movie_ring`, a `StreamRing` of 8
channels in the console's order (L R C LFE Ls Rs Lb Rb, `audio/surround.hpp`; sceAudioOut format 2,
as VLC's PS5 port found it). Unless *Audio output* is Stereo (`Player::set_surround`, from the next
film), the player converts a track of more than two channels to 5.1 (FFmpeg moves rear surrounds to
the sides) or 7.1, and `audio::place_channels` reorders it (FFmpeg's 7.1 has the backs before the
sides); stereo tracks fill the first two. The ring's `surround()` flag makes `Mixer::wants_surround`
true, and the audio thread (`AudioOut::run`) opens a second main port with format 2 (`[HUI] audio
surround port=...`). From then on every grain goes to both ports: `Mixer::render` puts a surround film
into the 8-channel grain and everything else (menu sounds, music, a stereo film) into the stereo one.
Do not move the sound from one port to the other at play and pause: the first build did, and the
owner heard a crackle at every play and resume (a port stopped in the middle of the confirm sound).
The system mixes the 8-channel port down for a TV or headset with two channels, as VLC's port relies
on. If the port cannot be opened, the mixer mixes the surround frames down itself (`downmix_frame`).
The ring is 4 MiB (2.7 s in 8 channels). Evidence to ask for: `[HUI] audio: N channels, playing M`
and the port line above.

**Embedded subtitles.** The demux thread keeps the packets of every subtitle track FFmpeg can
decode (`subtitle_queue_`, at most 6 MiB; the tracks not chosen lose their oldest first and
anything 10 s behind the film), so a track chosen mid-film shows at once. The frame thread
decodes only the chosen one, as its packets come due (`FfmpegPlayer::update_subtitles`), into a
`media::SubtitleTimeline`: text through `media::ass_text` (every FFmpeg text decoder gives ASS
events; styling is dropped, libass is not in PacBrew), pictures through `media::compose_subtitle`
into one RGBA texture. PGS gives no end time; the next display set ends a picture. A picture
is placed on the canvas it was made for (`SubtitlePicture::aspect`): the film's frame when the
canvas has the film's size (DVD), else a frame of the canvas's shape fitted to the screen, since a
Blu-ray's 1920 x 1080 subtitles belong where they are even when the film is cropped to 1920 x 800.
While the controls show, a picture moves up above them as text does. A seek, an audio change or a
new track clears what was decoded. A forced track (the flag, or "Forced" in its title,
`av::forced_subtitle`; a file's name, `media::forced_from_filename`) holds only signs and foreign
lines: the player marks it (`SubtitleTrack::forced`), the design shows it by itself (see the
settings page above), and the probe leaves it out of the details page's languages. The log says
`[HUI] subtitles: N tracks in the file, M of them forced` and `[HUI] subtitles: track N (forced),
<decoder>`. The info cache (`info/<id>.info`, header `mediainfo 4`) lists the tracks' languages for
the details page; older files are read again.

**AV1 goes to dav1d.** FFmpeg's `av1` decoder is only a front for hardware decoding, PacBrew's
FFmpeg has no `libdav1d` or `libaom`, and no AV1 codec of `libSceVideodec2` is known (VLC's PS5 port
sends H.264, HEVC and VP9 to it). So, as VLC's port does it, `tools/build-dav1d.sh` builds dav1d
1.5.4 from its pinned source release with Meson 1.6.1, which runs from its own source (nothing is
installed; nasm must be, for the x86 assembly), once with the SDK's `prospero-clang` for the console
and once with `HOST_CC` for the tests, into `.deps/dav1d/{ps5,host}`; `tools/build.sh` links the
first, `tools/build-tests.sh` the second. `open_input` sends an AV1 film to `open_dav1d`, never to
the hardware or FFmpeg; `av1_video` feeds dav1d the demuxed packets (`ps5::Av1Decoder`: one
`get_picture` per `send_data`, as a second one without new data drains, which waits for a frame in
flight; draining only at the end of the file) and `show_av1` copies each picture out:
4:2:0 up to 10 bits to the GPU converter as planes (`copy_planes` interleaves U and V), SDR too, as
the hardware decoder's pictures go; anything else through swscale. dav1d runs `kAv1Threads` (6)
threads of its own and picks its frames in flight; it cannot leave frames out, so a decoder 0.8 s
behind jumps to a key frame (`DecodePace`, flush, as the hardware path does). The colours come from
the stream's sequence header (`media::coded_colour`), the container's when the stream names none,
and the light levels from its metadata, else the container's. Its pictures are not in the heap:
the 8 references and the frames in flight of a 4K 10-bit film are some 25 MB each, so they live in
direct memory (`media::PicturePool` over `ps5::direct_picture_memory`, type 12 mapped as the hardware
decoder's frames are, which the CPU reads at 4K60), kept for the film and handed out again; when the
system has none left a block comes from the heap only while 96 MiB stay free. dav1d's tables stay
in the heap, and a film beyond 1080p gets the smaller queues. dav1d brings two system imports
FFmpeg did not: `pthread_getaffinity_np` (libkernel) and `vfprintf` (libSceLibcInternal). The log
says `[HUI] av1: dav1d 1.5.4 WxH threads=6 room=...`, `[HUI] av1: first picture ... pictures N MiB in
M blocks, heap N MiB` and `(dav1d)` in `[HUI] playing/stall`; dav1d's own messages are `[HUI]
dav1d: ...`. The app starts with it and a 1080p HDR film plays and seeks smoothly on the console;
whether 4K keeps up on the console's CPU is open. The tests decode two small clips in
`tests/fixtures/av1` (made with libaom-av1, see the test).

**Decoder memory.** Each frame thread holds frames of its own: 4K 10-bit HEVC needs about
175 MiB on one thread and 320 MiB on four (measured with FFmpeg on a PC), the 1080p
H.264 case a fraction of that. `media::decoder_threads` (`src/media/decode_budget.cpp`)
picks the threads that fit into what `hui_heap_stats` says is left, and the player
refuses a film that fits on none (`err_too_big`) rather than run the fixed heap out,
which aborts the app (no exceptions: a failed allocation is a crash). With one
frame thread left the decoder uses 4 slice threads (no extra frames; helps only WPP streams,
x265's default). The author's console grants a 336 MiB heap; one frame thread decodes their 4K
10-bit HEVC sample at ~30 ms/frame, which is why it now gets two where they fit. A decoder
slower than the film (the author's console decodes a 4K 59.94 fps 10-bit HEVC file at ~31 fps)
is held in step with the sound by `media::DecodePace` (`src/media/decode_pace.cpp`; it does nothing
until the first picture after a start or seek is out, because the way from the key frame to the target only looks like lag): on one
frame thread it leaves out non-reference frames when 0.25 s behind, and on any number it jumps
to a key frame near the sound when 0.8 s behind (`Session::keep_pace`). Several frame threads
keep the non-reference frames on purpose: they are the work that runs in parallel (measured on
a 4K 59.94 fps sample: 47 / 75 / 93 / 121 fps on 1 / 2 / 3 / 4 threads with everything, 32 fps
on any number without the B-frames). It works only because the
clock follows the sound in the `buffering` state too: a frozen clock sent the decoder after a
time the sound had left. Do not switch the loop filter off to save time: it smears into every
frame predicted from it. The estimate in `decode_budget.cpp` is fitted to the console's heap
peak (238 MB, 35 MB of it the app, for one 10-bit 4K thread), not to a PC. The log
line `[HUI] decoder WxH N-bit threads=... need=... room=...` is the evidence to ask for.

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

**Skip intro.** `media::SkipService` (`src/media/skip_service.cpp`, a worker like `InfoService`)
asks TheIntroDB (`GET https://api.theintrodb.org/v4/media?tmdb_id=<series>&season=<n>&episode=<n>`,
no key; anonymous limits 30 per 10 s, 5000 a day) when an episode starts, for it and the episode
after it (`start_playback`, `request_skip_times`). It needs the series' TMDB number
(`Services::show_tmdb_id`, `<id>.tmdb`), so no TMDB key means no times; specials (season 0) and
episodes without a number are not asked. Answers are kept as `/download0/hui/skip/<episode id>.skip`
(`skip 1 <fetched>`, then `intro|recap|credits <start s> <end s or ->`, `media::encode_skip`); a 404
("no submissions") is kept empty and asked again after 7 days, found times after 60 (`skip_stale`).
FFmpeg's error for a 429 ("4XX") gives no body, so the worker pauses 10 s instead of reading
`retry_after`. `media::skip_at` offers a recap or intro of at least 5 s that ends before the file
does, until 2 s before its end; `media::credits_start` is the last credits segment running to the end
(or within 10 s of it), and the Up next card starts there when that is before the last 40 s
(`card_start`). In the player Cross skips while the button shows and plays the next episode while
the card shows; paused, it resumes. *Skip intros* (`Settings::skip_segments`, settings format 11): 0
Button, 1 Automatically (only a segment entered within its first 3 s, once per segment per playback;
the button still shows otherwise), 2 Off (nothing asked). The preview answers every sample episode
with a recap at 0-20 s, an intro to 1:15 and credits over the last 2 min (`host/snapshot_main.cpp`).
The log says `[HUI] skip: s1e2 intro 1 recap 0 credits 1`, `none (404)` or `none (<error>)`: the
evidence to ask for. Settings > About names TheIntroDB, as its terms ask.

**Network shares.** A NAS is read over SMB 2/3 with libsmb2 (PacBrew, `PACBREW_PACKAGES` in the
`Makefile`, linked statically, LGPL), its sync API only. The helper never sees a share: the app
lists it itself on `media::ShareService`'s worker (`ps5::list_share`, 20 s timeout, 5 levels
deep), after the helper's own scan or alone. A file on a share is the path
`smb://server/share/folder/file.mkv` everywhere (library, ids, resume points), so a film's id does
not change with the drive; `ps5::MediaFile` opens it (its own connection per open, `smb2_pread`
at most the server's max read size) for the player and the probe, both through FFmpeg's custom
AVIO. Pictures and subtitles beside the films are copied into `/download0/hui/net/<crc>.<ext>`
(only when the size changed) and are their entries' `readable` path. The shares are kept in
`/download0/hui/network-shares.txt` (`mediathek-shares 1`, a tab between fields, the password in
hex: that hides it from a glance, it is not encryption; never log it), at most
`kMaxNetworkShares` (4), and their last listing in `/download0/hui/network-index.txt` (the
helper's index format), loaded at start so the films are there while the NAS wakes. A share that
does not answer keeps nothing of the old listing: its films go until the next scan, its row
says why (`Services::share_problems`). *Add network share* (Settings > Library) is four
`ui::InputPrompt` steps, then `Services::check_share` lists the share once (`take_check`) before
it is saved. A user left empty connects as `guest`; `DOMAIN\user` sets the domain. The server must
be an IP or a name the DNS server knows: `mt_getaddrinfo` has no mDNS or NetBIOS. libsmb2 brings
the imports `readv`, `writev`, `select`, `random`, `srandom` and `asprintf`; `getprotobyname` and
`getlogin_r` are answered in `libc_gaps.c` so no new module is needed. The preview fakes the check
(`192.168.1.99` fails, anything else finds 14 videos). The log: `[HUI] network shares=N`,
`[HUI] share <server>: N videos, M pictures and subtitles in T ms`, `connect failed (code) ...`,
`opened, N MB, reads of K KB`. Checked on the console: the app starts with libsmb2, adds a real
NAS and plays from it. Still open: whether a 4K remux reads fast enough (one request at a time, no
read-ahead).

**Pitfalls that have already cost time**

- Shell heredocs mangle backslashes. Write source files with an editor tool.
- A local function named `tr` clashes with `hui::i18n::tr` through ADL; use
  `using i18n::tr;`.
- `Text` given a top coordinate instead of a baseline lands about one text
  height too high.
- A `static` local inside `draw()` is shared by both passes of a transition.
- A long string literal split across two lines inside an array looks like a
  missing comma to the compiler; keep each entry on one line.
- Item structs with `std::string` members cannot be brace-initialised partially
  under `-Wextra -Werror`; fill them field by field.
- Float loop counters fail static analysis; count with an `int`.
- `std::memcpy` with a null pointer is undefined even for zero bytes.
- A title uploaded for the first time is launchable only after the console has
  registered it (about ten seconds after its folder stops changing); the home
  screen assets are copied once at that moment.
- `make` output can be condensed by the shell wrapper on this machine. Re-run a
  command as `rtk proxy <cmd>` only if its result is empty or contradicts its exit
  code.

## Console work

Read [docs/CONSOLE_VALIDATION.md](docs/CONSOLE_VALIDATION.md) first. In short:

- A request to build or change something is **not** permission to launch on a
  console. **Ask the owner before each run**, say what it does and how long it
  takes. Uploading (FTP, `make deploy`) is a console action too.
- One run at a time. Never chain unattended runs. Never kill a title that is
  rendering; the app ends itself through the system.
- If the console stops answering, stop and report what you saw. Do not retry.
- Never touch console settings.
- The owner reads the klog (`nc <console> 3232`); ask for specific `[HUI]` lines
  rather than guessing.

## What "done" means

- The pictures look right, in English and in German where text changed, and you
  have looked at each one.
- `make test-unit` passes; `make` builds without warnings from your files;
  `make format-check` and `make lint` pass.
- Docs that mention what you changed are updated (`README.md`, the user guides in `docs/`, `CHANGELOG.md`,
  `.env.example`, this file).
- You say plainly what you did not verify. Frame rate, sound, controller feel,
  FFmpeg playback speed and the network are *not verified* until someone has
  checked them on hardware; a PC picture never counts as a console result. The
  owner has checked language detection, subtitle and audio switching, Back/exit,
  menu sounds, controller feedback, stepping between films, genre shelves, search,
  the settings page (categories and settings panes, UI sounds, debug info, reload all with its progress message, shelves on Home) and internal and external drives on firmware 12.70. 4K HEVC films, HDR
  included, play smoothly on the hardware decoder with tone mapping (two checked, 0.7.0). HDR up to
  1080p with tone mapping, Force subtitles and Subtitle language, the regrouped Settings and the
  one-shelf Home and details page were checked in 0.8.0. Checked in 0.9.0: series (scan,
  TMDB seasons and episodes, season and episode choice, next episode in the player, the up-next
  card), Recently Added by first-seen date (`added.txt`) and the wider *Abspielen* button; the media
  folders' content choice (Automatic, Movies, Series) with series folders inside an extra folder,
  the empty pages ("No media found", per tab), TMDB's titles (`<id>.title`), the three-line titles
  on cards without a poster, the billboard's long titles, capital umlauts in captions, and the red
  light bar. Checked in 1.0.0: H.264 and HEVC of every size on the hardware decoder (1080p H.264
  and 10-bit HEVC, smaller films, interlaced recordings, seeking), embedded subtitles (switching tracks mid-film and after a
  seek), the subtitle source setting, and HDR output on an HDR TV. A 5.1 film plays on the 8-channel port without a crackle at play and resume.
  The *Audio language* track choice and *Audio output*
  Stereo. A film's own forced track shown by itself with subtitles off, and following the sound
  switched with Square. Checked in 1.1.0: TMDB's year for a film or series (and its seasons)
  named without one, the details page's larger cover and longer descriptions, and L1 in the
  player (start again; twice, the episode before). AV1 through dav1d: the app starts
  with it, and a 1080p HDR MKV plays and seeks smoothly. Checked in 1.2.0: network shares (adding
  a NAS share and playing from it), Skip intro and recap with the Up next card at the credits,
  the launch intro, and the soft click between shelves and tabs. A forced `.srt` file, 7.1 and 4K AV1 are
  *not verified* yet.
