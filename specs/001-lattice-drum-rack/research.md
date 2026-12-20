# Lattice Drum Rack research

Phase 0 · 2026-12-19 · [Specification](spec.md)

The repository contains a specification and Spec Kit scaffolding. The choices below resolve the build, reference, timing, media, storage and editor questions for a new instrument. Only the source inspections and reference calculations described here have run.

## 1. What can ship with the instrument?

**Decision** — Use GPL-3.0-or-later for Lattice as agreed. Implement a portable adaptation of the [Grids generator](https://github.com/pichenettes/eurorack/blob/f4cfa7697095a28d292bff758beb51deb49b5a86/grids/pattern_generator.cc#L69-L172) and extract just the 25 nodes, map order and Euclidean masks from the matching [resources](https://github.com/pichenettes/eurorack/blob/f4cfa7697095a28d292bff758beb51deb49b5a86/grids/resources.cc). Preserve Emilie Gillet's copyright, license and modification notices. Pin the [AVR arithmetic reference](https://github.com/pichenettes/avril/blob/276b2887e4110ca913294fcbb313163dfb28a448/op.h#L155-L172) through the upstream avrlib gitlink. Keep hardware drivers out of the build.

**Rationale** — Exact map parity depends on both the tables and their arithmetic. Before import, record the file list, revisions, hashes and license audit. Include GPL text, change dates, upstream notices and matching preferred source with every distributed build, including extraction inputs, generation scripts, build flags, dependencies and rebuild instructions. Check the actual linked libraries, bundled assets and notices against the manifest. Review AAC distribution rights for intended markets before distribution. This plan grants no patent clearance. See [GPL sections 4–6](https://choosealicense.com/licenses/gpl-3.0/) and [FFmpeg distribution guidance](https://ffmpeg.org/legal.html).

**Alternatives considered** — Original patterns would invalidate SC-002. Running the firmware directly would bring in clock hardware, global state and AVR assumptions. A proprietary distribution would need a different licensing decision.

## 2. Which build and host boundaries keep contributions practical?

**Decision** — C++20, CMake 3.25+, CTest. Check in attributed portable tables and independent expected traces so that a compiler and CMake suffice for offline core tests. For the full build lock recursive [VST3 SDK](https://github.com/steinbergmedia/vst3sdk/blob/3cdf9ca5d1f5b1b21e0a86832aa4abe55607bd96/LICENSE.txt) revision `3cdf9ca5d1f5b1b21e0a86832aa4abe55607bd96` (MIT) with its [VSTGUI](https://github.com/steinbergmedia/vstgui/blob/5db272256172557818b6158cf0bb2c4410bddb25/LICENSE) submodule (BSD three-clause). Use separate processor and controller, a single stereo instrument bus, one controller input and one note output. Use Python 3.11+ only for preparation, fixture generation and validation helpers.

**Rationale** — Local inspection found Apple silicon, Apple Clang 21, CMake 3.27.6 and OpenStudio 0.1.09. The SDK revision and probe flags can be checked against `../cumulus/cmake/inputs.json` and `../cumulus/tools/host/openstudio.py`. Each full build must work independently of both sibling repositories. Keep the core free of SDK, editor, codecs, DAW and network dependencies.

**Alternatives considered** — A general plug-in wrapper would need verification of sample offsets, output rejection and CC provenance. The SDK exposes these directly. Requiring a DAW or the original hardware for core tests conflicts with principle V.

## 3. How closely must rhythm match the hardware?

**Decision** — Use the exact byte operations and masks in the [rhythm contract](contracts/rhythm.md). Derive phase from the song. Generate random bytes by indexing the published [SplitMix64 transformation](https://prng.di.unimi.it/splitmix.c) by seed, cycle and part. Swing uses the agreed midpoint rule.

**Rationale** — Read-only calculations against the specified checkout found 25 nodes of 96 bytes and 1,024 masks. Center coordinates with all three densities at half produce 4, 5, 6 mains and 2, 3, 3 accents per cycle. Half density with lengths 3, 5, 7 gives 70, 63, 60 mains and 35, 21, 15 starts over 105 steps. Init has no odd-index mains. The swing showcase has 13, making it a better timing probe. A separate planning calculation found seven distinct eight-bar traces with 184, 152, 376, 312, 272, 276 and 323 starts respectively in bank order, including companion events. All seven Map test positions were silent at zero density and retained their half-density hits at full density. These are cross-checks for fixture generation. Compare offsets and event identities as well as counts.

**Alternatives considered** — Floating-point interpolation changes threshold decisions, especially at the map edges. A generic Euclidean algorithm can rotate a mask. Sequential random draws depend on playback history after a seek. Hardware clock modulation would leave the agreed thirty-second timing unspecified.

## 4. How can the host preserve timing and control priority?

**Decision** — Use [ProcessContext](https://github.com/steinbergmedia/vst3_pluginterfaces/blob/4f547e8e102b47de4a8b8aaf343c73b700786372/vst/ivstprocesscontext.h) and sample-offset [parameter queues](https://github.com/steinbergmedia/vst3_pluginterfaces/blob/4f547e8e102b47de4a8b8aaf343c73b700786372/vst/ivstparameterchanges.h#L38-L81). Map each assigned CC to a separate writable input parameter through [IMidiMapping](https://github.com/steinbergmedia/vst3_pluginterfaces/blob/4f547e8e102b47de4a8b8aaf343c73b700786372/vst/ivsteditcontroller.h#L602-L620). Resolve simultaneous changes per control. Send non-parameter commands on the [SDK connection’s UI thread](https://raw.githubusercontent.com/steinbergmedia/vst3_pluginterfaces/4f547e8e102b47de4a8b8aaf343c73b700786372/vst/ivstmessage.h). Exercise accepted and refused note events through a small SDK test host.

**Rationale** — [VST3 translates controllers into parameters](https://steinbergmedia.github.io/vst3_dev_portal/pages/Technical+Documentation/About+MIDI/Index.html). Mapping straight to the automation ID loses source identity. The hidden flag implies read-only in this SDK. One context describes a block. A reported loop can split it internally, but unreported tempo changes and seeks cannot be reconstructed. Compare equivalent input timelines, including explicit change boundaries. Record host gaps separately.

**Alternatives considered** — Reading only the final value per callback moves hits between buffers. Assuming raw incoming CC events or guaranteed downstream MIDI support would make routing depend on host-specific behavior. A scan alone cannot establish routing or session recall.

## 5. How should both systems decode and identify the same file?

**Decision** — Pin [FFmpeg 8.1.4 source](https://ffmpeg.org/download.html) for private, symbol-isolated static avformat, avcodec, avutil and swresample libraries. Build an allowlist from `--disable-everything --disable-autodetect --disable-network --disable-programs --enable-version3` with built-in audio demuxers, parsers, decoders and conversion only. Keep external libraries, nonfree and GPL-only features off. Retain the LGPL v3-or-later notices, exact sources and rebuild/relink materials. Verify configured license and dependency list on both systems before import. See [versioned license](https://github.com/FFmpeg/FFmpeg/blob/n8.1.4/LICENSE.md) and [Windows toolchain](https://ffmpeg.org/platform.html#Windows).

**Rationale** — Use one seekable local byte snapshot per load for probing, [SHA-256](https://ffmpeg.org/doxygen/trunk/group__lavu__sha.html) and decoding. Count playable frames per channel after signaled padding and [decoder drain](https://ffmpeg.org/doxygen/trunk/group__lavc__encdec.html), before resampling. A 48 kHz file crosses the limit at 1,440,001 frames. Without trim metadata, all decoded frames count. Compare file bytes including tags, so even metadata-only edits require consent. Immutable prepared samples and generation checks keep I/O off the audio thread.

**Alternatives considered** — Native Apple and Windows media APIs create two paths for AAC padding, missing codecs and malformed files. A system FFmpeg executable adds deployment and process-launch dependencies. Duration tags alone cannot enforce a one-frame boundary. Filename-only matching permits unintended substitutions.

## 6. What survives a move or a preset edit?

**Decision** — Version two strict UTF-8 JSON envelopes. Use [nlohmann/json 3.12.0](https://github.com/nlohmann/json/blob/v3.12.0/LICENSE.MIT) (MIT) only off the audio thread with size, depth, duplicate key and type checks. Project state includes the pattern by value plus all performance settings. Presets encode only a named pattern. A sibling temporary file and an atomic replacement protect user saves.

**Rationale** — A single pattern schema makes omission of rack fields testable. Slot references survive missing media. Save the accepted identity until a replacement is approved. Validate a complete candidate before swapping anything. Preserve the first released fixtures for migration tests.

**Alternatives considered** — Serializing native structs depends on padding and platform layout. Linking the project to a live preset file can change old songs. Embedded audio defeats portable groove reuse.

## 7. How can the artwork stay readable during playback?

**Decision** — Draw original VSTGUI vector paths. Rebuild geometry on size changes, poll bounded event counters at 30 Hz and animate only on the editor thread. Use the navy panels, value arcs and buttons observed in `../cumulus/src/editor/Theme.h` and the lane order in `../marbls-vst/src/ui/InstrumentStyle.h`. Treat the adjacent projects as visual references only.

**Rationale** — Crossing gaps, line styles and labels make a static grayscale weave legible. Independent counters distinguish rhythmic activity from audible sample starts. A default-size comparison and first-use walkthrough test observable results.

**Alternatives considered** — Copying sibling editor code would introduce unrelated dependencies and licensing obligations. A background illustration cannot reliably connect controls to live events across sizes. A repaint request per hit couples callback work to the editor.
