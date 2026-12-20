# VST3 host and real-time contract

FR-001, FR-006–013, FR-016–018, FR-023 · [Data model](../data-model.md) · [Timing](rhythm.md)

## Identity and buses

Register Lattice as an Instrument / Drum VST3. Allocate unique fixed processor and controller class IDs once before the first saved fixture, check them into a shared manifest and test them on both platforms. Never generate IDs per build. No audio input, one stereo output, one 16-channel event input for controllers and one 16-channel note output. No incoming note trigger behavior. Process float32 and float64 host buffers with zero reported lookahead. Render offline from the same scheduler. Exercise 44.1/48/96 kHz and variable callback lengths, including a one-frame split.

| Public parameter ID (decimal) | Automation label | Host value |
|---|---|---|
| 1 | Bypass | Off / On, VST bypass flag |
| 10 | Rhythm mode | Map / Euclidean |
| 11, 12 | Map X, Map Y | 0–100% |
| 13, 14 | Variation, Variation amount | Randomness / Swing, 0–100% |
| 20–22 | Map Kick, Snare, Hat density | 0–100% |
| 30–32 | Euclidean Kick, Snare, Hat density | 0–100% |
| 40–42 | Kick, Snare, Hat length | 1–32 steps |
| 51–56 | Slot 1–6 level | 0–100% |
| 61–66 | Slot 1–6 mute | Off / On |

Expand each label with the part or slot name. Normalize continuous controls linearly. For N discrete choices select floor(u × (N − 1) + 0.5). Expose all listed controls to host automation. Seed is pattern metadata, with a repeatable saved value. Offer MIDI assignment for each public control except bypass. Output, routing, sample actions and preset I/O use explicit validated commands. Keep IDs reserved across upgrades.

## Controller and processor exchange

Keep the media worker and authoritative performance on the processor side. Use VST3 IConnectionPoint messages on the UI thread for non-parameter commands, acknowledgements and snapshot requests. Include a protocol version, request ID and performance generation. Send values and local references without process pointers. A controller timer polls for the latest committed snapshot, errors and cumulative counters while the view is open. Reject stale replies. Reopening requests a full snapshot. Closing the view stops polling only. Test with a forwarding connection that copies messages and delays replies. Never call the connection from process or a decoder worker.

For preset selection distinguish the UI request from processor acceptance and the audible switch. Stamp each validated selection with its request ID and effective frame on a monotonic processed-frame timeline that continues across seeks and wraps. For untimed UI input the processor assigns the first unrendered frame of the call that admits the command. A click alone has no sample timestamp. Acknowledge the assigned frame through the control-side snapshot. For timestamped replay, queue commands ahead of time and preserve the supplied frame inside the block. Never backdate a late command. Report it as late and use the first unrendered frame. Make each selection eligible for supersession and the [incoming grid rules](rhythm.md#changes-and-comparisons) only when its effective frame arrives. Report the actual commit frame separately. While stopped, commit immediately through the stopped or inactive path. Do not persist frame stamps.

## Input and edit order

- Controller gestures use beginEdit, performEdit and endEdit. Expose separate writable, non-automatable MIDI input parameters at 1000 + target ID with musical labels. Do not set the SDK hidden flag because it implies read-only. Map via IMidiMapping on bus 0, converting displayed channels from one-based to zero-based. Notify the host with kMidiCCAssignmentChanged on change, clear and restore. Ignore unassigned proxies, invalid values and malformed events.
- Normalize CC values by 127. Keep CC changes discrete in time. For public continuous curves follow VST3 linear interpolation from the previous transmitted sample at offset −1 and between successive points. Apply switches and stepped controls at their supplied offsets. Retain a distinct public automation history across intervening MIDI changes. An empty queue makes no new edit. Resolve duplicate offsets before interpolation or discrete application.
- Accept up to eight raw points per source ID at each sample offset in queue order. The last valid point wins. Ignore invalid values and diagnose them. If more than eight points share an offset, discard that offset alone, report an input-limit diagnostic distinct from output refusal and continue with later offsets. Never let unused capacity at another offset change the result. For a zero-frame flush allow the same limit at offset zero for controls only.
- At a sample first handle transport and safety gates, then incoming preset, then mapped CC, then public host changes, then decide hits. Apply overrides per target. Host gestures delivered on the public ID have the same priority as automation. Update both display and saved values without injecting a second gesture. Notify the host of non-parameter state changes and refresh preset values on the control thread without echoing a new automation pass.
- Test a preset setting all densities to 50%, MIDI kick and hat to 100%, and automation hat to 0% at the same sample. Expect 100/50/0. If a host merges sources into one public ID or ignores mappings, report the host limitation. Verify provenance separately in the module harness.

## Transport

Request transport state, project musical position, tempo, cycle range and continuous time when available. Require valid finite quarter-note position, positive finite rate and tempo. With an active loop require a valid increasing range. Ignore meter for phase. Zero-frame flushes can update controls and release intent but never advance the clock or start notes.

1. Compare the reported start with the predicted position using project samples and musical time. Keep one anchor through contiguous constant-tempo spans. Re-anchor at reported tempo changes, discontinuities and wraps. Preserve fractional time across block boundaries. No accumulated integer step durations.
2. Intersect the [musical grid](rhythm.md) with half-open playback intervals. Convert each absolute boundary to the first sample at or after it, snapping roundoff within 10⁻⁷ sample of an integer. Carry an event rounded to the block end to the next contiguous block. Use a stable step identity to prevent duplicates. Split at active loop ends even inside a callback. Exclude the end beat and emit the loop start once per pass. Drop queued events belonging to a discarded passage.
3. Stop, bypass, invalid timing, jumps and wraps clear generated voices and order releases before new notes. Stop cancels existing voices once, allowing a subsequent explicit audition while stopped. Bypass suppresses all sound including audition. Resume at the current valid position without catch-up. Process reported tempo changes without resetting phase.
4. Bound work by the prepared frame count, fixed control set and event budget. Reject non-finite or overflowing time math and impossible grids or loops shorter than one sample as invalid timing. For an oversized block, process bounded slices within the declared host limits when possible. Reject an invalid buffer description, silence safely and request releases. A host provides only one context per call. For exact replay it must describe the same timeline, splitting at otherwise unreported changes. Test the core with explicit segments and the adapter with equivalent calls.

## Output and recovery

| Output | Sequenced samples | Enabled sends | Path flashes |
|---|---|---|---|
| Audio only | Yes | No | Yes |
| MIDI only | No | Yes | Yes |
| Both | Yes | Yes | Yes |

Missing, empty and muted samples never gate MIDI. Audio disable or mute ends affected audio without a delayed restart. Disabling MIDI or changing an enabled route ends the old note on its original address before adopting the new destination. Validate destination edits and send enablement as transactions. A duplicate leaves both assignments and active voices untouched. A velocity change applies to the next hit.

At each timestamp send outstanding and due note-offs before any starts, then starts in slot order, all with block-relative sample offsets. Use note number, unique active note ID, original channel, velocity divided by 127 and the slot’s musical instant. Schedule release by ⅛ quarter after onset or sooner at retrigger, interruption or route change. Submit at that deadline when writable. Refusal retains the obligation described below. Track due beats through tempo changes. Emit each accepted note-off once. Test simultaneous six-slot starts and same-sample off/on.

Treat addEvent failure or a missing event list as backpressure. Mark notes sounding only on successful submission. Prioritize releases, suppress starts while releases remain blocked, never retry missed starts, retain at most six release obligations and retry at the first writable opportunity. Indicate overflow separately from invalid timing. Keep local audio and rhythm running. If the host stops calling the processor, it controls downstream cleanup. Preserve pending releases for the next writable call and verify actual stop behavior in a routing-capable host.

## Callback budget

Preallocate during preparation. Stream ordered points with fixed cursors, at most one queue per known ID and one effective point per parameter per frame. Bound queue discovery by the declared parameter set. Enforce the [per-offset limit](#input-and-edit-order) independently of block length. For ordered queues, read up to eight points and one lookahead per occupied offset. On overflow, find the first later offset by indexed binary search over the remaining signed 32-bit point count (at most 31 probes). Abort a malformed queue on a failed read, impossible offset or observed reversal and report a diagnostic. Never scan an unbounded duplicate run. Consume a bounded snapshot of command heads once per block. Keep release obligations separate from general queues. Control-side backpressure delays or rejects an edit visibly before acceptance. Droppable telemetry uses counters and the latest snapshot.

Guard process paths including flush, full queues, restore handoff and teardown boundaries against heap operations, destruction, locks, synchronous logging, I/O or editor waits. Require lock-free atomics on targets. Exercise a blocked worker and closed view. Keep these instrumented checks separate from the timed run.

For the focused FR-016 check, use the staged Release module on the Mac in a paced real-time harness at 48 kHz, float32, 64 frames, 120 BPM. Start at song zero in Euclidean mode with all lengths 1, densities 100%, both outputs, all sends enabled, a writable receiver and six 30-second stereo sources prepared at 96 kHz. Start one preview at playback start. Keep the editor polling while a replacement worker is stalled.

Warm up for 750 calls, then measure 7,500 consecutive calls (10 seconds). Expect all six slots every 6,000 frames from the first measured frame, for 480 starts and 480 matching releases in the measured interval. Time process entry to return with a monotonic clock, using preallocated measurement storage and no guard hooks. Exclude pacing waits. Record the revision, machine, OS, settings, call count, maximum duration and count over 64/48,000 seconds (about 1.333 ms).

Pass requires all measured calls within budget and the expected event trace. Any overrun requires a same-settings empty-rack control without preview and investigation. Record both traces. A control miss leaves timing inconclusive. A loaded-only miss fails the check. Neither result counts as a pass. Retain the original evidence and repeat after diagnosis. This targeted feature check supplements the normal host journey.
