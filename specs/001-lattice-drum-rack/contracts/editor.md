# Editor and interaction contract

FR-006, FR-008–009, FR-011–012, FR-014–016, FR-018–024 · [Rack states](../data-model.md)

## Layout and visual identity

Start at 1080 × 760 logical units. Offer 100%, 125% and 150% with host size negotiation and display scaling. Keep the last accepted scale if a host declines. Scale vector geometry and hit targets together. Test the three sizes for overlap, clipping, drop accuracy and simultaneous activity. Keep value text at least 13 logical units and interactive targets at least 28 × 28. Provide keyboard focus, named controls, numeric entry and visible focus feedback.

- **Header** — Fine-line interwoven mesh emblem, bold LATTICE, spaced subtitle “RHYTHM SEQUENCER”, Preset with active name and edited mark, audio/MIDI/both selection, bypass and scale. No network or animation needed to identify the instrument.
- **Map** — Deep navy ground, slightly lighter rounded panels with subtle outlines, slim heading bars, pale text and muted secondary labels. Use dark rotary dials with ticks, value arcs and pointers. Selected rounded buttons use mint with dark text. Gold marks common timing, playhead and shared details. Show the cycle position and numeric values throughout playback.
- **Performance** — Drag the point for Map X/Y. Provide independent axis controls and percentage readouts. Display the active variation type and amount. Euclidean replaces the point controls with three length dials, current step and cycle rings. Preserve both sets of settings. Label density, step counts, modes and host transport in musical terms.
- **Rack** — Three columns aligned to the density controls, six permanent file targets. First row Main, second row Accent or Cycle start. Keep filename, status, audition, clear, gain and mute accessible at every scale. The MIDI settings menu groups send, channel, note and velocity for all six slots. Provide full filenames on focus or hover. A small activity light by each filename shows real sample starts independently of the event path.

| Part | Color | Grayscale cue | Branch endings |
|---|---|---|---|
| Kick | Coral #FFA28F | Solid, circles | 1 and 4 |
| Snare | Mint #6FDFC6 | Long dashes, squares | 2 and 5 |
| Hat | Violet #BF9CF8 | Dots, triangles | 3 and 6 |

Build three original mesh networks over the map. Alternate interrupted underpasses and continuous overpasses at crossings. Split each mesh into two labeled branches with distinct main and companion endpoints. Keep their lines quiet at rest. Selection brightens both branches without concealing other parts or editing rhythm. Selecting a strand and dragging the map point must have separate hit regions. Preserve visible pathways in Euclidean mode.

Increment per-branch counters even for silent events. Briefly brighten the matching branch for each hit and reinforce the pulse on repeated hits. Poll cumulative counts and the latest position independently of audio processing. Coalesce screen frames while preserving simultaneous branch activity. Audition lights the local slot only. Editor close, resize or reopen never resets playback, mappings or workers.

## Actions and feedback

| Action | Visible result |
|---|---|
| Hover, drop or replace | Outline only the target, show Loading, then Ready and filename. For multiple, damaged, oversized or unsupported files, show the reason, 30-second limit and MP3/WAV/FLAC/AAC beside that slot. Preserve accepted audio. |
| Recover | Missing shows the filename and Relink. Changed offers Accept change or Relink original. Show errors beside the affected slot without blocking other controls. |
| Edit routing | Explain how to enable MIDI, route the plug-in output to another instrument in a compatible host and monitor the receiver. Show an actionable duplicate warning, leave both routes intact. Distinguish timing unavailable and output overflow. |
| Map controller | Open a control’s assignment menu, choose channel and CC, view the assignment, edit or clear it. Reject conflicts with the existing target named. Show that host mapping support is required. |
| Browse | Header Preset → Factory / User / Save preset. Show factory descriptions, pending changes and the committed selection. With an empty kit, show “Drop samples or enable MIDI” alongside active paths. Never request factory audio. |
| Save | Ask for a valid name, offer Replace or Cancel on collision, show failures inline and retain the old entry. A saved or recalled baseline clears the edited mark. A pattern change sets it and reverting clears it. |

For acceptance, use the [first-use, grayscale and side-by-side checks](../quickstart.md) before describing the artwork to the reviewer.
