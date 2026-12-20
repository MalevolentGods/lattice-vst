# Lattice 0.1.0 preview review

**Keep in preview.** The build inputs match across both systems at `36ecb7cfba1bb8cd`. The musician review still lacks a measured kit time and full visual acceptance. OpenStudio's empty-rack qualification reports silence. Windows evidence covers the SDK host. A complete Windows DAW session remains unverified.

| Routine journey | [Mac](macos.md) | [Windows](windows.md) |
|---|---|---|
| Build and core | Release, 13/13 core, 30/30 full | Release, 13/13 core, 30/30 full |
| Insert and play | OpenStudio 0.1.09 loaded kit | Native SDK module and receiver |
| Map, density, loop, stop and restart | Interactive edits, loop enabled, stop and restart, SDK loop boundaries | SDK replay with native view, explicit bounds and receiver |
| Save, reopen and play closed | Recovered OpenStudio song, audible with view closed | Component streams in fresh SDK instances, closed-view audio |

No reproducible plug-in crash, hang, session loss, stuck note or timing regression was found in the final checks. Any such regression blocks stable release. The earlier host startup stall with a synthetic project is documented in [recovery](recall.md). The [callback trial](callback.md) passed with zero overruns. It covers a single workload. MIDI output delivery and physical controller behavior in end-user DAWs remain host-dependent.

## Success criteria

| Criterion | Outcome | Evidence |
|---|---|---|
| SC-001 | Open | The musician made grooves quickly. No measured unaided six-slot, map and isolation time was reported. [Review](visual-review.md) |
| SC-002 | Passed | 672 Map rows and 105 Euclidean steps from the independent oracle. [Foundation](foundation.md) |
| SC-003 | Passed in the harness | 444 events matched across native-view and closed replay, with swing, timeline and release cases checked separately. [Editor](editor.md) |
| SC-004 | Passed with SDK receiver | 23 Init starts, audio and sends, cleared rack, original-address releases and refused delivery. [Routing](routing.md) |
| SC-005 | Passed in platform tests | Two-way performance exchange, moved and changed media, invalid restore and retained assignments. Interactive recovery on Mac. [Recall](recall.md) |
| SC-006 | Partial | Readability 5/5 after the MIDI menu change. Grayscale tracing, accent and point confirmed. No separate appeal rating or unprompted description of interwoven networks. [Review](visual-review.md) |
| SC-007 | Supported by reviewer | Identified B by the mapping graphic with names covered and confirmed the grouped idle and playing comparisons. [Review](visual-review.md) |
| SC-008 | Passed | Seven distinct eight-bar patterns, empty and full rack, retained kit, mix and routing. [Presets](presets.md) |
| SC-009 | Passed | Canceled overwrite and reopened the variation on a different kit with 329 matching events. [Presets](presets.md) |
| SC-010 | Passed on both platforms | 12 media cases auditioned and reopened per platform, pitch, duration and failure tests. [Mac](macos.md) and [Windows](windows.md) |

Only the local Mac preview was packaged. The [distribution review](../../../THIRD_PARTY_NOTICES.md#local-preview-review-2026-12-19) records the open AAC rights question. Keep the archives together and private. No publication, system installation or stable release is implied.
