# Lattice data model

[Project and preset formats](contracts/storage.md) · [Host parameters](contracts/host.md) · [Rhythm](contracts/rhythm.md)

## Persistent values

One performance owns one pattern, exactly six ordered slots and one mapping set. Each preset owns a separate pattern value. Arrays use kick, snare, hat order or ascending slot order. All normalized values are finite in [0,1]. IDs express musical roles and never depend on filenames, editor order or locale.

| Entity | Fields and invariants |
|---|---|
| Pattern | `mode` = map or euclidean, `map`, `euclidean`, `seed` unsigned 64-bit. Init selects Map with seed 42. Both modes survive switching. |
| Map settings | `x`, `y`, `density[3]`, `variation` = randomness or swing, `amount`. Init has half coordinates and densities, randomness at zero. |
| Euclidean settings | `length[3]` integers 1–32, `density[3]`. Init uses 16 steps and half density throughout. |
| Part | Derived immutable index 0–2. Main slot = index + 1, companion = index + 4. Companion means accent in Map and cycle start in Euclidean. |
| Slot | `id` 1–6, `sample` optional SampleRef, `level` normalized linear gain (default 0.5), `mute` boolean (false), `send`. Clearing removes the reference only. |
| SampleRef | `name` original basename, `path` local filesystem path and `sha256` of accepted file bytes, including metadata. A missing or changed file retains this reference. No audio bytes are stored. |
| Send | `enabled` boolean (true), `channel` 1–16, `note` 0–127, `velocity` 1–127, all numbers integral. Defaults channel 10, notes 36/38/42/35/39/46, velocity 100. Enabled (channel,note) pairs must be unique even with global MIDI off. |
| Assignment | `target` public parameter ID, `channel` 1–16, `cc` 0–119. One entry per target and per (channel,cc). Replace only after an explicit reassignment, reject collisions and allow clear. Start empty. |
| Performance | `pattern`, `slots[6]`, `output` = audio, midi or both (default audio), `assignments`, `bypass` (false), optional `origin`. Empty sample references at first launch. |
| Origin | `bank` = factory or user, `name` and `baseline` pattern as last loaded or saved. Start at Factory / Init. Compare current pattern against baseline for the edited marker. Rack changes do not mark a groove edited. |
| Preset | Trimmed nonempty `name` and `pattern`. Built-in entries also have an immutable `description`. Factory and User are distinct namespaces. User entries never carry origin, assignments or a kit. |

## Runtime ownership

| Owner | State and transitions |
|---|---|
| Processor | Prepared → stopped ↔ playing. Bypass, invalid timing or discontinuity ends generated voices and requests releases. Valid resumption derives phase at the destination. Never persist cursors, pending releases, audition or telemetry. |
| Scheduler | Absolute song anchor, tempo, next boundary, cycle index, amount latched at cycle start or [entry](contracts/rhythm.md#map), pending pattern with effective request frame and last consumed step IDs. Event = frame offset, slot and musical position. At most six starts per step. |
| Sample worker | One active load and latest pending intent per slot. Tag results with instance, performance generation and slot generation. Clear, replacement, restore and teardown invalidate stale work. Worker owns file handles, decoded buffers and reclamation. |
| Playback | One current voice per slot with immutable sample handle, fractional source position and short bounded retrigger ramp. One separate local audition voice. Each slot has at most one active MIDI note or outstanding release, storing original address, note ID and due beat. |
| Editor | Selected part, drag target, error text, preset dialog, sizes and visual decay. Read latest values plus cumulative counters for each generated path and actual slot onset. Opening a view takes a fresh baseline. |

### Sample lifecycle

- Empty or Ready → Loading. Keep the accepted assignment playable during replacement. Successful decode → Ready before the first following hit. An old voice may finish on its original buffer. Failure → error beside the prior assignment, which remains usable. Clearing stops local playback and preserves MIDI.
- Valid project recall resolves each retained reference independently. Absent → Missing. Different bytes → Changed. Identical playable bytes → Ready. Unreadable or invalid media → error with retained reference. Missing, unapproved and unreadable slots emit no sample audio. The rest of the performance plays.
- Relink checks the selected file against the accepted identity. Matching contents at a new location update that slot’s path. A mismatch requires Accept change or Relink original. Revalidate contents on confirmation. Failure, cancellation or a stale result never authorizes a substitution. A deliberate fresh drop is an explicit replacement.
- Only the worker destroys sample data. Preallocate handle slots for six assignments, six retained voices, audition, a staged kit and decode scratch. Reclaim retired handles after the last audio acknowledgement. Coalesce or defer additional work off-thread when full. Never recycle a referenced buffer.

### Publication and recall

The non-real-time coordinator owns validated immutable descriptions. Exchange small generation-tagged commands and handles with the processor via fixed-capacity single-producer/single-consumer queues. Serialize producers off-thread. Keep editor telemetry independent of project saves. A busy editor may retain its previous display. A save must read the latest committed performance.

Use a dedicated preallocated three-slot exchange for project saves with one publisher and one serialized save reader. One slot may be pinned for reading, one holds the latest publication and one remains available to the writer. Publish a complete performance with a monotonically increasing commit sequence before acknowledging an edit. Include both modes, effective automation values and stable handles to matching immutable metadata. Keep the sequence separate from the restore generation used to invalidate sample work. Retain referenced metadata until readers release it. Swap slot ownership atomically without waiting, allocating or reclaiming on the audio thread.

Serialize save readers off the audio thread. At save entry capture the published sequence as a lower bound. Atomically acquire the latest complete slot at or above that sequence, copy its values and retain matching metadata before releasing it. A racing commit may be included in full. Never mix sequences or fall back to an older editor snapshot. The inactive publisher follows the same rules under exclusive lifecycle ownership. Saving needs no further process call or open view. Pending confirmations and uncommitted loads do not replace the accepted state. Keep sequence numbers and slot ownership out of the wire format.

Prepare a valid restore off the audio thread, including file checks before first render on normal session reopen. Stage even a partially missing kit as one generation, then commit at a safe boundary. When processing is inactive install through the inactive lifecycle path. A bad envelope changes nothing. A valid restore cancels stale work, releases previous notes and resets voice and display state. A preset changes only the pattern and origin at the [specified boundary](contracts/rhythm.md).
