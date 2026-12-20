# FFmpeg distribution review for Lattice v0.1.3

**Technical result on 2026-12-20 — passed on both platforms.** The
[release](https://github.com/MalevolentGods/lattice-vst/releases/tag/v0.1.3)
at `890ee104b2afec7200a128daacaf534a7272217b` supplied enough material to
build Lattice and to link its packaged C++ objects with a modified FFmpeg.
The Windows object set needs one generated version resource. Its template
and build rule are present. The original release assets remain unchanged.

| Native host | Published plugin | Clean rebuild | Modified FFmpeg relink |
| --- | --- | --- | --- |
| macOS 27.2 arm64, Xcode 27.3, CMake 3.27.6, Python 3.15.2 | 30/30 | 30/30 | 30/30 |
| Windows 11 Pro x64, VS 2022 17.14.47, CMake 3.31.6, Ninja 1.12.1, Python 3.13.13 | 30/30 | 30/30 | 30/30 |

Each run used the source build's 13 core and 17 integration tests. The
module tests load the plugin from the scan folder. Other tests exercise
the harness or libraries directly. The media replay test checked preview,
playback and project recall, including mono and stereo FLAC. This verifies
functional rebuilds, not identical compiler output or a DAW listening test.

## Distribution checks

- **Source access.** Each platform's binary and complete source archive
  appeared together with `SHA256SUMS` under the same repository access
  rules. Use the platform source assets. GitHub's generated source snapshots
  lack the locked dependencies and build records. Preserve equivalent
  access if mirroring binaries. See [GPL v3 §6](https://spdx.org/licenses/GPL-3.0-only.html).
- **Source identity.** All 10,400 files outside `records/` matched between
  platforms. The 10,228 SDK files matched the verified local SDK checkout.
  Both application fingerprints matched their binary's `REVISION`. They
  differ across operating systems because the fingerprint uses native path
  spelling and sort order. The included FFmpeg source matched the
  [upstream 8.1.4 tarball](https://ffmpeg.org/releases/ffmpeg-8.1.4.tar.xz)
  byte for byte. Its SHA-256 is
  `8155bdaf6640bfcec206d543a152832d1737a225eb64edf7d9e4f912f0f04bac`.
- **Configuration.** Verified both `records/codecs/verified.json` inventories
  and configuration headers. Static LGPL v3 or later, with GPL, nonfree,
  external codecs and networking disabled. Decoder set was PCM, FLAC and
  MP3. No AAC decoder, parser, AAC demuxer or MOV demuxer. The upstream
  source includes disabled code. Dependency inspection with `otool -L` and
  `dumpbin /dependents` found no external FFmpeg runtime requirement.
- **Notices.** The release page names FFmpeg and the LGPL. Both binary
  packages include `THIRD_PARTY_NOTICES.md`, `LICENSE`, rebuild instructions
  and upstream `LICENSE.md`, `COPYING.GPLv3` and `COPYING.LGPLv3` in
  `licenses/ffmpeg`. Those three files matched the upstream tarball.
  No separate EULA restricting modification or reverse engineering was
  found in the release materials. Lattice's editor has no copyright display
  or About box. Include the FFmpeg copyright and license locations if adding
  such a display. The [FFmpeg checklist](https://ffmpeg.org/legal.html)
  recommends dynamic linking and About credit. This review tested the
  static relink option in [LGPL v3 §4(d)(0)](https://spdx.org/licenses/LGPL-3.0-only.html).
- **Scope.** No technical FFmpeg packaging blocker remains for these paired
  downloads. This is not a legal opinion, patent clearance, signing approval
  or review of other distribution channels. Keep the notices and full source
  available with the binaries. Recheck any new installer, access terms,
  device restrictions or codec configuration. Earlier AAC builds are outside
  this finding.

## Repeat the verification

1. Compare the four downloaded archives against the release manifest. Extract
   the binary and matching source into separate empty directories on each
   system. Preserve hidden directories. Verify all locked files against
   `cmake/inputs.json` before running preparation. Use a short Windows path.
2. Follow [the tagged build instructions](../../../tools/CI-BUILD.md) in the
   source directory. Use Unix Makefiles on Mac and Ninja in an x64 VS
   developer prompt on Windows. For MSYS2 set `MSYS_ROOT` to its installation
   directory, add its `usr/bin` to PATH and keep MSVC first. The test used
   independent extractions and the supplied inputs. Network isolation was
   not enforced.
3. Extract the supplied FFmpeg tarball separately. In
   `libavcodec/flacdec.c` change the FLAC decoder's
   `CODEC_LONG_NAME("FLAC (Free Lossless Audio Codec)")` to
   `CODEC_LONG_NAME("FLAC (Free Lossless Audio Codec) LATTICE-RELINK-013")`.
   Use the recorded platform flags with a fresh prefix, build and install.
   Run `prepare.check_config` on this FFmpeg tree and `prepare.link_probe`
   on the tree and prefix. Check that the marker is present in the new
   avcodec archive.
4. Run `python /path/to/relink_release.py /path/to/install/lib` from the
   extracted source root. The [helper](../../../tools/relink_release.py)
   was added after v0.1.3. It uses all 16 Lattice module objects and the
   application and SDK libraries from `records/build`, and the four
   replacement codec libraries. The clean build supplies bundle metadata.
   Windows also needs `build/full/CMakeFiles/Lattice.dir/Lattice.rc.res`,
   generated by CMake from `cmake/Lattice.rc.in`. The original archive's
   Ninja link rule names this file but omits the compiled resource.
   The packaging fix was separately tested with an actual Windows resource
   and the relinked DLL reported Malevolent Gods, version 0.1.3.
5. Check that the marker occurs only in the relinked executable. Verify
   the Mac signature with `codesign --verify --strict`. Test each bundle
   separately at `build/full/scan/Lattice.vst3` using
   `ctest --test-dir build/full -C Release --no-tests=error --output-on-failure`.
   Do not rebuild between swaps. Restore the clean bundle when done.

## SHA-256 evidence

| File | macOS arm64 | Windows x64 |
| --- | --- | --- |
| Binary download | `1b2870baefdc7acdcca340ec2084fca410d18dcc83e6f7d90aa18ea0a54eac09` | `7b86f0999fd873406dcb6d2b91c0642146431bc1054c8d6b63fe77031f450ab7` |
| Source download | `58d76c32a44b7a92f6b138d943d7255fb5101c1bb4dbd1e393c29f1316ce931e` | `c949f53c55ce9b37c259987af5c76ff44002d5bde0ec559ae24857d9284ae4f8` |
| Published executable | `10ea424ede42b1165e77535e7f4f6417551d6f9b801062e01c76e3ae751cc68f` | `418eabb0634018cee508230b6f0f8d2dabace671cbacc951e865a7e1e76aef01` |
| Rebuilt executable | `f0c4122ca68c5d9187289a431f404abcb071b634f43521f520d4dd719e5e7b3b` | `f8493d37385113c36fa87e783dda395472ff8a31daf71c469bf077dfdf1afd68` |
| Modified avcodec | `c6597d60e74a3cab93f31d4572751adfe2fb359967edf728cfb056a34a79a805` | `88abe903b24987554680379300da4ba7facb13fc3093497e3dd85a6d52580b67` |
| Relinked executable | `727b4f8583080d3da941705dd7d9c9a18474d3c2f1ae25c9af67aaf47ad37f3b` | `4a7da3d742b810e87c1b534119d469489060f3ddc3a45d96a7ef7091d8344af6` |
