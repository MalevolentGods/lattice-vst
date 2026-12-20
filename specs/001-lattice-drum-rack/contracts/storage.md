# Sample, project and preset contract

FR-009–010, FR-017–018, FR-021–024 · [Field definitions and states](../data-model.md)

## Local media

Accept exactly one regular local file per drop target. Read once into a worker-owned, seekable snapshot with bounded memory, using local temporary storage for larger inputs. Reject remote URLs, nested references, protected content, invalid streams and unsupported channel counts. Probe bytes, container and codec together. An extension is a hint only. Allow artwork or tags, select a single mono or stereo audio stream and reject video programs.

| Format | Required positive fixtures on each system |
|---|---|
| WAV | PCM integer and floating-point WAVE |
| FLAC | Native lossless FLAC |
| MP3 | MPEG layer III, including a variable-rate example |

Reject AAC in ADTS and M4A, ALAC in M4A and unsupported audio renamed to a supported extension. On restore, retain the original reference for an unsupported sample, mark its slot Error and keep it silent. Preserve the other slots and MIDI routes.

Use strict decode errors, checked sizes, a valid stable source rate and finite samples. Count output frames per channel after applying signaled encoder delay and end padding once. Drain the decoder. Reject if frame count exceeds 30 × source rate before conversion, with no truncation. For streams without trimming information the entire decoded stream counts. Reject empty data. At 48 kHz test exactly 1,440,000 frames and one frame more. Preserve the previous sample through any failed drop.

Prepare immutable planar float audio off-thread at the original rate up to 96 kHz. Band-limit and convert higher source rates to 96 kHz on the worker after the duration check. Six full-length stereo buffers at that ceiling occupy 138,240,000 bytes, excluding retained voices, replacement staging and decoder workspace. Bound pending jobs and reclaim superseded buffers as described in the model. Exercise the memory high point with a full rack and replacement.

Advance by prepared rate / current host rate using bounded fractional interpolation and a precomputed low-pass interpolation table for downsampling. Duplicate mono to stereo and preserve stereo channels. Sum simultaneous slots in floating point with per-slot gain. Retrigger starts at frame zero at the event offset, with a short fixed de-click ramp from the previous output and no second sustained voice. A swap preserves the old tail only until completion or retrigger. A local audition starts a single isolated preview at slot level, bypasses sequenced mute and routing, respects bypass, and never emits notes or changes phase. A stopped host must continue calling process for preview audio.

## Wire formats

Version 1 uses compact UTF-8 JSON without a BOM. Field names and types come from the [model](../data-model.md). Encode seeds as 16 lowercase hexadecimal digits and SHA-256 as 64. Preserve round-trip numeric precision. Booleans are JSON booleans. Use null for absent sample or origin. Use UTF-8 path strings preserving native spelling. Treat a path from another OS as unresolved when inaccessible and show the stored basename.

| Boundary | Envelope and size |
|---|---|
| VST3 component state | `kind` = `lattice.project`, `version` = 1, `performance`. One document in the host stream, up to 2 MiB. Controller consumes this same state for display. |
| User preset | `kind` = `lattice.preset`, `version` = 1, `name`, `pattern`. One `.lattice.json` file up to 64 KiB. |
| Factory resource | The same preset value plus a compiled description outside the user envelope. Read-only offline bank. |

Strictly reject duplicate keys, missing or unknown fields, ill-typed values, out-of-range numbers, invalid UTF-8, embedded NULs, duplicate enabled destinations, invalid mappings, nesting over 16 levels and truncated or trailing data. Validate size before allocation. Read and write complete streams even across short transfers. A failed state parse never clears valid settings. A valid state with unavailable media retains those assignments for recovery. Reject newer unsupported versions with a visible reason. Keep immutable v1 fixtures and a reader per released schema as versions evolve. Test migrations before retiring writers.

### Project save

Acquire a coherent performance using the [publication protocol](../data-model.md#publication-and-recall) before encoding. Test a pinned older save and an occupied editor reader during two newer commits. Start another save after the second acknowledgement, stop processing and release the first reader. The second save must contain the latest pattern, automation and matching sample reference without another callback. The first save must remain coherent. Repeat while inactive and with the view closed.

### Project recall

Compute SHA-256 over the same complete bytes used for decoding. A valid file with a different digest at the stored location is Changed even if name and duration match. Preserve the accepted reference across saves until explicit acceptance. Relink by name and verify bytes, allowing a moved identical file without an extra prompt. Confirm any different replacement before updating that one reference. Recheck the candidate at acceptance to prevent a second unnoticed change. A rejected candidate leaves the previous state intact. No automatic folder-wide matching or file uploads.

### User library

Use `~/Library/Application Support/Lattice/Presets` on macOS and `%APPDATA%\Lattice\Presets` on Windows. Resolve these with platform user-directory APIs. Trim names, reject blank names and control characters. Limit to 120 UTF-8 bytes. Compare trimmed names by exact UTF-8 bytes within User. Use the hexadecimal SHA-256 of the name as filename stem to keep paths independent of user input. Check that the stored name matches before replacement.

Save the current pattern by value. Under an off-thread library lock, compare the destination revision with the one shown for confirmation. If changed, ask again. Write and verify a sibling temporary file, flush and atomically install it using native replace or no-overwrite semantics. Keep the original on cancellation or failure. Update the index and baseline only after success. Refresh the bank on opening the menu. Invalid entries show a recovery message. A valid recall changes only pattern and origin. Compare the project against its saved baseline even if the library was edited, removed or is offline.
