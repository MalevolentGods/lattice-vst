# Rack validation

Before implementation the module exposes no native view. In a fresh
OpenStudio instrument track, expect six permanent drop targets. Drop each
format, check the hovered outline and full filename, then play Init. Compare
single and layered snare hits. Change the point, isolate each part and
restore densities. Replace one sample, reject damaged and multiple drops
without losing the replacement, stop and audition, close during playback
and reopen the saved session. Expect six matching assignments at original
pitch. A stopped audition requires continued processor calls.

## 2026-12-19 • Mac arm64 Release preview

**Initial attempt, superseded by the follow-up below.** The installed host played a restored kit. The
independent blank-session test still needs a verified native file drop,
a successful replacement and a failed replacement with the old sound
retained. The floating editor accepted map and rack control gestures.
The available UI driver could not confirm a file in either an attached
or a standalone system chooser. No cross-application Finder drop was
observed. This leaves the cause of the unchanged filename unresolved.
No first-use musician evaluation was attempted.

### Automated checks

Ran quickstart §§1–2. The plug-in-disabled build passed 11 core cases.
The full build passed 11 core and 7 integration cases. Repeating
`python3 tools/prepare.py --locked` verified cached inputs. The staged
binary links system frameworks and libraries only according to
`otool -L`. No global FFmpeg API symbols appeared in `nm -gU`.

Focused CTest runs used `ctest --test-dir build/full -C Release -R CASE
--output-on-failure`. For the isolated engine case use the core build.
The cases below are automated checks, independent from host observations.

* `file_snapshot` and `media_import` exercise original PCM and float WAV,
  FLAC, VBR MP3, M4A AAC and ADTS AAC fixtures. They check 440 Hz,
  duration and conversion, exactly 1,440,000 frames at 48 kHz, one
  additional frame, broken data, false extensions, ALAC and channel limits.
* `rack_events` counted 4, 5, 6, 2, 3 and 3 local starts for Init. Preview
  retained position, bypassed sequenced mute and emitted no note.
* `sample_worker` and `rack_editor` check supersession, blocked decoding,
  all six roles and targets, clear, replacement, failed and multiple drops,
  independent hit lights, view lifetime and post-close audio. A delayed
  restore initially accepted a stale drop. Another regression found an
  Empty label between decode and audio acceptance. Both now pass.
* `state_roundtrip` compares the v1 document and short stream transfers,
  tests Ready, Empty, Missing, Changed and Error, and renders each format
  through the loaded module with its editor closed. One save was held in
  its first write across two new commits. The two streams decoded to the
  expected complete generations, both live and inactive. `publication`
  separately pins both save and editor readers across two acknowledgements.

### Installed OpenStudio 0.1.09

Ran the quickstart §3 probe against the staged bundle. The fresh
`build/probe/scan.xml` recorded one Instrument|Drum, six successful
instantiations, 2,717 bytes saved with Map X at 0.371, five recalls and
two successful native editor create/show cycles. Exit 2. All six generic
process checks had finite output and a zero peak with the empty rack.
The probe sends note 60. See [foundation](foundation.md) for the
host-side test and transport assumptions. No change to incoming note
handling, factory media or host code was made to satisfy this check.

Used a private HOME and CFFIXED_USER_HOME under `build/live/home`.
The private known plug-in catalog contained only the staged Lattice
description from discovery. Insertion from the browser showed all six
empty targets at 1080 × 760. Dragging the point from centre moved the
axis readouts to 75% and 84% and back.

* The tone project restored six Ready assignments. Clicking Preview
  with transport stopped produced four separated tone bursts within a
  2.8-second loopback capture. The final two clicks fell outside the
  measured bursts. The capture does not establish pitch for every slot.
* Saved through the host and decoded the JUCE state envelope. The
  IComponent document matched all six references and the original
  performance. A completely empty arrangement stopped within 15 ms.
  Added an eight-second MIDI clip with zero events to the saved project,
  leaving the instrument state intact. Reopened in a fresh process.
* At 44.1 kHz, 16 samples and 120 BPM the closed-editor instrument meter
  reported 0.06307036 and 0.04216623 during playback. The log showed
  stop at 8.01778 seconds. Opening the editor during playback showed
  six Ready slots, Playing, a moving position indicator and simultaneous
  snare, clap and hat starts. Set snare to 100% and hat to 0%, restored
  both to 50%, toggled both kick mutes and moved the map to 75% / 75%.
* Repeated with six distinct synthesized percussion files. Kick.wav,
  Snare.wav, Closed hat.flac, Sub.mp3, Clap.m4a and Open hat.aac all
  showed Ready. The instrument meter reached 0.1520224 in a sampled
  observation and the host stopped at 8.00834 seconds. This verifies
  output from a prepared session. It does not establish isolated listening
  results for all six sounds or a successful manual replacement.

### Reproduce the prepared sessions

After the full build, run `python3 tools/host/rack_project.py` for the
tone fixture. For the percussion fixture run
`python3 tools/host/rack_project.py --drums /path/to/ffmpeg` with an
FFmpeg 7.1 command-line encoder including libmp3lame. This optional
fixture tool stays independent of the plug-in's private decoder.
It creates local projects in `build/live` and refuses to overwrite
existing files. Open `kit.osproj` or `drums.osproj` with the staged bundle
available in the test catalog. The references are absolute. Keep the
local samples in place. These fixtures have no external routes, note
events or factory sample dependencies.

The Windows plug-in, cross-platform exchange, live timing budget and
release acceptance remain unverified.

## T039 follow-up • installed OpenStudio 0.1.09

Passed the local kit journey with the in-editor browser. An initial
`ctest --test-dir build/full -R rack_editor` failed on the empty file
list. After adding directory navigation, paging and file dragging,
11/11 standalone core and 18/18 full tests passed. Reran quickstart
§3. The fresh probe still reports exit 2 for six finite zero peaks with
no samples. Discovery, save, recalls and both editor cycles succeeded.

Opened a new empty Lattice rack with only an eight-second note-free clip
in a private test home. Put the six percussion fixtures, 2-int.wav and
broken.wav in its Music directory. Dragged all six entries from Browse
samples to the rack. Each drop passes a VSTGUI file package to the same
drop target as external drops. All six went Ready. Replaced Kick.wav
with 2-int.wav. Dropping broken.wav then showed Damaged or unsupported
audio plus formats and limit, kept 2-int.wav Ready and left the other
five assignments unchanged. Its stopped preview produced the expected
quarter-second tone (peak 1448 in 16-bit loopback). Restored Kick.wav.
Six stopped Preview clicks produced six separated audio bursts. This
checks the native in-editor path. Finder and system chooser interaction
remain separate unverified paths.

Played Init, isolated snare, kick and hat in turn via the densities and
restored 50% each. The isolated snare produced both single and layered
attacks. Moved the map to 75% / 75%, saved from the editor and decoded
the resulting host project. Verified all six SHA-256 references, Map
values and audio-only output. Reopened the saved file in a fresh process.
The closed-view track meter read 0.1386056 during playback at 44.1 kHz
and 16 samples. Opening the editor showed Playing, six correct Ready
filenames and the restored coordinates. No MIDI route or preset needed.
