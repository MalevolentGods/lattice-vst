# macOS validation

2026-12-19 · macOS 27.2 (26B118) · Apple M5 Ultra arm64 · Apple Clang 21.0.0 (2100.5.3.3) · CMake 3.27.6 · installed OpenStudio 0.1.09

The build input identifier from `python3 tools/package.py --revision` was
`36ecb7cfba1bb8cdae7ae0031441bd9ec0113082e0f182dd19654c98a3c02b88`.
It hashes the relative paths and contents of CMakeLists.txt, cmake, src, resources, tests, tools/host and tools/reference. It identifies an uncommitted tree. The paired archive additionally checksums the complete source and rebuild materials.

## Clean build and inspection

Ran [quickstart §§1–3](../quickstart.md) with `build/clean-core` for OFF and `build/pair` for ON, Unix Makefiles, Release, `-j10`. Locked preparation, input and oracle tests, reference regeneration and the bank check succeeded. Standalone core passed 13/13. Full CTest passed 30/30 including 13 core and 17 integration. Native guard and replay passed again with the view enabled. See [timing](callback.md).

The first bundle inspection exposed blank default plist values and failed strict signature verification. The Makefiles build now supplies an explicit BNDL plist for audio.lattice.instrument version 0.1.0 and ad hoc signs the complete staged bundle. The clean rebuild passed `codesign --verify --strict`. The only staged files are Info.plist, MacOS/Lattice and _CodeSignature/CodeResources under Contents. `otool -L` listed only Apple frameworks and system libraries. This is a local arm64 build with a 27.2 deployment target. No notarization or Intel test.

## Host checks

The fresh isolated probe used `build/pair/scan/Lattice.vst3` and wrote `build/probe/final.xml`. Exit 2. OpenStudio found one Instrument|Drum with stereo output, instantiated all six combinations of 44.1/48/96 kHz and 128/512 frames, saved 2,717 bytes, passed five recalls and opened the native view twice. All six process probes reported finite output at zero peak. The empty rack ignores the probe's note 60. This remains a failed generic qualification. See [probe details](foundation.md).

The interactive checks used the local full build, an isolated HOME and CFFIXED_USER_HOME, a note-free timeline clip and external files. See [rack and replacement](rack.md), [sends](routing.md), [presets](presets.md) and [file recovery](recall.md). Those journeys span development builds. The final signed build reopened the saved recovery project with the editor closed. With loop enabled the Lattice track meter reached 0.2721346. It returned to zero on stop and playback resumed on restart. All six files showed Ready. The map started at 75% on both axes with 50% kick density. After editing to 38% / 44% and 26% kick, selecting the saved Seed 42 variation restored 75% / 75% and 50% while retaining Both and the six files. Quit the private instance.

Native in-editor file dragging was verified. Finder dragging, system chooser selection, downstream MIDI monitoring in OpenStudio and physical CC input remain unverified. The SDK harness supplied explicit loop bounds and MIDI reception.

## Local package

Ran the [package commands](../quickstart.md#local-mac-archive-check) against the original codec log in a dedicated build. The tool verified the lock, SDK trees, notices, static libraries, generated tables, bank, bundle contents and system dependencies. Both archives in `dist/36ecb7cfba1bb8cd` passed SHA256SUMS. All 10,445 entries in the extracted source manifest verified. Following [REBUILD](../../../tools/REBUILD.md) from the extracted source rebuilt FFmpeg and Lattice offline, regenerated the same input ID and passed all 30 tests.

Relinking from the supplied objects and archives produced a second signed bundle. Targeted the SDK host separately at the extracted binary and the relinked copy. Both passed media_replay, state_roundtrip and module_replay with 444 matching events. An initial direct run from the repository root missed the relative state fixture. Running from the tests directory as configured by CTest resolved it. No distribution occurred.
