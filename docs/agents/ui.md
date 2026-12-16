# UI notes for agents

What is not obvious about the launch intro and the settings page.
[AGENTS.md](../../AGENTS.md) points here; read it first.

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
both languages. The version and `kAuthor` stand small at the foot. Moving between Home's shelves, L1/R1 between tabs and Back out of the player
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
see "HDR output" in [playback.md](playback.md)), *Audio output* `audio_output` (0 automatic, 1 stereo; "Surround sound" in [playback.md](playback.md)),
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
