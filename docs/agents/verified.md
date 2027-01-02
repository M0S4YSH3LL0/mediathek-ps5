# Checked on the console

What the owner has checked on hardware (firmware 12.70), release by release. Anything not
named here is *not verified* until someone checks it on a console.

The owner has checked language detection, subtitle and audio switching, Back/exit,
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
the launch intro, and the soft click between shelves and tabs. Checked in 1.3.0: the lower
click when leaving the player with Back, a TrueHD film starting (it stayed on the spinner), and
a share holding `Movies` and `TVShows` giving collections, not one named "Movies". An NTFS
USB drive: its films found (through `mt-disk.elf`) and played. Checked in 1.3.1: the app and
both helpers built with payload SDK v0.50 work as before on 12.70 (scan, NTFS, playback); the
helpers on 14.xx, the reason for the change, are *not verified*. Checked for the next release (unreleased): the
*Skip credits* setting of its own beside *Skip intros*; the scan over loopback (`mt-scan.elf`
serving `127.0.0.1:9791`, the app saving to `/download0/hui`, #5): local drives found, a NAS
switched on and found, switched off again and only the local films left. A forced `.srt` file, 7.1 and 4K AV1 are
*not verified* yet.
