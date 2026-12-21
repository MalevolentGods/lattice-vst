# Lattice

**A VST3 drum sequencer by Malevolent Gods** · Preview for macOS (Apple silicon) and Windows (x64)

Drag a point across a rhythm map to change the beat, or give the kick, snare and hats different cycle lengths and listen as they drift apart and line up again. Lattice follows your DAW’s tempo and song position. Play your own samples, send MIDI to another instrument, or do both.

**Play immediately.** Each new instance includes six drum samples. The seven factory grooves change the rhythm and keep your kit intact.

## Install the preview

Open the [latest GitHub release](https://github.com/MalevolentGods/lattice-vst/releases/latest) with your repository account. Under **Assets**, download the file ending in `macos-arm64.tar.gz` or `windows-x64.zip`. Verify it against `SHA256SUMS`, then extract it. The matching `-source.tar.gz` archive contains the dependencies and build records for that platform.

Close your DAW and copy the entire `Lattice.vst3` bundle into the folder for your system.

| Platform | VST3 folder |
| --- | --- |
| macOS | `~/Library/Audio/Plug-Ins/VST3` |
| Windows | `C:\Program Files\Common Files\VST3` |

Reopen your DAW, rescan plug-ins and look for **Lattice** under **Malevolent Gods**. The Mac preview is ad hoc signed. The Windows preview is unsigned.

## Make your first beat

1. Insert Lattice on an instrument track. Choose **Audio only** in the header and select **Preset → Factory → Init**.
2. Click **Preview** to hear each sound. The main row contains Kick 01, Snare 02 and Hat 03. The second row adds Kick 04, Snare 05 and Hat 06 on accents in Map mode or cycle starts in Euclidean mode.
3. Press **Play** in your DAW. Drag the gold point across the map and turn the **Density** dials to change how often each part hits.
4. Click the **Snare / Accent** header or filename and choose a clap in the browser. Click **System…** to use your system file picker or **Done** to cancel. You can also drag a file from **Browse samples** or your desktop. Listen for the clap doubling the stronger snare hits. Use **Level** to blend it in or **Mute** to hear the difference.

![Lattice in Map mode with the gold point at X 69%, Y 33% and a clap loaded in Snare / Accent](docs/screenshots/map.png)

*This kit uses your own samples. Try the Density settings shown here — 47% kick, 58% snare and 76% hats — then move the gold point to hear the rhythm change.*

Each slot accepts one local mono or stereo **WAV, FLAC or MP3** file up to **30 seconds** long.

## Explore the two modes

Click **Map / 32 steps** or **Euclidean** at the top left to switch modes. The bottom row changes roles with the mode.

| Mode | What to try | What the bottom row plays |
| --- | --- | --- |
| **Map** | Choose **Late Train** and adjust **Swing** to hear the timing shift. | Accents that land with stronger main hits. |
| **Euclidean** | Choose **Three Against Seven** and follow the three rings through their 3-, 5- and 7-step cycles. | The first step of each cycle, even at zero density. |

![Three Against Seven in Euclidean mode with 3 steps for kick, 5 for snare and 7 for hats](docs/screenshots/euclidean.png)

*Watch the gold dots in Cycle Position. The clap now plays at the start of every five-step snare cycle.*

To reuse a beat with another kit, choose **Preset → Save preset**. Find it later under **User**. Loading a groove keeps your current samples, levels, MIDI routes and controller assignments.

## Play another instrument

Choose **MIDI only** to drive another instrument, or **Both** to layer it with your samples. In **MIDI settings**, enable the sends you want and drag each channel, note or velocity value to edit it. In your DAW, route Lattice’s MIDI output to the receiving instrument and enable monitoring on that track. MIDI sends work even with empty sample slots.

![MIDI settings with Both selected and sends enabled for the three Main slots and Snare / Accent on channel 10](docs/screenshots/midi.png)

*With Both selected, the snare and clap play locally and send separate MIDI notes on channel 10. Route notes 38 and 39 to two sounds on the receiving instrument.*

To control a dial from hardware, right-click it and assign a MIDI channel and CC number. Your DAW must support VST3 controller mapping.

## Keyboard shortcuts

With the editor focused, press **P** for presets, **B** to browse samples or **R** for MIDI routing. Use **Tab** and **Shift+Tab** to move the gold underline. Press **Enter** to select an item or **Esc** to close the panel. In the browser, select a file, then choose a slot and press **Enter** to load it.

To map a control, use **Tab** to focus it and press **M**. Adjust the channel and CC with the arrow keys, then tab to **Assign** or **Clear** and press **Enter**. Hold **Shift** while adjusting a number in either MIDI panel to change it by ten.

## Troubleshooting

- **Preview works but the beat is silent.** Start the DAW transport and check that **Bypass** is off. Incoming MIDI notes don’t trigger the rack. In OpenStudio, keep a clip on the timeline so playback continues.
- **Preview is silent while stopped.** Some hosts suspend processing when stopped. Start playback and try again. Preview plays locally and sends no MIDI.
- **An older kit uses AAC or M4A.** Builds after v0.1.2 leave those slots silent and keep the original file references. Convert each sample to WAV or FLAC outside Lattice, drag the converted file onto its slot and save a copy of the project. Renaming the extension won’t convert the audio.
- **A sample is missing or changed.** The six built-in sounds travel with Lattice. Keep any external replacements with your project when moving it. Choose **Relink** to locate a moved file. Choose **Accept change** only if you want to use the replacement.

## Project and license

See the [build and testing guide](specs/001-lattice-drum-rack/quickstart.md) and [preview validation notes](specs/001-lattice-drum-rack/evidence/release.md).

Lattice uses [dr_libs](https://github.com/mackron/dr_libs) for WAV, FLAC and MP3 decoding and [miniaudio](https://github.com/mackron/miniaudio) for sample-rate conversion. The matching source archive includes all four pinned headers.

The Grids rhythm map and reference generator are by Emilie Gillet. Copyright 2026 Lattice contributors. Lattice is licensed under the [GNU GPL version 3 or later](LICENSE) and comes without warranty. See the [third-party notices and distribution review](THIRD_PARTY_NOTICES.md) before redistributing a build.
