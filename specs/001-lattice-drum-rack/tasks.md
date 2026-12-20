---
description: "Implementation tasks for the Lattice Drum Rack VST3 instrument"
---

# Tasks: Lattice Drum Rack

**Input** — [Plan](plan.md), [specification](spec.md), [research](research.md), [data model](data-model.md), [quickstart](quickstart.md) and [constitution](../../.specify/memory/constitution.md).

**Contracts** — [Rhythm and bank](contracts/rhythm.md) · [Host and real-time processing](contracts/host.md) · [Storage](contracts/storage.md) · [Editor](contracts/editor.md)

## Format and paths

- IDs give a safe execution order. `[USn]` keeps the specification's story number. `[P]` marks independent work within the groups listed below. Join each group before its dependent work.
- Source, test and evidence paths start at the repository root. Design links are relative to this file. Linked field names use the entity and array spelling in the model. `Part.index` names the derived index in the Part row.
- Use the [quickstart commands](quickstart.md) on the Mac for routine checks. Reserve Zeus for Windows-specific work. Keep generated builds and local media outside tracked source.

**Test first** — For each behavior, register its focused case with CTest, run it with `-R` and observe the intended failure before writing the smallest fix. Refactor on green and retain the regression. Use buildable stubs or test doubles to expose the missing behavior. Split broad test tasks into cases as needed. A missing binary or broken build does not demonstrate a behavior failure. For host-only or listening checks, record the failing journey and expected observation first. Record command, outcome and platform gaps with each change.

## Phase 1: Setup

**Goal** — Make the portable suite independent of a DAW and make full builds reproducible from audited inputs.

- [ ] T001 [P] Audit the exact files, revisions, hashes, submodules, licenses and redistribution requirements from [research](research.md) in `cmake/inputs.json` and `THIRD_PARTY_NOTICES.md` before importing Grids, avrlib, SDK/VSTGUI, FFmpeg or nlohmann/json material.
- [ ] T002 [P] Bootstrap C++20, CMake 3.25+, `LATTICE_BUILD_VST3`, portable core/engine targets and labeled CTest registration with test source discovery in `CMakeLists.txt` and `tests/CMakeLists.txt`. Add a runnable assertion harness in `tests/core/TestMain.cpp` and exclude build/cache outputs in `.gitignore`.
- [ ] T003 Add GPL-3.0-or-later terms in `LICENSE` and `README.md`, retain upstream attribution and dated changes in `THIRD_PARTY_NOTICES.md` and define how to pair each distributed build with corresponding source.
- [ ] T004 [P] Implement the `--locked` option in `tools/prepare.py` for Python 3.11+ with cache verification, recursive SDK and JSON preparation and private symbol-isolated static FFmpeg builds per research §5. Check configured licenses, allowlists and linked dependencies on Apple Clang and Windows MSVC/MSYS2 builds. Fail on input drift.
- [ ] T005 [P] Generate independent expected six-bit masks including silent steps in `tests/fixtures/reference/map.csv` and `tests/fixtures/reference/euclidean.csv` with `tools/reference/generate.py` using the pinned upstream generator, tables and AVR arithmetic. Record provenance and regeneration steps in `tests/fixtures/reference/README.md`. Keep production helpers out of the oracle.
- [ ] T006 [P] Allocate fixed processor and controller class IDs before saving fixtures and freeze the host contract's public IDs, names, steps, flags and MIDI proxy formula in `src/vst3/Identity.h`.

**Checkpoint** — Configure and build the core with the plug-in disabled offline. Verify a repeated locked preparation uses cached inputs and that regenerating the reference fixtures yields identical files.

## Phase 2: Foundational prerequisites

**Goal** — Prove six-stream timing, parameter precedence, bounded publication and basic VST3 behavior before starting a story. Covers FR-001–FR-007 and the shared safety mechanisms of FR-013, FR-016 and FR-017.

### Tests first

- [ ] T007 [P] Add `reference_parity` in `tests/core/ReferenceParity.cpp` against [rhythm](contracts/rhythm.md) and T005. Compare every slot at every step for the 21 Map vectors and 105 Euclidean steps. Include seams, strict thresholds, density monotonicity, accent gating, length extremes and silent mains with cycle starts (SC-002).
- [ ] T008 [P] Add `timeline_replay` in `tests/core/TimelineReplay.cpp` and the shared segmented passage in `tests/fixtures/Timeline.h` using quickstart §1. Compare ordered sample, slot and kind at 64/257 frames and a one-frame split. Cover negative positions, meter, tempo, loop edges, seeks, invalid timing, bypass, restart and zero-frame flushes (SC-003).
- [ ] T009 [P] Test seeded cycles, partial-cycle entry, latching, mode retention, lengths 3/5/7 at step 15, straight/full swing offsets and moving a pending step across an edit in `tests/core/Variation.cpp`. Check identical hit selection and exact eighth boundaries. Replay the [partial-cycle loop and bypass fixture](contracts/rhythm.md#boundary-regression-cases) with amount edits across different partitions.
- [ ] T010 [P] Register `control_order` and test [host](contracts/host.md#input-and-edit-order) control order in `tests/core/ControlOrder.cpp` with synthetic preset values, CC proxies and public curves. Assert 100/50/0 at the contested step, separate automation history, boundary versus late edits, empty queues and invalid values. Replay the quickstart duplicate cases at 1/64/257 frames, including the eight-point limit, overflow isolation, bounded skipping of a long run and flush.
- [ ] T011 [P] Exercise [model](data-model.md) defaults and ownership in `tests/core/Publication.cpp`. Check invalid edits, stale generations, full command queues, inactive commits and coherent saves without an editor. Pin older save and editor readers, commit twice and require a fresh complete save without another process call per [project save](contracts/storage.md#project-save).
- [ ] T012 [P] Build an SDK module runner in `tools/host/ModuleHost.cpp` and initial `module_replay` cases in `tests/integration/ModuleReplay.cpp` for [host](contracts/host.md) identity, buses, both precisions, rates, offline render, segmented contexts, mapped CC, stopped calls, copied/delayed replies and absent or refusing event lists. Replay duplicate offsets through SDK queues at 1/64/257 frames and compare effective controls and hits.
- [ ] T013 [P] Add `callback_guard` instrumentation in `tools/host/CallbackGuard.cpp` and `tests/integration/CallbackGuard.cpp` to catch allocation, reclamation, locks, I/O, logging or waits during process, flush, overload, handoff and lifecycle transitions. Include a blocked producer, closed view and invalid buffers.

### Implementation

- [ ] T014 Implement Init, normalized values, part ordering and role derivation in `src/core/Pattern.h` per [`Pattern.mode`](data-model.md#persistent-values), [`Pattern.map`](data-model.md#persistent-values), [`Pattern.euclidean`](data-model.md#persistent-values), [`Pattern.seed`](data-model.md#persistent-values), [`Map settings.x`](data-model.md#persistent-values), [`Map settings.y`](data-model.md#persistent-values), [`Map settings.density[3]`](data-model.md#persistent-values), [`Map settings.variation`](data-model.md#persistent-values), [`Map settings.amount`](data-model.md#persistent-values), [`Euclidean settings.length[3]`](data-model.md#persistent-values), [`Euclidean settings.density[3]`](data-model.md#persistent-values) and [`Part.index`](data-model.md#persistent-values).
- [ ] T015 [P] Extract only the ordered nodes and masks with `tools/reference/extract.py` into attributed `resources/grids/Tables.h` and `resources/grids/README.md`. Implement the independent production byte conversion, truncated X/Y blends, hit/companion decisions and Euclidean bit lookup in `src/core/Rhythm.cpp`.
- [ ] T016 [P] Implement signed beat arithmetic, anchor continuity, half-open segments, sample snapping, deferred boundary ownership, loop splitting and invalid-time detection in `src/core/Transport.cpp` per [host transport](contracts/host.md#transport).
- [ ] T017 [P] Define the validated performance and editable routing values in `src/engine/Performance.h` per [`Performance.pattern`](data-model.md#persistent-values), [`Performance.slots[6]`](data-model.md#persistent-values), [`Performance.output`](data-model.md#persistent-values), [`Performance.assignments`](data-model.md#persistent-values), [`Performance.bypass`](data-model.md#persistent-values), [`Performance.origin`](data-model.md#persistent-values), [`Slot.id`](data-model.md#persistent-values), [`Slot.sample`](data-model.md#persistent-values), [`Slot.level`](data-model.md#persistent-values), [`Slot.mute`](data-model.md#persistent-values), [`Slot.send`](data-model.md#persistent-values), [`Send.enabled`](data-model.md#persistent-values), [`Send.channel`](data-model.md#persistent-values), [`Send.note`](data-model.md#persistent-values), [`Send.velocity`](data-model.md#persistent-values), [`Assignment.target`](data-model.md#persistent-values), [`Assignment.channel`](data-model.md#persistent-values), [`Assignment.cc`](data-model.md#persistent-values) and [`Origin.bank`](data-model.md#persistent-values), [`Origin.name`](data-model.md#persistent-values), [`Origin.baseline`](data-model.md#persistent-values). Keep variable-size metadata on the control side and use a handle for sample references.
- [ ] T018 Implement bounded point cursors and sample-wise control resolution in `src/core/ControlOrder.cpp`. Apply safety gates, pending pattern, discrete CC and public controls before decisions. Resolve same-offset points before interpolation using the [per-offset limit and bounded skip](contracts/host.md#callback-budget). Interpolate continuous public points from offset −1, preserve their own history and diagnose malformed or excess input.
- [ ] T019 Integrate transport, controls and masks in `src/core/Scheduler.cpp`. Track step identities and emit timestamped slot events. Implement indexed SplitMix64, latching on cycle start, first loop entry, wraps and bypass recovery, midpoint swing and live rescheduling rules, independent lengths and song-aligned mode changes per [rhythm](contracts/rhythm.md).
- [ ] T020 Implement the off-thread coordinator, generation-tagged fixed SPSC commands and reader-owned snapshots in `src/engine/Coordinator.cpp` and `src/engine/Exchange.h`. Use the [dedicated three-slot save exchange](data-model.md#publication-and-recall). Publish committed values and automation before acknowledgement. Keep positions and path/onset counters separate. Require lock-free atomics, consume bounded heads and report backpressure.
- [ ] T021 Implement prepared/stopped/playing transitions in `src/engine/Engine.cpp` and a fixed release ledger in `src/engine/Releases.cpp`. Support an injected note pair for the early host probe. End prior playback on interruptions, preserve original note addresses, retry refused releases first, suppress blocked starts and resume without catch-up. Keep transient state out of saves.
- [ ] T022 Wire the Instrument / Drum factory, split component/controller and staged `build/full/scan/Lattice.vst3` target in `CMakeLists.txt`, `src/vst3/Factory.cpp` and `src/vst3/Processor.cpp`. Bridge probe notes to SDK event lists and adapt the contracted stereo/event buses, zero latency, float/double, offline, context requests, safe slicing, flush and invalid-buffer paths to the engine.
- [ ] T023 Register public parameters, musical conversions, bypass and writable non-automatable proxies in `src/vst3/Controller.cpp`. Implement IMidiMapping, channel translation, assignment notifications and bounded queue ingestion in `src/vst3/Parameters.cpp`. Ignore incoming notes and unassigned proxies.
- [ ] T024 Implement versioned UI-thread IConnectionPoint requests, acknowledgements, snapshot refresh and stale-reply checks in `src/vst3/Connection.cpp`. Use copied values and request/generation IDs, support effective-frame acknowledgements, refresh host state without gesture echo and support a full snapshot on attach.
- [ ] T025 Run the staged module through `tools/host/ModuleHost.cpp` using an injected route and mapping. Verify the first writable release after refusal, stopped callbacks, context splits and proxy provenance. Record core and integration results plus actual OpenStudio transport capabilities in `specs/001-lattice-drum-rack/evidence/foundation.md`.

**Checkpoint** — Require passing reference, replay, control, publication and guard cases and the module probe before story work. Keep host limitations distinguishable from module results.

## Phase 3: User Story 1 — Find a groove with my own sounds (P1, MVP)

**Goal** — Load, audition, play, edit and reopen a six-sound kit. Deliver FR-008–FR-010, basic Map controls, local playback safety and the project state needed for this journey.

**Independent test** — In a blank session with MIDI off, drop six distinct sounds, play Init and hear all six in one cycle. Compare ordinary and layered snares, move the point, isolate each part and restore densities. Replace a sound, reject a bad drop, preview while stopped and reopen with all formats at pitch.

### Tests first

- [ ] T026 [P] [US1] Create reproducible, redistributable audio fixtures with `tools/reference/media.py` and `tests/fixtures/media/manifest.json`. Stage them under `build/full/fixtures` and fail on missing cases. Add `media_import` in `tests/integration/MediaImport.cpp` for the complete [storage matrix](contracts/storage.md#local-media), pitch, padding, drain, 1,440,000 versus 1,440,001 frames, corruption, renamed media and multiple drops (SC-010).
- [ ] T027 [P] [US1] Add `rack_events` in `tests/core/RackEvents.cpp` using synthetic mono/stereo buffers. Check Init's 23 starts, snare layers, isolated densities, gain, mute, clear, retrigger, sample-rate changes, replacement tails and one stopped preview with both outputs enabled but no MIDI or phase advance (SC-004).
- [ ] T028 [P] [US1] Test the [sample lifecycle](data-model.md#sample-lifecycle) in `tests/integration/SampleWorker.cpp`. Delay and supersede loads, clear, restore and tear down during decode. Exercise a full-length rack plus replacement, retained voices, failed decode, worker blocking and pool exhaustion.
- [ ] T029 [P] [US1] Start `state_roundtrip` in `tests/integration/StateRoundtrip.cpp` with immutable `tests/fixtures/state/v1.project.json`. Check [project format](contracts/storage.md#wire-formats), full performance equality, short transfers, precision, strict rejection without mutation, and ready, absent, altered or invalid files with the view closed. Round-trip both [overlapping saves](contracts/storage.md#project-save) and verify exact generations by their contents.
- [ ] T030 [P] [US1] Test [rack and Map interaction](contracts/editor.md) in `tests/integration/RackEditor.cpp`. Cover target highlighting, six permanent roles, file and error text, drop isolation, gestures, visible status, counters and closing during playback. Record the initial host-only test steps in `specs/001-lattice-drum-rack/evidence/rack.md`.

### Implementation

- [ ] T031 [US1] Implement accepted references in `src/media/SampleRef.h` per [`SampleRef.name`](data-model.md#persistent-values), [`SampleRef.path`](data-model.md#persistent-values), [`SampleRef.sha256`](data-model.md#persistent-values). In `src/media/Snapshot.cpp` snapshot one regular local file with bounded memory and temporary spill, hash the same complete bytes via libavutil and disallow network and nested opens.
- [ ] T032 [US1] Probe container, stream and codec together in `src/media/Decoder.cpp`. Enforce the storage allowlist, strict checked decode, stable rate, finite output, trim once, drain and reject excess duration before conversion. Prepare immutable planar floats and band-limit high-rate inputs on the worker.
- [ ] T033 [US1] Implement per-slot load coalescing, instance/performance/slot generations and safe publication in `src/media/SampleWorker.cpp` and `src/engine/SamplePool.h`. Retain accepted audio on failure, budget staged and playing handles and reclaim only after final acknowledgement on the worker.
- [ ] T034 [US1] Render independent one-shots and isolated preview in `src/engine/Voices.cpp`. Implement fractional playback with precomputed low-pass interpolation, stereo mixing, bounded de-click, old-tail retention and next-hit swaps. Wire event offsets, local lights, mute/clear, stop, bypass and audition to `src/engine/Engine.cpp`.
- [ ] T035 [US1] Implement shared strict JSON parsing, pattern encoding and the v1 project reader/writer in `src/state/Json.cpp` and `src/state/Project.cpp` per [wire formats](contracts/storage.md#wire-formats). Check size before allocation, depth, duplicate/unknown keys, encoding, types and model invariants. Preserve exact seeds, identities, paths and numeric precision.
- [ ] T036 [US1] Connect complete stream reads/writes and controller state to `src/vst3/ComponentState.cpp`. In `src/state/Restore.cpp` resolve media off-thread before normal render, classify unavailable slots, commit a whole generation at a safe or inactive boundary and preserve the prior performance on bad state. Serialize save readers off-thread and acquire a committed sequence at least as recent as save entry, including while stopped or closed.
- [ ] T037 [US1] Create the default VSTGUI view, attach/detach polling, map point, axes, densities, transport and bypass in `src/editor/Editor.cpp` and `src/editor/Map.cpp`. Send begin/perform/end gestures and show current values, position and silent event indicators from a fresh counter baseline.
- [ ] T038 [US1] Connect six permanent paired targets in `src/editor/Rack.cpp` to drop, replacement, clear, gain, mute and preview commands. Show full filenames, all lifecycle states, actual onsets and adjacent actionable errors including supported formats and duration. Keep ordinary and companion roles distinct.
- [ ] T039 [US1] Run focused core and full checks, then quickstart §§2–3 discovery and the independent journey in installed OpenStudio. Inspect fresh `build/probe/scan.xml` and record Mac format, replacement, preview, map and reopen evidence in `specs/001-lattice-drum-rack/evidence/rack.md`. Reserve the unprompted SC-001 walkthrough for the finished editor.

**Checkpoint** — Demonstrate the local kit MVP without external routing, a preset library or a second machine. Record any host restriction on stopped processing.

## Phase 4: User Story 2 — Drive another instrument (P1)

**Goal** — Route each stream independently while keeping the local groove in phase. Covers FR-011–FR-013 and the MIDI half of SC-004.

**Independent test** — With no samples, capture all six destinations and compare starts with the displayed events. Enable only slot 5 and add a full kit. Switch output modes, remap a sounding note and attempt a duplicate. Verify local audio, accepted starts and matching old-address releases.

### Tests first

- [ ] T040 [P] [US2] Extend `rack_events` in `tests/core/RackEvents.cpp` for the [output matrix](contracts/host.md#output-and-recovery), simultaneous starts, retrigger order, due beats through tempo changes, remap, disable, duplicate enable and uninterrupted events with empty, missing or muted samples.
- [ ] T041 [P] [US2] Exercise real SDK event offsets, velocity, unique note IDs, six simultaneous starts, absent lists, zero capacity, refused starts/offs and next-writable recovery in `tests/integration/MidiOutput.cpp`. Verify release within one thirty-second note when writable. Force refusal through that deadline, then require exactly one old-address release at first capacity before new starts, uninterrupted audio and no replay of dropped starts.
- [ ] T042 [P] [US2] Add [routing UI](contracts/editor.md#actions-and-feedback) checks in `tests/integration/RoutingEditor.cpp` for default addresses, edits, transactional rejection, local-only host help, distinct timing/overflow warnings and project recall.

### Implementation

- [ ] T043 [US2] Validate output, destination and enable edits atomically in `src/engine/Routing.cpp`. Preserve current notes on conflicts, apply velocity on the next hit and end affected audio or old-address notes on disable/remap without resetting rhythm.
- [ ] T044 [US2] Integrate `src/engine/Releases.cpp` with `src/engine/MidiOutput.cpp` and `src/vst3/EventWriter.cpp`. Schedule by due beat within a thirty-second. Submit releases before retriggers and suppress starts while a release is blocked. Resume starts in slot order at audio offsets when writable. Track accepted notes only and preserve release obligations across blocked calls.
- [ ] T045 [US2] Connect header output selection, per-slot sends, channel, note, velocity, routing help and diagnostics in `src/editor/Routing.cpp` and `src/editor/Editor.cpp`. Publish accepted changes to the project snapshot and display rejection without changing either route.
- [ ] T046 [US2] Run the quickstart SC-004 journey with a receiver, compare 23 Init events per enabled output, stop with notes active, test slot 5 only, clear the rack and verify preview isolation. Record actual host routing/stop behavior and separate module fallback results in `specs/001-lattice-drum-rack/evidence/routing.md`.

**Checkpoint** — Verify external-only, audio-only and combined playback, including recovery after event refusal. In a host without MIDI routing, verify audio, editing and help independently.

## Phase 5: User Story 5 — Explore factory grooves and save my own (P1)

**Goal** — Browse seven offline grooves and carry an edited pattern between kits without importing any rack settings. Covers FR-021–FR-024 and the preset portion of FR-007.

**Independent test** — Browse every entry on an empty rack, then with a custom kit and sends. Save a variation, cancel an overwrite and restart. Recall it in a second project without the original media, compare eight bars and reopen the first song after replacing or removing its preset.

### Tests first

- [ ] T047 [P] [US5] Add `factory_bank` in `tests/core/FactoryBank.cpp`. Compare ordered eight-bar events and offsets, showcase behaviors, per-entry totals and Seed 42 cycle counts against [factory bank v1](contracts/rhythm.md#factory-bank-v1), including empty and loaded racks (SC-008).
- [ ] T048 [P] [US5] Test [incoming grid changes](contracts/rhythm.md#changes-and-comparisons) in `tests/core/PresetSwitch.cpp`. Include silent and swung boundaries, pending supersession, stopped selection, seek, loop, concurrent overrides, tails, note release and no duplicate hits. Compare exact switch frames for [early, exact and late requests](contracts/rhythm.md#boundary-regression-cases) at 1/64/257 frames. Add module cases in `tests/integration/ModuleReplay.cpp` for untimed admission, delayed delivery and replay of acknowledged frames.
- [ ] T049 [P] [US5] Add `preset_roundtrip` in `tests/integration/PresetRoundtrip.cpp` against [storage](contracts/storage.md). Verify serialized bank parity, excluded fields, damaged loads, names, restart on another kit, revision races, cancellation, atomic failure, successful replace and song independence after deletion (SC-009).
- [ ] T050 [P] [US5] Test [header actions](contracts/editor.md#actions-and-feedback) in `tests/integration/PresetEditor.cpp` for offline descriptions, empty-kit hint, pending versus committed selection, edit and revert, save-as, confirmation and visible failure with the old entry intact.

### Implementation

- [ ] T051 [US5] Implement the reusable value in `src/core/Preset.h` per [`Preset.name`](data-model.md#persistent-values), [`Preset.pattern`](data-model.md#persistent-values), [`Preset.description`](data-model.md#persistent-values). Build the read-only bank from `resources/presets/factory.json` with `tools/reference/compile_bank.py` and check in `resources/presets/FactoryBank.h` for offline core tests. Use exact settings, inactive modes and descriptions from the rhythm contract.
- [ ] T052 [US5] Extend the pattern codec with the strict v1 user envelope in `src/state/Preset.cpp`. Validate the serialized factory values, keep descriptions outside the user payload and reject foreign fields, unsupported versions and malformed entries before applying anything.
- [ ] T053 [US5] Implement native per-user paths, menu refresh, name validation, hashed filenames and stored-name verification in `src/state/Library.cpp`. Guard writes off-thread, recheck the confirmed revision and verify, flush and atomically install sibling files with replace/no-overwrite semantics in `src/state/AtomicFile.cpp`.
- [ ] T054 [US5] Implement pending incoming-grid selection in `src/core/PresetSwitch.cpp` and `src/core/Scheduler.cpp`. Use [processor acceptance frames](contracts/host.md#controller-and-processor-exchange), including in-block timestamps and late delivery. Keep outgoing steps strictly earlier, recompute on discontinuity, commit on stop or stopped selection and resolve simultaneous overrides before evaluating the destination step.
- [ ] T055 [US5] Commit only the pattern and origin in `src/engine/Coordinator.cpp` and `src/engine/Engine.cpp`. Acknowledge effective request and switch frames separately. Release outgoing notes, retain allowed sample tails and publish effective values without automation echo. Update saved baselines on success, preserve the project copy independently and compare pattern edits by value.
- [ ] T056 [US5] Implement Factory, User and Save preset in `src/editor/PresetMenu.cpp` with active name, edited mark, pending selection, descriptions, empty-kit guidance, naming, Replace/Cancel, renewed confirmation after races and inline errors. Wire the header in `src/editor/Editor.cpp`.
- [ ] T057 [US5] Run SC-008/009 offline in OpenStudio with mid-play changes and a restarted second project. Compare eight bars, immutable originals, mix, mappings and routing. Verify the T048 acceptance and switch frames and the simultaneous 100/50/0 case through `tests/integration/ModuleReplay.cpp` and record results in `specs/001-lattice-drum-rack/evidence/presets.md`.

**Checkpoint** — Recall works without original files or a live link to the user library. All seven entries have distinct traces and preserve the receiving kit.

## Phase 6: User Story 3 — Perform a changing rhythm through the artwork (P2)

**Goal** — Play the Map and unequal cycles through an original woven editor, host automation and assignable controllers. Covers FR-004–FR-007, FR-014–FR-016 and FR-019–FR-020.

**Independent test** — With an empty rack and no receiver, trace each part to its pair, move the point, record and replay a seeded sweep, switch randomness to swing, then check 3/5/7 step indicators. Map and clear a hat controller. Verify silent path activity separately from real onsets.

### Tests first

- [ ] T058 [P] [US3] Test [host gestures and assignments](contracts/host.md#input-and-edit-order) in `tests/integration/ControllerEdits.cpp` across every assignable target. Check host notifications, conflicting CCs, changed/cleared assignments, malformed values, public interpolation over MIDI and no echo during replay.
- [ ] T059 [P] [US3] Test [editor geometry](contracts/editor.md#layout-and-visual-identity) in `tests/integration/EditorLayout.cpp` for all scales, declined resize, display scaling, control and drop bounds, focus, label clipping, crossing gaps, both branch endpoints and separate strand/point hit regions.
- [ ] T060 [P] [US3] Test repeated, simultaneous and silent pulses, audition-only lights, Euclidean cycle positions, reopening baselines and transport continuity during edits, resize and load in `tests/integration/EditorActivity.cpp`. Record the pre-change visual and host-only cases in `specs/001-lattice-drum-rack/evidence/editor.md` without coaching the acceptance reviewer.

### Implementation

- [ ] T061 [P] [US3] Implement original navy panels, heading accents, typography, part palette, gold timing details, value arcs, pointers, ticks, mint buttons, woven emblem and LATTICE header in `src/editor/Theme.h` and `src/editor/Header.cpp` using [editor](contracts/editor.md) and research §7 as visual guidance.
- [ ] T062 [P] [US3] Implement named keyboard controls, numeric entry, focus feedback, minimum target/text dimensions and 1080 × 760 geometry in `src/editor/Layout.cpp`. Negotiate 100/125/150% with host and display scaling, retain the last accepted size and transform hit regions with drawing.
- [ ] T063 [P] [US3] Build the assignment menu in `src/editor/Assignments.cpp` with channel/CC selection, inspect, explicit reassign, clear, named conflict and host-support help. Wire accepted changes to the existing mapping, command and snapshot interfaces.
- [ ] T064 [US3] Complete axis, density, rhythm mode, variation choice/amount, length, cycle ring and position controls in `src/editor/Map.cpp` and `src/editor/Controls.cpp`. Show musical units, retain inactive settings, relabel companions and connect gestures, automation playback and assignments including level and mute.
- [ ] T065 [US3] Draw three original vector networks with alternating crossings, contracted line styles, shapes, colors and labeled branches in `src/editor/Weave.cpp`. Preserve all six paths in either mode and highlight a selected pair independently of point drags and parameter changes.
- [ ] T066 [US3] Integrate the header, rack, routing and weave in `src/editor/Editor.cpp` and `src/editor/Activity.cpp`. Poll latest positions and cumulative counts at 30 Hz, reinforce repeated hits, coalesce frames without losing simultaneous paths and decay on the UI thread. Rebuild geometry on resize and stop only polling on detach.
- [ ] T067 [US3] Replay the quickstart passage with the staged editor open then closed in `tests/integration/ModuleReplay.cpp`. Exercise live controller edits, clearing, automation, variation changes, a blocked loader and repeated attach/detach. Record exact event comparisons and OpenStudio mapping limitations in `specs/001-lattice-drum-rack/evidence/editor.md` (SC-003).
- [ ] T068 [US3] Conduct quickstart §3 first-use and side-by-side checks in `specs/001-lattice-drum-rack/evidence/visual-review.md`. Capture unprompted words before describing the weave, ≤3-minute kit journey, separate appeal/readability scores ≥4/5, muted grayscale tracing, all scales and idle/playing comparison with Cumulus and Marbls across five features and covered names (SC-001/006/007).

**Checkpoint** — Verify the editor journey without samples first. Keep first-use and reviewer evidence distinct from automated geometry and playback checks.

## Phase 7: User Story 4 — Return to the same performance (P2)

**Goal** — Recover moved or changed media safely and verify portable, editor-independent sessions through transport changes. Covers FR-013, FR-016–FR-018.

**Independent test** — Save with mappings, automation and variation. Reopen closed on each platform and compare the passage. Move one file, relink it, then substitute valid different bytes. Verify only its audio waits, MIDI continues and either recovery choice survives save/reopen. Loop, seek, bypass and restart without extra hits or held notes.

### Tests first

- [ ] T069 [P] [US4] Expand `state_roundtrip` in `tests/integration/StateRoundtrip.cpp` for exchanged platform fixtures, non-ASCII and foreign paths, inactive and live restores, stale jobs, pending confirmations, missing media, tag-only changes, rollback, prior released schemas when available and corrupt/future copies (SC-005).
- [ ] T070 [P] [US4] Exercise [recovery actions](contracts/editor.md#actions-and-feedback) and [project recall](contracts/storage.md#project-recall) in `tests/integration/Relink.cpp`. Test same-byte moves, different bytes, cancel, invalid files, changes between prompt and confirmation, retained references, next-hit restoration and unaffected MIDI.
- [ ] T071 [P] [US4] Extend `module_replay` in `tests/integration/ModuleReplay.cpp` for closed-view save/restore, old note cleanup, CC refresh, bypass mid-bar, invalid context, stop/start, tempo, seek and in-block wrap. Compare both block partitions and verify no catch-up or duplicate boundary events.

### Implementation

- [ ] T072 [US4] Implement single-slot relink and change approval in `src/media/Recovery.cpp`. Recheck accepted identity against a fresh candidate snapshot, invalidate stale confirmations, update the path on a match and commit approved playable replacements only after revalidation.
- [ ] T073 [US4] Wire recovery into `src/state/Restore.cpp` and `src/engine/Coordinator.cpp`. Keep the accepted reference through failed, cancelled or pending work, publish only the recovered slot for its next hit and leave other voices, mappings and sends intact.
- [ ] T074 [US4] Show the retained filename, Missing, Changed, Relink, Accept change and Relink original in `src/editor/Rack.cpp`. Connect a local file picker and explicit confirmation to recovery, surface invalid-state and per-slot errors and refresh after a closed-view restore.
- [ ] T075 [US4] Complete version dispatch and compatibility fixtures in `src/state/Project.cpp` and `tests/fixtures/state/README.md`. Connect live/inactive recall in `src/vst3/ComponentState.cpp` to release old notes, reset voices and display baselines, refresh assignments and re-anchor at the destination. Preserve v1 and add migration readers only for actual earlier formats.
- [ ] T076 [US4] Build the same revision per quickstart §2 on both systems, then run §3 recall and recovery on the Mac in OpenStudio and on Windows on Zeus. Exchange same-revision performance fixtures and identical media, reconcile local paths and compare identities, mappings, slot assignments and ordered events in both directions. Record SC-003/005 results and unresolved differences in `specs/001-lattice-drum-rack/evidence/recall.md`.

**Checkpoint** — Verify both recovery choices persist. An invalid restore changes zero accepted settings. Keep cross-platform acceptance open until both directions are observed.

## Phase 8: Polish and cross-cutting concerns

**Goal** — Verify the integrated instrument, document actual platform coverage and prepare reproducible distribution materials. Keep feature acceptance separate from routine release checks.

- [ ] T077 [P] Extend `tests/integration/CallbackGuard.cpp` to six full voices, preview, replacement, restore, full queues, refused releases, editor churn and worker stalls. Run the separate [FR-016 timing check](contracts/host.md#callback-budget) without guard hooks at 48 kHz/64 frames after 750 warm-up calls. Require zero overruns in 7,500 calls and exact events. On any miss run the matched empty control and diagnose. Record timings, outcome, control results and host gaps in `specs/001-lattice-drum-rack/evidence/callback.md`.
- [ ] T078 [P] Update `README.md` and `specs/001-lattice-drum-rack/quickstart.md` for the implemented commands, installation, external media, output routing, stopped preview, controller support, recovery and preset portability. Remove obsolete hardware and planning-only claims.
- [ ] T079 [P] Implement source and binary pairing in `tools/package.py` with checks against `cmake/inputs.json`, `LICENSE` and `THIRD_PARTY_NOTICES.md`. Include exact preferred source, dependencies, extraction inputs, modifications, build flags, scripts, relink materials and rebuild instructions. Check the actual libraries, assets and notices and record the AAC distribution review before distribution.
- [ ] T080 Run quickstart §§1–3 from clean builds on the Mac. Inspect the staged bundle and fresh isolated OpenStudio probe, exercise the interactive sample, preset and recall journeys and record revision, OS, host, commands, integration results and gaps in `specs/001-lattice-drum-rack/evidence/macos.md`.
- [ ] T081 Build the same revision with MSVC x64 on Zeus and run the core suite plus Windows-specific module, native drop, library, state exchange and editor checks. Exercise mono/stereo formats, both AAC containers, duration boundaries, pitch, failures and reopen in a compatible host (SC-010). Record versions, commands and gaps in `specs/001-lattice-drum-rack/evidence/windows.md`.
- [ ] T082 Review the evidence against quickstart §4 in `specs/001-lattice-drum-rack/evidence/release.md`. For each platform confirm same-revision build, core pass, host insertion, playback, edits, loop, stop/restart, save/reopen and closed-view playback. List SC-001 through SC-010 outcomes separately. Keep preview status for missing platform evidence, block stable release for the constitution's critical failures and describe lesser issues.

**Checkpoint** — Review linked evidence and the source package before any distribution. A scan, synthetic timing run or single-platform pass alone cannot establish stable readiness.

## Dependencies and execution order

```text
Setup T001–T006 → Foundation T007–T025 → US1 T026–T039
                                            ↓
                                      US2 T040–T046
                                            ↓
                                      US5 T047–T057
                                            ↓
                                      US3 T058–T068
                                            ↓
                                      US4 T069–T076 → Polish T077–T082
```

This is the [plan's delivery order](plan.md#delivery-sequence-and-acceptance). The following dependencies distinguish code reuse from acceptance sequencing.

| Story | Required interfaces and independent fixture |
|---|---|
| US1 | Foundation scheduler, module and publication. Use synthetic buffers and the format fixtures with no receiver. |
| US2 | Foundation event adapter and US1 editor/engine. Start with an empty rack and a module receiver. Use US1 media only for doubling checks. |
| US5 | Reuse US1's pattern codec and header. Test patterns independently with compiled values. Use US2 for preservation of live routing and releases. |
| US3 | Reuse foundation controls and counters and the US1 editor. Exercise an empty kit. Integrate the US2 routing panel and US5 header before the visual review. |
| US4 | Extend US1's state and sample worker. Use US2 for note cleanup, US5 for baseline independence and US3 for mapped gestures. A saved fixture supplies the starting performance. |

### Requirement and acceptance coverage

Use the [specification](spec.md) for pass criteria and the [quickstart](quickstart.md) for reproducing the checks.

| Behavior | Requirements | Implementation and evidence | Outcomes |
|---|---|---|---|
| Host clock, map interpolation and density | FR-001, FR-002, FR-003 | T005, T007–T008, T015–T016, T019, T022, T025 | SC-002, SC-003 |
| Variation and Euclidean phase | FR-004, FR-005 | T007–T009, T015, T019, T064, T067 | SC-002, SC-003 |
| Gesture, CC and automation precedence | FR-006, FR-007 | T010, T018, T023–T024, T054, T057–T058, T063–T064 | SC-003, SC-009 |
| Persistent rack, import and one-shots | FR-008, FR-009, FR-010 | T026–T039, T068, T080–T081 | SC-001, SC-004, SC-010 |
| Output selection, destinations and cleanup | FR-011, FR-012, FR-013 | T021, T040–T046, T071, T075–T076 | SC-003, SC-004 |
| Playable weave, activity and responsiveness | FR-014, FR-015, FR-016 | T013, T020, T033, T059–T060, T064–T068, T077 | SC-003, SC-006 |
| Project fidelity and recovery | FR-017, FR-018 | T011, T017, T029, T035–T036, T069–T076 | SC-005 |
| Visual family and part identity | FR-019, FR-020 | T059–T062, T065–T066, T068 | SC-006, SC-007 |
| Preset menu and bank | FR-021, FR-022 | T047, T050–T052, T056–T057 | SC-008 |
| Pattern switching, storage and reuse | FR-023, FR-024 | T048–T049, T052–T057, T069 | SC-008, SC-009 |

### Parallel execution examples

Groups start after earlier prerequisites. Enable test source discovery in T002 so concurrent test files do not compete for the same build file. Serialize integration changes to shared engine, scheduler, editor and module files.

| Phase | Independent work |
|---|---|
| Setup | T001 audit alongside T002 harness. After T003, T004 preparation, T005 oracle and T006 identity can proceed together. |
| Foundation | T007–T013 cover separate test boundaries. After T014, T015 tables, T016 transport and T017 performance can proceed together. |
| US1 | T026–T030 split media, mixer, worker, state and editor cases. Use synthetic buffers and independent state fixtures while the media corpus is being prepared. |
| US2 | T040 engine traces, T041 receiver refusal and T042 routing editor cases use separate fixtures. |
| US5 | T047 bank traces, T048 grid switches, T049 storage transactions and T050 menu behavior can be specified together. |
| US3 | T058–T060 cover controller, layout and activity. After the failing cases, T061 theme, T062 geometry and T063 assignment menu use separate files. |
| US4 | T069 state exchange cases, T070 relink scenarios and T071 transport replay can proceed together. |
| Polish | T077 callback checks, T078 documentation and T079 packaging can proceed independently before the final builds. |

## Implementation strategy

1. **MVP first** — Complete T001–T039. Demonstrate one local kit in OpenStudio, including replacement failure, stopped audition and project reopen. Keep this a preview.
2. **Finish P1** — Add external routing, then portable presets. Repeat the local kit journey after each integration and compare events across output modes and preset switches.
3. **Finish P2** — Complete performance controls and visual review, then verify recovery across systems. Reuse the same timeline and media fixtures to isolate differences.
4. **Qualify the candidate** — Reuse applicable evidence from the same revision. Run targeted regressions for new findings and repeat affected checks after fixes. Record any unobserved result as pending.
