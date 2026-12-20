# Foundation validation

2026-12-19 • Development tree • Preview

## Setup

Apple Clang 21 on arm64 macOS and MSVC 19.44.35230 x64 on Zeus.
The initial identity assertion caught equal class IDs. Quickstart §1 then
passed on both machines. Windows used the Ninja generator in a VS 2022
developer shell and a project-local MSYS2 environment. The Windows SDK
documentation download stalled. A copy of the Mac SDK cache passed all
revision, tree, cleanliness and notice checks on Windows.

* `python3 tools/test_prepare.py` caught ignored hash drift and an external
  library configuration before the checks were implemented. Both now pass.
* `python3 tools/prepare.py --locked` verified cached inputs on both machines.
  Both static FFmpeg builds reported LGPL version 3 or later and matched
  the component allowlist. The MOV/AAC link probe loaded only libSystem
  on Mac and kernel32, bcrypt and runtime DLLs on Windows.
* `python3 tools/reference/test_generate.py` detected an empty trace.
  `python3 tools/reference/generate.py` then produced 672 Map and 105
  Euclidean rows. Two Mac runs and MSVC produced identical SHA-256 values.
  Map `55e239023842906c33bb20cb815f2bb09d24f4fed839941ccf1dfa63c7fbd984`,
  Euclidean `4199a0d9891f9ef310c38193b556deec5464a67ae8dd6633b495da25e5be2d16`.

## Foundation, 2026-12-19

Ran the quickstart Release build on arm64 macOS with the SDK and
`ctest --test-dir build/full -C Release --no-tests=error --output-on-failure`.
The ten core cases and two integration cases passed. Focused `-R` runs first
showed missing reference masks, an empty passage, missing swing steps,
unresolved simultaneous edits, invalid defaults, missing publications,
no note starts, and a missing component/controller connection in the loaded
stub. Parameter registration and connection requests failed in turn until wired.

The first 257-frame SDK replay released a kick at 448229 instead of 452000.
The next callback following an internal wrap mistook wrapped project samples
for a seek. A focused transport test reproduced this. After allowing the
project counter to wrap when the predicted musical position agrees, ordered
note-on/off traces at 64 and 257 matched. The core replay also cut a block
one frame before a boundary. Duplicate public and proxy changes reached
the staged module through raw SDK queues at 1/64/257. The stopped-call
test removed the event list, provided zero capacity, then restored it.
All accepted starts received one release at first capacity with no repeat.

The Mac guard first detected an intentional malloc/free. It then observed
no intercepted calls during processing, command handoff, an occupied save
reader, full command queues, flush, invalid buffers, slicing or processing
start/stop. See tools/host/CallbackGuard.cpp for intercepted functions.
This is a targeted interposition check. The Windows test exercises behavior
without interposition. No callback timing or real audio-device claim.

### Installed OpenStudio 0.1.09

Ran quickstart §3 without the editor flag, writing build/probe/foundation.xml.
Exit 2, qualification-failed. Discovered one Instrument|Drum, zero inputs,
two outputs. All six instances loaded (44.1/48/96 kHz × 128/512).
Six process checks showed finite samples and peak 0. The probe's Map X
parameter check and five host recalls passed. No project codec existed yet.
The reference v0.1.09 Source/PluginQualification.h sends note 60 to the empty
instrument and requires peak above 0.000001. This is incompatible with the
specified empty rack and ignored note input. Keep this result separate from
loaded-kit playback.

In v0.1.09 source ecb2a1f70fb084f43ecb71ff70054ba2e5e0f8a2,
Source/AudioEngine.cpp supplies BPM, meter, play/record, looping flag,
samples, seconds and PPQ through the playhead. No loop points are set in
that method. A cycle-active context without a valid range is invalid for
Lattice. The qualification harness has no arranged song transport. Live
loop bounds, stopped callbacks and outgoing note routing remain unverified
in the installed app. The SDK tests supply explicit valid cycle bounds.
