# Lattice validation quickstart

These are the build and test interfaces to deliver during implementation. This planning revision has no CMake project, binaries or test runners. Run commands from the repository root once the corresponding targets exist. The [plan](plan.md) distinguishes routine checks from feature acceptance.

## 1. Core on either system

Install CMake 3.25+ and a C++20 compiler (Xcode command line tools or Visual Studio 2022 with Desktop development with C++ and Windows SDK). Use a developer shell on Windows. No host, paid software, audio device, network, Python or sibling checkout is needed for the core suite.

```sh
cmake -S . -B build/core -DLATTICE_BUILD_VST3=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build/core --config Release
ctest --test-dir build/core -C Release -L core --no-tests=error --output-on-failure
```

Expect zero failures. For a change, first run a focused case with `-R <case>` and confirm the expected failure before implementing it. Keep each regression. Use a recorded failing journey and expected observation first when automation is impossible.

- **SC-002** — `reference_parity` checks 21 Map cases step by step, then all 105 Euclidean steps against the independent [reference fixtures](contracts/rhythm.md). Check zero-density cycle starts and a density sweep.
- **SC-003** — `timeline_replay` compares absolute sample, slot and event kind across two eight-bar runs with nominal blocks 64 and 257, also cutting one callback a frame before a hit. Use 4/4 at 48 kHz, seed 42, a boundary density change, a tempo change from 120 to 90 at quarter 8, two passes over `[12,16)`, a seek to quarter 20.0625 and a stop/restart after four more quarters. Play eight further quarters from the stopped position. This totals 32 played quarters excluding stopped time. Log the segments and their offsets. Expect identical ordered traces, no loop-end duplicate, no catch-up, no held notes and exact static swing positions. Repeat with invalid time, bypass, mode changes and a simultaneous preset/CC/automation edit. Run `module_replay` below to include the editor.
- **Boundary cases** — Replay the [preset and randomness fixtures](contracts/rhythm.md#boundary-regression-cases). In `control_order`, send public kick density 0% then 100% at Init step zero and reverse them in a separate run. Expect kick and accent only for the first order. Compare blocks of 1, 64 and 257 frames. With eight points ending in zero expect silence. A ninth rejects that group and leaves Init density at 50%. Repeat the overflow case with discrete mapped CC and send a valid zero at the next sample to verify later offsets survive. Test an invalid final value within the limit and a zero-frame flush separately.
- **SC-004, SC-008** — `rack_events` and `factory_bank` check 23 Init starts per enabled output, note pairing, empty rack equivalence and seven distinct eight-bar traces. Verify releases by one thirty-second note or earlier at retrigger. Refuse a due release through the deadline, then restore capacity and require exactly one original-address release before new starts. Check local continuity and no replay of suppressed starts. Use compiled pattern values in the core check and the actual serialized bank in integration.

## 2. Full build and targeted boundaries

Run general checks locally on this Mac. Use Zeus for Windows builds and Windows-specific checks. Also install Git, Python 3.11+, an internet connection for initial source preparation and native build tools for the pinned libraries. On Windows add MSYS2 with make, diffutils and NASM on the build path from the x64 developer shell. The preparation helper must verify pinned inputs, build private codecs, and use cached inputs for repeat runs. The plug-in needs no system FFmpeg.

```sh
python3 tools/prepare.py --locked
cmake -S . -B build/full -DLATTICE_BUILD_VST3=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build/full --config Release
ctest --test-dir build/full -C Release -L core --no-tests=error --output-on-failure
ctest --test-dir build/full -C Release -L integration --no-tests=error --output-on-failure
```

Use `py -3` in place of `python3` on Windows. Expect `build/full/scan/Lattice.vst3` and fixture audio under `build/full/fixtures`. A missing required fixture is a failure. The integration label covers these targeted boundaries, which can also run individually with `-R`.

| Case | Check |
|---|---|
| `module_replay` | Load the built module. Repeat SC-003 with editor open then closed. Compare exact traces, automation interpolation, cleared CC mapping and restored parameter identities. Compare SDK duplicate offsets and the acceptance and switch frames for replayed presets. Exercise route conflicts, old-address releases, refused events and recovery per [host contract](contracts/host.md). |
| `callback_guard` | Render six slots while the worker is busy and editor is opening, closing and idle. Trap allocation, deallocation, locks, I/O and logging. Check bounded overload and no extra hits. Run the [timed FR-016 check](contracts/host.md#callback-budget) separately with instrumentation disabled. Record overruns and any matched control results. |
| `media_import` | SC-010 checks mono and stereo across all [media cases](contracts/storage.md), including both AAC containers, audition, pitch, sequenced playback and reopen. Include 30 s and one extra frame, damaged data, renamed unsupported media, multiple files and stale replacements. |
| `state_roundtrip` | SC-005 compares saved settings and events with fixtures from both platforms. Reject truncated, duplicate-route and future state without mutations. Reopen with missing and changed contents. Exercise [concurrent saves](contracts/storage.md#project-save) with occupied readers and no subsequent callback. Include the previous released version when available. |
| `preset_roundtrip` | SC-008 and SC-009 compare eight bars after restart with a different kit. Exercise cancel, confirmed overwrite, failed write, malformed load, and a reopened song after deleting its preset. Assert no file references or audio in either preset type. |

## 3. Local OpenStudio and musical acceptance

For Mac discovery with the installed OpenStudio 0.1.09, use the staged bundle and a separate probe home.

```sh
mkdir -p build/probe/home
HOME="$PWD/build/probe/home" CFFIXED_USER_HOME="$PWD/build/probe/home" \
  /Applications/OpenStudio.app/Contents/MacOS/OpenStudio \
  --plugin-scan-probe-headless "$PWD/build/full/scan/Lattice.vst3" \
  --plugin-format VST3 --plugin-qualify --plugin-editor-check \
  --report "$PWD/build/probe/scan.xml"
```

Inspect the new XML for successful discovery, creation and editor checks. For the interactive pass add the staged scan directory to the test host or use its normal user plug-in installation flow. Rescan, insert Lattice on an instrument track and monitor stereo output. Use a compatible Windows VST3 host on Zeus for the Windows journey.

1. **SC-001, SC-006** — Before giving instructions about the artwork, ask a first-time musician what they see. Record their own words. With six prepared files and no manual or routing, time loading the kit, hearing all slots, moving the map and isolating one part. Target ≤3 minutes, unprompted recognition of interwoven networks and separate appeal and readability ratings ≥4/5. In grayscale with audio and sends silent, trace all three pairs, identify an accent and locate the point. Check all [editor sizes](contracts/editor.md).
2. **SC-004, SC-010** — With both outputs selected and transport stopped, audition each slot, expecting one local onset and zero transmitted notes. Play Init with six distinct samples. Record in audio, MIDI and combined modes. Verify paired snare accents, then send only slot 5, remap an active note, reject a duplicate, mute and clear all samples. Use a routing-capable host or module receiver for MIDI evidence when routing is unavailable. Check audio and help in the limited host.
3. **SC-003, SC-005** — Change densities, record a map sweep, loop, seek, bypass and stop/restart. Save with custom mappings, reopen and play with the view closed. Move a sample, relink it, then substitute different valid bytes at its path and reopen. Only that audio must wait for approval. Verify MIDI continues, acceptance survives a save, and invalid replacements preserve the kit. Exchange performance fixtures and the identical media between systems, relinking local paths as necessary.
4. **SC-008, SC-009** — Offline, browse Init and the six showcases on empty and full racks, including changes during playback. Check unaltered mix and routing. Save a variation, cancel an overwrite, restart, recall on a different kit without the original files, then compare eight bars at the same position. Confirm replacement separately and reopen the original project.
5. **SC-007** — Compare Cumulus, Marbls and Lattice at default size, idle and playing. Identify header, panels and headings, palette, dials and button states in all three. Cover product names and identify Lattice by emblem and playable weave.

## 4. Stable release decision

For the same revision on both systems record revision, OS, host version, build and core results, one host journey and gaps. The routine journey covers insertion, playback, map and density edits, looping, stop/restart, save/reopen and playback with editor closed. CI or a contributor can supply platform results. The larger feature checks above target specific claims and regressions. Keep preview status for missing platform evidence. Block stable release on reproducible crashes, hangs, session loss, stuck notes or timing regressions. Describe lesser issues. Before distributing any build, verify the corresponding source package and notices in [research](research.md).
