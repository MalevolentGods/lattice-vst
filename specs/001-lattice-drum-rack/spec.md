# Feature Specification: Lattice Drum Rack

**Feature Branch** `main`\
**Created** 2026-12-19\
**Status** Draft\
**Input** Create Lattice, a VST successor to Grids. Let musicians explore a rhythm map, drop WAV, FLAC or MP3 sounds onto six sample slots and drive other instruments over MIDI. Include a range of factory grooves and let musicians save their own presets without embedding audio. Translate the hardware controls into musical controls. Give Lattice the shared visual style of Cumulus and Marbls, with interwoven mesh artwork of its own.

## Clarifications

### Session 2026-12-19

- Q: How should Lattice handle licensing if it ships with the original Grids rhythm map? → A: Release Lattice under GPL v3 or later and provide corresponding source with builds.
- Q: What should happen when a musician drops a long recording onto a drum slot? → A: Accept up to 30 seconds per slot. Reject longer files, explain the limit and keep the previous sound.
- Q: When a project reopens and a different sound now occupies the saved file path, what should Lattice play? → A: Flag changed file contents and silence only that slot’s audio until the musician accepts the change or relinks the original. Keep MIDI working.
- Q: When a preset, a MIDI controller and recorded host automation change the same rhythm control at the same instant, which value should win? → A: Host automation wins over live MIDI, and live MIDI wins over the preset. Resolve each control separately.
- Q: How should swing move the finer thirty-second notes between the sixteenth-note beats in Map mode? → A: Keep each intervening thirty-second at the midpoint of its sixteenth. At full swing, the two sixteenths in each eighth note have a 2:1 duration ratio.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Find a groove with my own sounds (Priority: P1)

A producer drops a kick, snare and closed hat onto the first row, then layers a clap under the snare. They start the song and drag a point across the map until they like the groove. They thin out the hats while the kick keeps playing.

**Why this priority** A musician should be able to make a beat from their own kit without programming steps or routing another instrument.

**Independent Test** In a blank project with MIDI output off, load six distinct short sounds. Play the starting groove, move around the map and listen to each part in isolation by turning down the other two densities.

**Acceptance Scenarios**

1. **Given** a fresh instance, **When** the producer drops one sound onto each slot and starts playback, **Then** each slot shows its filename and plays at least once in the first complete pattern.
2. **Given** a clap in slot 5 and a snare in slot 2, **When** the snare pattern includes ordinary and accented hits, **Then** ordinary hits play just the snare and accents start both sounds together.
3. **Given** a fixed map position with variation off, **When** the producer takes hat density to zero and restores it, **Then** both hat layers disappear and return while kick and snare retain their timing.
4. **Given** a playing kit, **When** the producer replaces a sound, then tries a damaged file, **Then** the valid replacement plays on subsequent hits, the damaged file is identified and the groove continues with the valid kit.
5. **Given** stopped transport and both outputs enabled, **When** the producer auditions a loaded slot, **Then** only that sound plays once, the pattern stays put and the receiving instrument remains silent.
6. **Given** a kit containing WAV, FLAC and MP3 files, **When** the producer auditions each sound, plays the pattern and reopens the project with the files available, **Then** all three formats play at their original pitch and retain their slot assignments.

---

### User Story 2 - Drive another instrument (Priority: P1)

A musician routes Lattice to a drum machine through the host. They can leave the rack empty, double the external kit with samples, or send only the accents to another instrument.

**Why this priority** MIDI makes the rhythm generator useful with an existing setup, even before the musician loads a sample.

**Independent Test** With all six slots empty, route Lattice to a receiving instrument or record its notes in the host. Compare the recorded notes to the six indicated events, then disable five sends.

**Acceptance Scenarios**

1. **Given** MIDI output enabled and six distinct destinations, **When** the starting pattern plays, **Then** all six destinations receive their corresponding events, including simultaneous main and accent notes.
2. **Given** a loaded kit, **When** the musician enables only the snare accent send, **Then** the receiving device plays only those accents and the full local kit continues unchanged.
3. **Given** both outputs active, **When** the musician switches to MIDI only and then audio only, **Then** the pattern stays in phase, the disabled output falls silent and no note remains held.
4. **Given** a host without plug-in MIDI routing, **When** the musician plays a loaded kit, **Then** audio and pattern editing still work and routing help explains the host dependency.
5. **Given** a sounding note, **When** the musician changes its destination, **Then** the old note ends and the next hit uses the new channel, note and velocity. Attempting to reuse another enabled slot's destination leaves both assignments intact.

---

### User Story 3 - Perform a changing rhythm through the artwork (Priority: P2)

A performer follows three interwoven meshes from the map to the drum pairs. They move the groove with a controller, record a density change and try different cycle lengths against one another.

**Why this priority** The artwork should make the relationship between gesture, rhythm and sound easy to see during a performance.

**Independent Test** With an empty rack and no external destination, follow the visible hit indicators. Move the map point, replay a recorded gesture and try three unequal cycles.

**Acceptance Scenarios**

1. **Given** the idle editor, **When** the performer selects a mesh and drags the map point, **Then** they can trace the selected part to both slots, read the new coordinates and distinguish the three paths without relying on hue.
2. **Given** a recorded map sweep and density change, **When** the host replays them, **Then** control values and hit indicators follow the performance. Replaying the same positions with the same variation seed yields the same events.
3. **Given** a repeating groove, **When** the performer switches from randomness to swing, **Then** the timing of alternating subdivisions shifts while the cycle stays the same length and random changes cease.
4. **Given** Euclidean lengths of 3, 5 and 7, **When** 15 sixteenth notes elapse from a common start, **Then** parts 1 and 2 start new cycles together while part 3 continues its cycle. The second row is visibly labeled for cycle starts.
5. **Given** a controller assigned to hat density, **When** the performer moves it, clears the assignment and moves it again, **Then** only the first movement changes the hats. The editor shows the assignment disappearing.
6. **Given** a musician familiar with Cumulus and Marbls, **When** they open Lattice alongside both, **Then** the header, panels, dials and selected controls look familiar. They can identify Lattice by the woven map and follow each strand to its pair of sample slots.

---

### User Story 4 - Return to the same performance (Priority: P2)

A producer saves a session, reopens it on another computer and plays it with the editor closed. They can recover a moved sample without rebuilding the rhythm.

**Why this priority** A groove must survive arrangement edits and project handoff.

**Independent Test** Save a kit with variation, automation and custom mappings. Reopen it, compare a recorded passage, then move one sample and repeat.

**Acceptance Scenarios**

1. **Given** the same samples and song timeline, **When** the project reopens on Windows or macOS, **Then** the same slots, settings, mappings, hits and accents return with the editor closed.
2. **Given** one missing sample, **When** playback starts, **Then** only its audio is absent, its MIDI still works and the slot names the missing file. Relinking restores sound on its next hit.
3. **Given** a playing pattern, **When** the host loops, seeks, changes tempo, stops or restarts, **Then** playback follows song position without duplicate boundary hits, lingering notes or drift.
4. **Given** a sounding kit and active MIDI notes, **When** the producer bypasses Lattice for part of a bar, **Then** both outputs fall silent and resume on the first eligible hit at or after reactivation. Skipped hits stay silent.
5. **Given** a different valid sound at a saved path, **When** the project reopens with the editor closed, **Then** only that slot’s audio stays silent and its MIDI continues. Opening the editor shows Changed and offers Accept change or Relink original. Either successful choice restores audio on the next hit. Saving and reopening remembers the choice.

---

### User Story 5 - Explore factory grooves and save my own (Priority: P1)

A producer tries a straight beat, a swung groove and a pattern with unequal cycle lengths on the same kit. They adjust the densities, save the result and reuse it with different samples in another song.

**Why this priority** Factory grooves teach the instrument by example. Saving a variation lets the musician reuse the rhythm across projects.

**Independent Test** Browse the factory bank with an empty rack and watch the event paths. Save a variation, open a new project with a different kit and recall it from the User menu.

**Acceptance Scenarios**

1. **Given** a fresh installation, **When** the producer opens Preset in the header, **Then** the factory examples are available offline, each with a name and short description of what to listen or look for.
2. **Given** a playing kit with custom MIDI routing, **When** the producer switches factory grooves, **Then** the pattern changes in time with the song while the sounds, mixer and MIDI setup stay in place.
3. **Given** an edited factory groove, **When** the producer chooses Save preset and gives it a new name, **Then** it appears under User and the factory original remains available unchanged.
4. **Given** a new project with different samples and no access to the original files, **When** the producer recalls that user preset, **Then** the same rhythm and variation return on the new kit without any request to locate the old samples.
5. **Given** an existing user preset, **When** the producer saves under the same name, **Then** cancel preserves the original and explicit confirmation replaces it. A failed save leaves the original available.
6. **Given** a project saved with a user preset, **When** the musician changes that preset in another song and reopens the first project, **Then** the first project still plays its original groove and kit.
7. **Given** a Map preset with all densities at 50%, **When** the preset takes effect alongside live MIDI setting kick and hat to 100% and host automation setting hat to 0%, **Then** that step uses 100% kick, 50% snare and 0% hat.

### Edge Cases

- A hit exactly at the loop start plays once per pass. The loop end belongs to the next passage and never plays just before the wrap. Seeking between hits does not replay the previous hit.
- If a recording exceeds 30 seconds, reject it without trimming, show the 30-second limit beside the slot and keep the existing sound playable.
- Multiple files dropped on one slot, an unreadable file or an unsupported format leave the current sound intact. Show the reason and the three supported formats beside the target. Renaming an unsupported file does not make it playable.
- With an empty rack, selecting a preset shows rhythm activity and a hint to drop samples or enable MIDI. It never reports missing factory sounds. A blank preset name prompts for a name. A damaged or unsupported preset leaves the current performance intact and explains the failure.
- If transport position or tempo becomes unusable, silence generated playback and release notes. Resume at the current song position when timing returns, without catching up missed hits.
- Ignore malformed controller input. If the host cannot accept all outgoing events, prioritize releases, suppress excess starts, indicate overflow and retry outstanding releases at the first opportunity. Keep local playback running.
- Reject damaged or unsupported saved settings as a whole, explain the failure and preserve the current kit. A missing sample in valid settings remains recoverable.

## Requirements *(mandatory)*

### Functional Requirements

#### Rhythm and performance

- **FR-001** Lattice MUST load as a VST instrument on Windows and macOS and follow host play, stop, tempo, song position and loop points. Song position zero starts the first step. Pattern phase follows elapsed musical beats even across meter changes.
- **FR-002** Map mode MUST reproduce the Grids drum map's three parts, blending the 25 reference patterns across two continuous axes. One cycle spans 32 steps over four quarter notes. With variation off, the same coordinates and densities MUST give the reference hit and accent decisions.
- **FR-003** Each part MUST have independent density. At fixed position and variation, increasing density retains stronger hits and admits progressively weaker ones. Zero silences that part in Map mode. An accent occurs only alongside a qualifying main hit.
- **FR-004** In Map mode musicians MUST be able to choose randomness or swing and adjust its amount from zero. Randomness varies each part's hit strengths once per cycle. Swing delays the second sixteenth in each eighth note while keeping the eighth-note boundaries fixed. Each intervening thirty-second MUST remain halfway through its sixteenth. The first and second sixteenths have equal duration at 0% swing and a 2:1 duration ratio at 100%. Swing preserves cycle length and hit selection. Zero restores straight, unvaried playback.
- **FR-005** Euclidean mode MUST offer independent lengths of 1–32 sixteenth notes and density per part. Distribute hits as evenly as in the reference rhythm for each length and density. Each part signals the start of every cycle, including cycles with zero main hits. Switching modes MUST retain each mode's settings and align the new pattern to song position.
- **FR-006** Musicians MUST be able to automate and assign incoming MIDI controllers to each rhythm control, slot level and mute. Show, change and clear assignments. Use percentages for map position, density and variation, steps for length, and musical labels for modes. Present clock and reset through the host timeline. All labels, help and automation names MUST use plug-in or musical terms.
- **FR-007** Rhythm changes effective at a step boundary MUST affect that step. For changes effective at the same instant, resolve each control separately before deciding hits. Host automation takes precedence over live MIDI, which takes precedence over preset values. Later changes apply to the next eligible step. For repeated edits from one source to one control at the same sample, the last valid value wins within the [host input limits](contracts/host.md#input-and-edit-order). Latch randomness amount at each Map cycle start. On partial-cycle entry, including the first crossing of an active loop start, each wrap and return from bypass, latch the amount effective at entry. Subsequent edits wait for the next cycle or entry. The same timeline, controls and saved variation seed MUST yield identical event positions across host buffer sizes, repeated loop passes and editor states.

#### Six-slot rack and MIDI

- **FR-008** The rack MUST show exactly six persistent drop targets in three pairs. Any slot accepts any supported sound. The names below describe rhythm roles. Starting settings MUST exercise all six slots within one cycle.

  | Part | Main slot | Companion slot | Map companion event | Euclidean companion event |
  | --- | --- | --- | --- | --- |
  | Kick | 1 | 4 | Kick accent | Part 1 cycle start |
  | Snare | 2 | 5 | Snare accent | Part 2 cycle start |
  | Hat | 3 | 6 | Hat accent | Part 3 cycle start |

- **FR-009** Each slot MUST accept one local mono or stereo file of up to and including 30 seconds by drag and drop or by clicking the slot header or filename to open a browser for that slot on both platforms. The System button opens the native file picker. Cancelling preserves the slot. Supported audio formats are WAV, FLAC and MP3. Show the target before release and its loading, ready, empty, missing, changed or error state afterward. Permit replacement, clearing, level adjustment, audio mute and local audition. Audition MUST work while stopped without sending MIDI or advancing the pattern.
- **FR-010** Each enabled, loaded slot MUST play its sample once from the beginning at the recorded pitch on every assigned event. Retriggering restarts that slot cleanly. Different slots can sound together in stereo. A replacement takes effect on the first hit after successful loading. Failed loads preserve the previous assignment.
- **FR-011** Users MUST be able to choose audio only, MIDI only or both, and enable MIDI sends independently per slot. Empty, missing or audio-muted slots MUST continue to send when enabled. Changing a destination MUST leave the rhythm and other destinations unchanged.
- **FR-012** Each slot MUST have a visible, editable MIDI channel, note and velocity. Default destinations MUST be distinct. Reject duplicate enabled channel and note pairs with an explanation. With a writable host output, each enabled hit MUST start one note at the same musical instant as the corresponding sample trigger. Schedule its release within one thirty-second note and before any retrigger. If the host refuses a release, retain it on its original destination, suppress new starts while blocked and retry at the first writable opportunity as described in Edge Cases.
- **FR-013** On stop, bypass or loss of timing, Lattice MUST end active sounds cleanly and release its notes. On resuming, follow the current song position without replaying skipped hits. On a position jump or loop wrap, clear prior playback before triggering the destination. Disabling or remapping a send MUST release its prior note on the original destination. Explain how to route outgoing notes through a compatible host.

#### Artwork and session continuity

- **FR-014** Lattice MUST include original artwork in the instrument, visible offline and at rest. Three overlapping mesh networks MUST weave over and under one another across the playable map. Each network MUST branch into a main and companion path ending at its two slots. Selecting a part highlights both paths without hiding the others.
- **FR-015** The editor MUST show current values, active mode and cycle position. Show a movable point in Map mode and three cycle lengths and positions in Euclidean mode. Each generated event MUST highlight its path even when silent. A separate indicator on the slot shows when a sample actually plays. Use labels and distinct shapes or line styles alongside color. At every supported size, labels, drop targets and controls MUST remain legible and operable during simultaneous hits.
- **FR-016** Playback MUST continue without stalls or extra hits while loading files, manipulating the artwork, closing the editor or reopening it. An empty rack MUST still show rhythm activity. Verify the processing deadline with the [short callback check](contracts/host.md#callback-budget).
- **FR-017** Project save and recall MUST preserve both modes' settings, variation seed, six sample references including the identity of each file’s accepted contents, slot controls, output choices and MIDI assignments. Parameter identities, saved settings and musical results MUST agree across both platforms. A project save MUST capture one coherent performance including all edits committed before the save began, even with a busy editor or stopped transport. Previously released settings MUST remain readable.
- **FR-018** Users MUST be able to locate and relink a missing sample by name without disturbing other assignments. If a file’s contents differ on recall or relink, Lattice MUST mark the slot Changed and withhold its audio until the musician explicitly accepts the valid replacement or relinks the original. Its MIDI and the other slots continue unchanged. Invalid state, file, timing, controller and output-capacity failures MUST follow the recovery behavior in Edge Cases.
- **FR-019** Lattice MUST share the visual language of Cumulus and Marbls across the map, rack and routing controls. Use a deep navy background, subtly outlined rounded panels, pale labels and muted secondary text. Pair a fine-line mesh emblem with the bold uppercase LATTICE name and a small, widely spaced subtitle. Give section headings a slim vertical accent bar. Use dark rotary dials with ticks, colored value arcs and pointers, and rounded buttons with a clear mint selected state.
- **FR-020** The three parts MUST carry consistent coral, mint and violet accents from their density dials through the woven map to their slot pairs, with gold for shared details. Keep the mesh lines quiet at rest and brighten the relevant strands on hits. The header emblem MUST echo the same weave so the instrument is recognizable even when playback is stopped.

#### Factory and user presets

- **FR-021** The header MUST offer a Preset menu with Factory, User and Save preset actions. Show the current preset name and indicate unsaved pattern edits. Each factory example MUST include a short musical description. Factory originals MUST remain available and unchanged after edits.
- **FR-022** The initial bank MUST include Init plus at least six distinct examples covering a sparse straight beat, a dense syncopated map position, layered accents, swing, repeatable randomness and unequal Euclidean cycles. Each example MUST demonstrate its named behavior through visible events, loaded samples and enabled MIDI sends.
- **FR-023** Both preset types MUST recall the active mode, both modes’ rhythm settings and the variation seed. They MUST contain neither sample audio nor file locations. Loading a preset preserves all six sample assignments, levels, mutes, output choices, MIDI sends, destinations, velocities and controller assignments. During playback, apply the complete pattern at the first incoming step at or after the processor accepts the selection, including a silent step. Align to song position without duplicate hits or hanging notes. Preserve the same switch sample for the same effective request time across buffer sizes. Show the selection as pending until the switch. Apply simultaneous control overrides per FR-007 before that step sounds.
- **FR-024** Musicians MUST be able to save a named user preset, recall it across projects and restarts, save a variation under a new name and confirm or cancel replacement of an existing user preset. Failed saves and loads MUST preserve the current performance and previously saved presets. Project recall MUST restore the saved performance even if the original preset has since changed or disappeared.

### Key Entities

- **Pattern** — The active mode, saved settings for both modes, three parts and variation seed. The host supplies its place in the song.
- **Part** — One rhythm with a density, a main event and a related accent or cycle-start event. Each event has a dedicated slot.
- **Slot** — A permanent rack position with an optional sample reference (filename, path and content identity), audio settings and a MIDI destination. Its rhythm role survives sound replacement.
- **Performance** — The pattern, rack, output choices and controller assignments saved with the song. Host automation supplies time-varying gestures.
- **Preset** — A named snapshot of a pattern, supplied with Lattice or saved by a musician. It can travel between kits independently of the project.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001** In a first-use walkthrough, a producer with six prepared files can hear a complete kit, change the groove and isolate one part within three minutes without a manual or external routing.
- **SC-002** With variation off, all six event sequences match the Grids reference over one complete cycle at each corner, the center and two positions between reference points, each at 0%, 50% and 100% density. Euclidean lengths 3, 5 and 7 match through their full 105-step joint cycle at half density.
- **SC-003** Over the same eight-bar passage played twice with different host buffer sizes and the editor open then closed, 100% of hits and accents occur at the same sample positions with a fixed seed. Include a tempo change, loop wrap, seek and restart. With a writable receiver, no extra hits or held notes remain after stop. At 120 BPM and 48 kHz, verify that the four Map step positions within each 12,000-sample eighth note are 0, 3,000, 6,000 and 9,000 samples at 0% swing and 0, 4,000, 8,000 and 10,000 at 100% swing. The same steps fire at both settings.
- **SC-004** For a complete starting pattern with six distinct sounds and destinations, use a writable receiver and verify that every enabled event produces exactly one expected sound onset and/or note start in each output mode. Clearing all samples leaves the outgoing note sequence unchanged. Every accepted note receives exactly one release by the FR-012 deadline. In a separate refusal case, block the release through its deadline, restore capacity and verify release at the first writable opportunity before any new starts, with no replay of dropped starts or interruption to local audio.
- **SC-005** On each supported platform, a musician can reopen a saved groove, recover one moved file and replay the passage with all six assignments and mappings intact. A failed replacement or invalid restore changes zero valid assignments.
- **SC-006** In a first-use walkthrough, a musician describes the artwork as interwoven networks or equivalent without prompting and rates visual appeal and readability at least 4 out of 5 each. With the instrument muted and the display in grayscale, they can trace all three pairs, distinguish an accent from an ordinary hit and identify the active map location.
- **SC-007** Compare all three editors side by side at their default sizes, first idle and then playing. A reviewer can point to all five shared features in each editor — the header treatment, panel and heading style, accent palette, rotary dials and button states. With product names covered, the reviewer can still identify Lattice by its mesh emblem and playable weave.
- **SC-008** Starting offline with an empty rack, a musician can select Init and all six showcase grooves. Each showcase produces a distinct sequence of hits, accents, cycle starts or timings over eight bars. With a loaded kit, browsing the whole bank changes zero sample assignments, mixer settings or MIDI routes.
- **SC-009** After saving a variation and restarting the host, the musician can recall it in a different project without the original audio files. All rhythm settings and eight bars of event timing match at the same song position and tempo. Canceling an overwrite leaves the saved groove unchanged.
- **SC-010** On each platform, mono and stereo examples of all three formats load, audition, play in sequence and reopen successfully. Reject AAC in both ADTS and M4A containers without replacing a loaded sample. A 30-second WAV loads in full. A WAV one sample frame longer, a corrupt file and an unsupported format each leave the previous sound playable.

## Assumptions

- Run general checks on the local Mac. Use the installed OpenStudio app for macOS development and host checks, including sample drops, preset changes during playback and project recall. The remote host Zeus is available for Windows builds and Windows-specific qualification. Verify the same revision on both platforms before stable release. Neither machine nor OpenStudio is required by musicians or for the core sequencer tests.
- Presets are reusable grooves. The project owns the kit, mix and routing. The proposed minimum bank is seven entries including Init. Older projects retain AAC references as silent slots until replaced. Protected media and other audio formats are outside this release.
- The adjacent projects `../cumulus` and `../marbls-vst` are the visual references. The three part colors follow Marbls lane order — coral for kick, mint for snare and violet for hat. Labels and line styles preserve those associations in grayscale.
- The first release targets VST3 hosts with musical transport. Routing to external devices depends on the host. New instances start in Map mode with audio enabled, MIDI output off and the embedded kit loaded. Saved projects restore their exact assignments, including empty slots. Standalone operation, sample editing and individual audio outputs are outside this feature.
- The six slots preserve the reference's three main and three companion outputs. An accent adds a layer. Hardware clock distribution, pulse settings and tap tempo are superseded by host transport, one-shot sounds and MIDI note lengths.
- Samples remain external to the project settings. Moving between systems requires access to the same audio files. The host owns song automation. Controller assignments and the repeatable variation seed belong to Lattice.
- The behavioral reference is Emilie Gillet's Grids at `/Users/oberon/Projects/coding/external/eurorack/grids`, revision `f4cfa7697095a28d292bff758beb51deb49b5a86`. The [generator](https://github.com/pichenettes/eurorack/blob/f4cfa7697095a28d292bff758beb51deb49b5a86/grids/pattern_generator.cc#L1-L14) and [pattern resources](https://github.com/pichenettes/eurorack/blob/f4cfa7697095a28d292bff758beb51deb49b5a86/grids/resources.cc#L1-L14) carry GPL v3 or later notices. Release Lattice under [GPL v3 or later](https://www.gnu.org/licenses/gpl-3.0.en.html). Before incorporating Grids material, verify dependency compatibility and retain upstream notices. Each distributed build must include the license and make the corresponding source for that revision available.
