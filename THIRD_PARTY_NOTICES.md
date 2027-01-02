# Third-party notices

## Credits and acknowledgements

Mediathek is built on [ps5-homebrew-ui](https://github.com/blackbearreloaded/ps5-homebrew-ui)
(its rendering, motion and sound kit and its build) and exists thanks to the
maintainers and contributors of:

- [FFmpeg](https://ffmpeg.org/), which decodes the movies, and the libraries
  PacBrew's build of it links (see *Movie decoding* below);

- [ps5-opengl](https://github.com/blackbearreloaded/ps5-opengl), with
  [Mesa](https://mesa3d.org/) and OpenGNM PSBC, for OpenGL 4.6 on PS5;
- [PS5 Native App Boilerplate](https://github.com/blackbearreloaded/ps5-native-app-boilerplate)
  and the [PS5 Payload SDK](https://github.com/ps5-payload-dev/sdk) for the
  reproducible native foundation;
- [Inter](https://github.com/rsms/inter),
  [Montserrat](https://github.com/JulietaUla/Montserrat),
  [DejaVu](https://dejavu-fonts.github.io/),
  [Press Start 2P](https://fonts.google.com/specimen/Press+Start+2P) and
  [Patrick Hand](https://fonts.google.com/specimen/Patrick+Hand) for the
  interface typefaces, and
  [stb](https://github.com/nothings/stb) for music decoding, font baking and
  PNG writing;
- LLVM/Clang, Python, zlib and GoogleTest for build, packaging and validation
  tooling;
- Inigo Quilez, whose published signed-distance functions the shape shader
  follows (rounded box, triangle, star and arc).

The rendering kit, the sound mixer and the sound effects come from
[ProsperoPuzzles](https://github.com/blackbearreloaded/ProsperoPuzzles) and
ProsperoEden, both by BlackBearReloaded.

Mediathek is licensed under GPL-3.0-or-later, as the kit it derives from is
(ps5-homebrew-ui, Copyright (C) 2026 BlackBearReloaded). It is built on `ps5-native-app-boilerplate`; the notices
below cover the boilerplate's dependencies and every third-party component the
project adds.

## Fonts and font baking

| Typeface | Files | Copyright | Licence |
| --- | --- | --- | --- |
| Inter Regular, SemiBold | `third_party/fonts/Inter-*.ttf` | (c) 2016 The Inter Project Authors | SIL Open Font License 1.1 (`Inter-LICENSE.txt`) |
| Montserrat Medium | `third_party/fonts/Montserrat-Medium.ttf` | (c) 2011 The Montserrat Project Authors | SIL Open Font License 1.1 (`Montserrat-LICENSE.txt`) |
| DejaVu Sans Mono | `third_party/fonts/DejaVuSansMono.ttf` | (c) 2003 Bitstream, Inc.; DejaVu changes are public domain | Bitstream Vera licence (`DejaVu-LICENSE.txt`) |
| Press Start 2P | `third_party/fonts/PressStart2P-Regular.ttf` | (c) 2012 The Press Start 2P Project Authors | SIL Open Font License 1.1 (`PressStart2P-LICENSE.txt`) |
| Patrick Hand | `third_party/fonts/PatrickHand-Regular.ttf` | (c) 2010-2012 Patrick Wagesreiter | SIL Open Font License 1.1 (`PatrickHand-LICENSE.txt`) |

`assets/fonts/*.huifont` are distance-field renderings of these typefaces
produced by `tools/bake-fonts.sh`; the licence texts ship beside them.

The baker uses [stb_truetype](https://github.com/nothings/stb)
(`third_party/stb/stb_truetype.h`, public domain or MIT) and the host snapshot
tool uses stb_image_write (`third_party/stb/stb_image_write.h`, same terms).
Both are host-only and are not linked into the PS5 application.

## Sound effects and music

`assets/audio/sfx/paper/*.wav` are the sound effects of ProsperoPuzzles and
`assets/audio/sfx/glass/*.wav` those of ProsperoEden, except `glass/tick_*.wav`, which are
copies of the paper set's `tick_*.wav` (the soft click of moving between rows and tabs). They were generated for
those projects with ElevenLabs Sound Effects v2 and prepared with
`tools/process-sfx.py` (trimmed, faded and levelled). No sound effect was
generated for this repository. `assets/audio/music/*.ogg` ("First Light",
"Open Strings" and "Quiet Hours") are the project's own background music,
supplied by its owner and encoded to 48 kHz OGG Vorbis at -18 LUFS. All are
Copyright (C) 2026 BlackBearReloaded and distributed under the project licence.

## Music decoding

Music is decoded by [stb_vorbis](https://github.com/nothings/stb) (public
domain or MIT; see `src/third_party/stb/LICENSE`), vendored at the commit in
`src/third_party/stb/UPSTREAM` by `tools/update-stb.sh`. It is linked into the
PS5 application.

## Shader distance functions

The fragment shader in `src/gfx/gl_batch.cpp` adapts the two-dimensional
signed-distance functions published by Inigo Quilez
(https://iquilezles.org/articles/distfunctions2d/), which he releases under
the MIT licence.

## OpenGL runtime

The PS5 build statically links the
[ps5-opengl](https://github.com/blackbearreloaded/ps5-opengl) SDK
(GPL-3.0-or-later), which contains Mesa (MIT) and OpenGNM PSBC components under
their own licenses. The SDK is fetched or selected at build time and is not
stored in this repository; its license texts ship inside the SDK archive.

## Native build dependencies

The application build uses LLVM/Clang/lld, zlib 1.3.2, and the public
[PS5 payload SDK](https://github.com/ps5-payload-dev/sdk). The bootstrapper
downloads SDK v0.50 after verifying SHA-256
`2993a69e52fea04a32bf1753318fc60b3f918ab635bdf946870e7d1849557bb2`, and builds its
startup code (`crt1.o`) from SDK commit `dfcd88c` after verifying SHA-256
`f7c0c8f221c4634355576b4e12d83bda072df0f0614e77147828bc43c6cb1955`.
It downloads zlib 1.3.2 from the upstream source archive after verifying
SHA-256 `bb329a0a2cd0274d05519d61c667c062e06990d72e125ee2dfa8de64f0119d16`
and compiles its static archive locally. Both dependencies remain under ignored
`.deps/native/`, retain their upstream licenses, and are not distributed by
this repository. No Sony SDK file is included.

Target C++ compilation uses the LLVM libc++ headers distributed by the public
SDK. Those headers retain the Apache-2.0 WITH LLVM-exception license recorded
upstream. The application does not redistribute or dynamically load the
complete libc++ or libc++abi archives.

The PS5 ELF converter and FSELF writer in `tooling/native/` are derived from
[SharpProspero](https://github.com/SvenGDK/SharpProspero), Copyright (C) 2026
SvenGDK, GPL-3.0, and were translated to C++ and modified by BlackBearReloaded.

## Host test dependency

The host unit-test target downloads
[GoogleTest](https://github.com/google/googletest) 1.17.0 after verifying
SHA-256 `65fab701d9829d38cb77c14acdc431d2108bfdbf8979e40eb8ae567edf10b27c`.
It remains under ignored `.deps/test/`, retains its BSD-3-Clause license, and
is not linked into any PS5 application, runtime, or package artifact.

## Movie decoding

The hardware decoder's structures, call order and rules for its input
(`src/platform/ps5/hw_decoder.cpp`, `src/media/hw_stream.cpp`,
`tooling/native/stubs/videodec2_stub.c`) are transcribed from or modelled on these projects, which found them out on the
console, both GPL-3.0-or-later:
[EVO Player](https://github.com/sainsaji/EVO-PLAYER-PS5) and
[ps5-hardware-video-decoding-research](https://github.com/JMUtechnologies/ps5-hardware-video-decoding-research).
How the decoder is set up and kept (the compute queue made once, the reused memory, the
levels and pipeline depths tried, the restart after a stream error) and the HDR tone
mapping in `src/gfx/video_converter.cpp` follow the PS5 port of
[VLC](https://github.com/ZiZc3/VLC) (GPL-2.0-or-later). So does HDR output: the scan-out format
and how it is changed in place (`src/platform/ps5/video_out.cpp`), and how the interface is
blended over a PQ picture (`src/gfx/hdr_composer.cpp`), and the console's 8-channel sound port
and its channel order (`src/platform/ps5/audio_out.cpp`, `src/audio/surround.cpp`).

The app links PacBrew's static FFmpeg (`libavformat`, `libavcodec`,
`libavutil`, `libswscale`, `libswresample`). That build was configured with
`--enable-gpl --enable-version3 --enable-libx264 --enable-openssl`, so the
linked result is covered by the GNU GPL version 3, which is also this project's
licence. Linked with it, from the same PacBrew release: x264 (GPL-2.0-or-later),
OpenSSL (Apache-2.0), libiconv (LGPL-2.1-or-later), liblzma/xz (public domain),
bzip2 (BSD-style) and zlib (zlib licence). Their sources are available from the
upstream projects and from the PacBrew recipes in
[ps5-payload-dev/pacbrew-repo](https://github.com/ps5-payload-dev/pacbrew-repo).
Network shares are reached with [libsmb2](https://github.com/sahlberg/libsmb2) 6.1.0,
Copyright (C) 2016 by Ronnie Sahlberg, LGPL-2.1-or-later, linked statically from the same
PacBrew release; its source is available from the upstream project and the PacBrew recipe.
AV1 films are decoded by [dav1d](https://code.videolan.org/videolan/dav1d) 1.5.4,
Copyright (C) 2018-2025 VideoLAN and dav1d authors, BSD-2-Clause (below); its static library
is linked into the app, and the build puts its licence into the app folder as
`licenses/dav1d.txt`. `tools/build-dav1d.sh`
downloads its source release after verifying SHA-256
`686616b7c69eb88d44459391ab25cac13b6647a3b288835c5784e71c1514a5c5` and builds it under ignored
`.deps/dav1d/` with [Meson](https://mesonbuild.com/) 1.6.1 (Apache-2.0, a build tool only,
SHA-256 `1eca49eb6c26d58bbee67fd3337d8ef557c0804e30a6d16bfdf269db997464de`); neither is
included in this repository. Its picture allocator in `src/platform/ps5/av1_decoder.cpp`
follows dav1d's own. The way it is used follows the PS5 port of VLC.

```text
Copyright (C) 2018-2025, VideoLAN and dav1d authors
All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:

1. Redistributions of source code must retain the above copyright notice, this
   list of conditions and the following disclaimer.

2. Redistributions in binary form must reproduce the above copyright notice,
   this list of conditions and the following disclaimer in the documentation
   and/or other materials provided with the distribution.

THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR
ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
(INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
```

The app never opens a network stream; the https and iconv code is linked
because FFmpeg's libraries reference it, and the symbols the app's runtime
lacks for it are stubbed in `src/platform/ps5/libc_gaps.c`.

## NTFS drives

The NTFS reader (`src/media/ntfs_volume.cpp`) is ported from `evo_ntfs.c` of
[EVO Player](https://github.com/sainsaji/EVO-PLAYER-PS5) (GPL-3.0-or-later), and the disk helper
(`helper/mt-disk.c`) follows its block-reader protocol: a payload that reads the raw disk and
answers offset and length requests over a loopback socket.

## Movie posters and wallpapers (TMDB)

The app and `tools/fetch-posters.py` download posters and backdrops through
the TMDB API, with the API key of the owner of the library (`.env`). No TMDB
data is shipped in the app or the repository. This product uses the TMDB API
but is not endorsed or certified by TMDB.

`assets/certs/cacert.pem` is the Mozilla CA certificate bundle (MPL-2.0, as
packaged by Debian `ca-certificates` 20250419), used to check the server's
certificate. Its source is <https://curl.se/docs/caextract.html>; replace the
file with a newer copy from there to refresh it.

## Skip times (TheIntroDB)

The app asks [TheIntroDB](https://theintrodb.org) for the intro, recap and credits times of
the episode that starts, from the console, without a key, and keeps the answers on the
console for the viewer's own library, as its terms of service allow
(<https://theintrodb.org/docs/terms>, sections 4.1 to 4.3). The times are contributed by its
community. No TheIntroDB data is shipped in the app or the repository; Settings > About names
it, as its terms ask.

## Cover art decoding

Posters and fanart are decoded by `stb_image` and scaled by `stb_image_resize2`
([stb](https://github.com/nothings/stb), public domain or MIT; see
`src/third_party/stb/LICENSE`), vendored at the commit in
`src/third_party/stb/UPSTREAM`. The decoder runs on a worker thread
(`src/media/poster_cache.cpp`) and is wrapped by `src/third_party/stb/image.c`.

## Optional PacBrew dependencies

When selected through `PACBREW_*` build variables, the build downloads the prebuilt ports image
from [ps5-payload-dev/pacbrew-repo](https://github.com/ps5-payload-dev/pacbrew-repo)
release `v0.40.2`, verifies its published SHA-256, and extracts only the
`target/user/homebrew` prefix under ignored `.deps/pacbrew/`. It does not
replace the pinned SDK or install files globally. PacBrew recipes and every
linked third-party library retain their upstream licenses; applications must
review those terms before redistribution.

## Independently authored runtime shim

`tooling/native/libc_builder.cpp` and the manifests under
`tooling/native/runtime/` are independently authored for this project and
licensed under GPL-3.0-or-later. The generated `runtime/libc.prx` contains
project-authored compatibility stubs, startup code, and semantic loader
metadata. It contains no Sony runtime implementation.

Original ps5-native-app-boilerplate code is Copyright (C) 2026
BlackBearReloaded and licensed under GPL-3.0-or-later. Source and script files
carry matching SPDX identifiers.

## Presentation assets

`sce_sys/icon0.png`, `sce_sys/pic0.dds` (shown while the title is selected) and
`sce_sys/pic1.dds` (shown while it starts) are the project's own artwork,
supplied by its owner; both backgrounds are the same picture, and
`background-source.png` is the file they were made from. `sce_sys/snd0.at9`, the music the console plays while the title is
selected, is the owner's own track, encoded with
[ps5-at9-converter](https://github.com/blackbearreloaded/ps5-at9-converter)
(57.6 s, 192 kb/s, -28 LUFS, whole-track loop).
`HUI_ICON=<file> tools/host-snapshots.sh` still renders a plain icon
with the project's own renderer, for forks that want one of their own. The
cover art inside the app is rendered at start-up from invented titles; no real
product's name, artwork or trademark is used.

No proprietary runtime module, encryption key, or game file is included.
