# Playback notes for agents

What is not obvious about memory, seeking, the decoders, HDR, sound, subtitles and skip intro.
[AGENTS.md](../../AGENTS.md) points here; read it first.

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
`StreamRing`, a 4 MB AVIO read buffer. Pausing and resuming re-seeks.
The demuxer stops when a queue is full: the picture's at `kMaxPackets` or its bytes, the sound's
by memory only (`media::audio_queue_full`: payload plus `kPacketOverhead` per packet against
`audio_limit_`). A packet count is a different length of time per codec: 600 were 19 s of AC-3 and
half a second of TrueHD (1200 packets a second in an MKV), and as the sound holds its packets
until the first picture (`wait_for_first_picture`), the picture's decoder ran dry before its first
picture and the film never started. That wait happens once per start or seek; a wait that runs
out (15 s) lets the sound start. 4K on this path is not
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
settings page in [ui.md](ui.md)), and the probe leaves it out of the details page's languages. The log says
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
the button still shows otherwise), 2 Off. *Skip credits* (`Settings::skip_credits`, format 12): 0
Up next (the card from `credits_start`), 1 Automatically, 2 Off (the card in the last 40 s, the
credits times unused). Automatically (`credits_reached`) follows the intro rule: playing, within
3 s of `credits_start`, once per playback; then `finish_episode()`, the same code as the `ended`
state (watched, then the next episode or the player closes). It opens the next episode with
`open_next()`, which does not save the position first: `ProgressStore::update` with a position
short of 92% would take the watched mark back. A file older than format 12 gets
`skip_credits = skip_segments == Off ? Off : Up next`. TheIntroDB is asked unless both are Off. The preview answers every sample episode
with a recap at 0-20 s, an intro to 1:15 and credits over the last 2 min (`host/snapshot_main.cpp`).
The log says `[HUI] skip: s1e2 intro 1 recap 0 credits 1`, `none (404)` or `none (<error>)`: the
evidence to ask for. Settings > About names TheIntroDB, as its terms ask.

