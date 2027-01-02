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

## Where to look

- `src/concepts/mediathek.cpp`: the whole UI (home, grid, details page, player screen).
- `src/main.cpp`: start-up (env file, language, library, services, cover jobs).
- `src/media/`: the movie side, free of platform and GL code so the tests cover it.
- `src/platform/ps5/`: everything that talks to the console (player, decoders, scanner, audio,
  video out, HTTP and DNS, SMB).
- `src/core/i18n_texts.inc`: THE text table (English, German).
- `src/ui/`, `src/gfx/`, `src/audio/`: the kit (components, themes, renderer, mixer).
- `helper/mt-scan.c`: the scan helper payload, built into `assets/helper/mt-scan.elf`.
- `helper/mt-disk.c`: the disk reader payload for NTFS drives, `assets/helper/mt-disk.elf`.
- `host/snapshot_main.cpp`: the PC preview. `tests/unit/`: GoogleTest, no OpenGL
  (`sources.txt` lists what is compiled).
- `sce_sys/`: what the home screen shows (the owner's artwork). `docs/`: the user guides, the
  kit's guides, and the agents' notes on each subsystem (`docs/agents/`).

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
loader on `127.0.0.1:9021`; it listens on `127.0.0.1:9791`, walks the `movies`, `tvshows`, `series` folders (and their
spellings, and those below `mediathek/`) of each drive (`MOVIE_FOLDERS` in `mt-scan.c`, the same
list as `default_folder_names()` in `library.cpp`; change both, and `MAX_ROOTS` with them), and
streams the index and small picture/subtitle copies back to the app, which saves them under
`/download0/hui` (`mediathek-index.txt` and `art/`). Without a loader the app starts and finds
nothing. Because `mt-scan.elf` writes nothing to disk, it works wherever the title is installed
or mounted (internal SSD, USB, extended storage, Kraken Mount).

**NTFS drives are read by the app itself.** The console does not mount them; the app sends a
second payload, `mt-disk.elf`, which serves the raw disk on `127.0.0.1:9790`, and reads NTFS with
`media::NtfsVolume`. The helper opens disks read-only and must never write; files on them are
`ntfs://daNpM/...` paths. Details in [docs/agents/library.md](docs/agents/library.md).

**The scan helper is silent.** It posts no console notifications. The "Found N
movies" message after a scan is the app's own toast at the bottom (`Services::scan_found`),
and failures appear in `Services::scan_note` and the klog.

**The notes on each subsystem are in `docs/agents/`.** Read the file before you change that
part, and update it with your change:

| Before you touch | Read |
|---|---|
| the extra scan folders, what is written where in `/download0/hui`, TMDB, series, network shares, NTFS drives | [docs/agents/library.md](docs/agents/library.md) |
| the heap, seeking, the hardware decoder, the software fallback, HDR output, surround sound, embedded subtitles, AV1, decoder memory, skip intro | [docs/agents/playback.md](docs/agents/playback.md) |
| the launch intro, the settings page | [docs/agents/ui.md](docs/agents/ui.md) |
| what the owner has already checked on the console | [docs/agents/verified.md](docs/agents/verified.md) |

**Hard rules from those notes**, which hold even when you have not read them:

- The video thread keeps its 1 MiB stack: the hardware decoder overflows the default one.
- `tooling/native/stubs/videodec2_stub.c` lists only names that are called. A name the console
  lacks and the app does not start at all (no log, CE-108255-1).
- Do not move a film's sound between the stereo and the 8-channel port at play and pause: the
  owner heard a crackle at every play and resume.
- Do not switch the decoder's loop filter off to save time: it smears into every frame
  predicted from it.
- The music bus keeps its tuned gain; do not route the kit's volume curve through it.
- A failed allocation is a crash (no exceptions): refuse a film (`err_too_big`) rather than run
  the fixed heap out.
- Never log a network share's password (`network-shares.txt` only hides it in hex).
- The extra-roots mark and block size are written in both `mt-scan.c` and the app; change both.
- `mt-scan.c` never writes to disk and listens on loopback only. Its port (`9791`) is written in
  both the helper and `scanner.cpp`; change both.
- `mt-disk.c` never writes to a disk and listens on loopback only. Its port and read limits are
  written in both the helper and the app (`disk_helper.cpp`, `block_device.hpp`); change both.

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
- The helpers use the payload SDK's startup code, which knows each firmware's kernel offsets: an
  SDK too old for the firmware stops them before `main()` (v0.50 covers up to 14.22; the
  setup script replaces its `crt1.o` with one from a newer commit, up to 14.42). make does
  not rebuild `assets/helper/*.elf` when the SDK pin changes; delete them once.
- A title uploaded for the first time is launchable only after the console has
  registered it (about ten seconds after its folder stops changing); the home
  screen assets are copied once at that moment.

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
- Docs that mention what you changed are updated (`README.md`, the user guides in `docs/`,
  the notes in `docs/agents/`, `CHANGELOG.md`, `.env.example`, this file).
- You say plainly what you did not verify. Frame rate, sound, controller feel,
  FFmpeg playback speed and the network are *not verified* until someone has
  checked them on hardware; a PC picture never counts as a console result. What the owner has
  already checked, release by release, is in [docs/agents/verified.md](docs/agents/verified.md);
  a forced `.srt` file, 7.1 and 4K AV1 are *not verified* yet.
