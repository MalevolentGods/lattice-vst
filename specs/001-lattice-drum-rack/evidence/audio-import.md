# Audio library migration

Development build, 2026-12-20. The local package fingerprint was
`6e9f3c296c724bfafae6db91f5b45040944cb0851e41a10b12f0470df8ac06a8`.
Packaging used the existing 0.1.4 version for rehearsal only. Published
archives and tags were unchanged.

| Release configuration | macOS 27.2 arm64 | Windows 11 x64 on Zeus |
|---|---|---|
| Locked dependencies | Passed | Passed |
| Core and integration tests | 30/30 | 30/30 |
| Offline rebuild from packaged source | 30/30 | 30/30 |
| Python dependency and release tests | 11/11 | 11/11 |
| Six-slot project from the other platform | Passed | Passed |

Run the [full build](../quickstart.md#2-full-build-and-targeted-boundaries)
and `python -m unittest discover -s tools -p 'test_*.py'` after preparation.
The tests cover integer and float WAV, native FLAC, gapless VBR MP3,
mono and stereo, non-finite samples, damaged streams, AAC and M4A rejection,
the 30-second boundary and conversion from 176.4 and 192 kHz to 96 kHz.
The VST3 harness checks audition and transport playback after state restore.

The six-slot exchange used `LATTICE_EXCHANGE_OUT` on each machine and
`LATTICE_EXCHANGE_IN` pointing to the other machine's files. Both matched
the [prior event trace](recall.md) after locating the original samples.
The trace checks timing and MIDI events. No listening comparison or
commercial DAW session was performed for this change.

The [input lock](../../../cmake/inputs.json) pins the dr_libs development
snapshot at `dfbebc36` and miniaudio 0.11.26. The earlier FFmpeg reviews
describe historical releases only. The Mac bundle passed strict signature
and system dependency checks. Windows DLL inspection found only system
and runtime dependencies.

## Release rehearsal

The workflow passed actionlint. Local runs of `tools/release.py --archive`
and `--stage` verified the two platform pairs and combined SHA256SUMS.
Each binary archive contained all four audio notices and each source
archive contained the locked headers. Neither pair contained FFmpeg,
the former relink helper, compiled objects or static archives. The local
Mac preview also passed `tools/package.py --build` and both checksums.

All 10,404 files outside `records/` matched by relative name and SHA-256
across the source archives. The existing fingerprint function uses native
path separators and sort order. Recomputing with Windows path rules
reproduced the Windows REVISION
`b43b0a3240036414e1167950381b60979bfcf460824bf0adfbe760bdaa7c575a`.
