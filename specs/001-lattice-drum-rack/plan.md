# Implementation Plan: Lattice Drum Rack

**Spec Kit feature** `001-lattice-drum-rack` · **Git branch** `main` · **Date** 2026-12-19

**Input** [Clarified feature specification](spec.md) · **Status** Phase 1 design complete

## Summary

Build one VST3 drum instrument for macOS and Windows. A portable sequencer produces six timestamped event streams from the Grids map or three Euclidean cycles. Each event independently feeds a one-shot sample, a MIDI send and a strand of the playable artwork. The processor owns playback while the editor observes and edits it. Projects retain the kit and routing. Factory and user presets travel between kits as patterns.

The five [clarifications](spec.md#clarifications) govern the design. Distribute under GPL v3 or later with corresponding source. Accept files through 30 seconds inclusive. Silence a changed reference until accepted or relinked. Resolve coincident changes in descending priority of host automation, mapped MIDI and preset. At full swing divide each eighth 2:1 and keep the intervening steps at the midpoints.

## Technical Context

| Area | Planned choice |
|---|---|
| Language and build | C++20, CMake 3.25+, CTest, Python 3.11+ for full-build preparation. Apple Clang and MSVC. |
| Dependencies | Pinned Grids resources and reference arithmetic, native Steinberg VST3 SDK with VSTGUI, private FFmpeg 8.1.4 libraries and nlohmann/json 3.12.0. [Research and provenance](research.md) records the selections. |
| Storage | Versioned UTF-8 component state, external sample files identified by SHA-256, compiled factory bank and atomic per-user preset files. No embedded kit or online services. |
| Testing | DAW-free core and reference traces, SDK module harness, guarded callback tests, media and state fixtures, focused host journeys and visual review. |
| Target platform | Initial native validation on Apple silicon macOS with installed OpenStudio and Windows x64 on Zeus with one compatible VST3 host. These are validation targets, with no claim of wider OS or architecture coverage. |
| Project type | One offline instrument with a stereo bus, optional MIDI routing and a scalable editor. |
| Performance goals | No added scheduling latency. Identical event positions for equivalent input at different block sizes. Finish callback work inside the host buffer duration. Measure 7,500 calls at 48 kHz/64 frames with zero overruns per the [callback budget](contracts/host.md#callback-budget). Keep editor refresh independent at 30 Hz. |
| Constraints | Bounded callback, no blocking, allocation, reclamation, synchronous logging, I/O or UI dependency. Fail safely on invalid input, untrusted files and event refusal. |
| Scale | 25 nodes, 32 Map steps, three lengths from 1–32, six slots in three pairs, up to six active sends, one local preview and seven initial presets. No standalone player, sample editing, bundled kit or separate audio buses. |

## Constitution Check

Reviewed against [constitution v1.0.0](../../.specify/memory/constitution.md). Both columns assess the design. Runtime evidence belongs to implementation.

| Principle | Before research | After design and smallest relevant check |
|---|---|---|
| I. Test first | Pass. Define expected behavior before each code change. | Pass. First prove a focused failure, implement minimally, refactor green and retain the case. Record a failing host or listening example first only when automation is impossible. |
| II. Predictable timing | Pass. Host time and fixed seed determine both layers. | Pass. Compare duplicate edits and timestamped preset switches across 1/64/257-frame blocks. Check partial-cycle loop and bypass entry, then the eight-bar timeline and exact [rhythm traces](contracts/rhythm.md). |
| III. Real-time safety | Pass. Isolate media, storage and drawing from rendering. | Pass. [Host contract](contracts/host.md) bounds work and reserves releases. Block the worker, close the view and refuse a note-off. Guard the callback and check the normal release deadline and first writable retry after refusal. |
| IV. Cross-platform compatibility | Pass. One core and versioned portable state. | Pass. [Storage contract](contracts/storage.md) and fixed parameter IDs support fixture exchange. Reopen the other platform’s state, reject a damaged copy without mutation and retain backward fixtures. |
| V. Proportionate validation | Pass. Local tests require neither a host nor a second machine. | Pass. [Quickstart](quickstart.md) separates core, targeted integration and first-use acceptance from routine same-revision release checks. No exhaustive matrix or extended stress gate. |

No exceptions are required. Missing platform checks keep a build in preview. Before importing upstream material verify listed licenses and retain notices. Before distributing builds pair binaries with the matching source, scripts, license texts and third-party notices.

## Project Structure

### Documentation for this feature

| Path under `specs/001-lattice-drum-rack/` | Purpose |
|---|---|
| [spec.md](spec.md) | Product behavior and agreed decisions |
| [plan.md](plan.md) | Architecture, gates and delivery sequence |
| [research.md](research.md) | Phase 0 choices, sources, alternatives and evidence |
| [data-model.md](data-model.md) | Phase 1 values, ownership and lifecycle |
| [contracts/rhythm.md](contracts/rhythm.md) | Grid math, reference vectors and preset bank |
| [contracts/host.md](contracts/host.md) | Host buses, parameter IDs, priority, timing and recovery |
| [contracts/storage.md](contracts/storage.md) | Media acceptance, state, relink and preset transactions |
| [contracts/editor.md](contracts/editor.md) | Interaction, artwork and feedback |
| [quickstart.md](quickstart.md) | Validation commands and release evidence |

`tasks.md` belongs to the subsequent task-generation workflow.

### Planned source tree at repository root

```text
CMakeLists.txt
LICENSE
THIRD_PARTY_NOTICES.md
cmake/inputs.json
resources/
├── grids/                 # Attributed generated tables and provenance
└── presets/               # Seven pattern-only entries and descriptions
src/
├── core/                  # Pattern values, time, reference math and events
├── engine/                # Playback voices, releases, snapshots and handoff
├── media/                 # Probe, decode, identity and worker
├── state/                 # Versioned envelopes, migrations and library
├── vst3/                  # Factory, processor, controller and parameter IDs
└── editor/                # Layout, gestures, rack, routing and original weave
tests/
├── core/                  # Portable event, mixer and recovery tests
├── fixtures/              # Reference traces, portable state and audio cases
└── integration/           # Host, worker, import and storage boundaries
tools/
├── prepare.py             # Verify locked dependencies and build codecs
├── reference/             # Extraction and independent fixture generation
└── host/                  # SDK test host and callback instrumentation
```

**Structure decision** — Build core and engine against values and prepared buffers only. Link SDK, editor, media and storage adapters in the full target. The worker produces immutable sample handles. A coordinator serializes control-side changes. The processor timestamps accepted preset requests and publishes [committed project snapshots](data-model.md#publication-and-recall) independently of editor counters. Verify a save after an acknowledged edit with older readers occupied. An SDK host can exercise the same packaged binary without a commercial DAW. Keep generated build products separate from source and release fixtures.

## Delivery sequence and acceptance

| Order | Scope | Evidence before expanding |
|---|---|---|
| Foundation | License and inputs, portable tests, reference adapter, timing and end-to-end host probe. FR-001–007 | Compare six event masks including silence. Confirm proxy CC routing, segmented time, event refusal and stopped callbacks early. |
| P1 · Own kit and external instrument | Stories 1 and 2, FR-008–013. Complete the minimal rack, including media identity and independent outputs. | SC-001/002/004/010. All six Init slots work. A bad drop leaves the current sample. Disabling a route releases its old note. |
| P1 · Reusable grooves | Story 5, FR-021–024. Build shared state validation first, then ship factory and user pattern recall. | SC-008/009. Browse all seven offline, change kits, cancel overwrite, then reopen the original performance. |
| P2 · Performance and artwork | Story 3, FR-004–007, FR-014–016, FR-019–020. Complete control editing, mesh feedback and scale behavior. | SC-003/006/007. Replay automation and check grayscale tracing, first-use ratings and visual family resemblance. |
| P2 · Recall and recovery | Story 4, FR-013, FR-017–018. Exercise cross-system restore, failures, missing audio and changed identity. | SC-003/005. Compare traces across blocks with the editor closed, relink and verify unchanged assignments. |

Each increment includes the state, controls and tests needed for its independent journey. Use the Mac for routine validation. Reserve Zeus for Windows-specific builds and checks. Treat host support for MIDI delivery, stopped processing and musical context as observable integration boundaries. Document missing evidence instead of inferring it from a successful scan.
