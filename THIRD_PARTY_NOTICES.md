# Lattice source and redistribution inventory

## Source inventory

[The input lock](cmake/inputs.json) records source URLs,
SHA-256 file digests, SDK commits, complete Git trees and submodule notice hashes.
The SDK tutorials and documentation stay in the checkout and out of the plug-in.

* Grids generator (2011), resources (2012) and avrlib op.h (2009) are
  copyright Emilie Gillet, GPL-3.0-or-later. The avrlib revision is the
  eurorack gitlink. Retain original notices in the supplied sources and
  distribute the [GPL](LICENSE) with all adaptations. No hardware drivers.
* Steinberg VST3 SDK, copyright 2026 Steinberg Media Technologies GmbH,
  MIT. Include SDK LICENSE.txt and module notices with source and binaries.
  VSTGUI, copyright 2022 Steinberg Media Technologies, BSD-3-Clause.
  Retain vstgui4/LICENSE including conditions and disclaimer with both.
  Do not use the authors' names to endorse derived products.
* JSON for Modern C++ v3.12.0, copyright 2013–2025 Niels Lohmann.
  Supply the unmodified single header and LICENSE.MIT with its notice.
* [dr_wav, dr_flac and dr_mp3](https://github.com/mackron/dr_libs),
  copyright 2023 David Reid, decode PCM and float WAV, native FLAC and
  MPEG Layer III. [miniaudio](https://github.com/mackron/miniaudio),
  copyright 2026 David Reid, converts rates above 96 kHz. We use the
  MIT No Attribution (MIT-0) option for all four headers. See
  `licenses/audio` in the binary and `.cache/audio` in the source archive.
  The dr_mp3 notice also credits minimp3 under CC0.

## Distribution procedure

For every binary place a matching source archive alongside it at the same
download location. Identify both with the revision and checksums. Include
the full preferred source, all locked inputs including recursive submodules,
license texts, dated changes, extraction and generation scripts, build options,
toolchain versions and rebuild instructions.
Check actual libraries and assets against that inventory. Keep the
[GPL v3 terms](https://www.gnu.org/licenses/gpl-3.0.en.html) with both.
No release or patent clearance is implied by the source audit.

## Changes

2026-12-19 — Lattice contributors adapted Grids for a desktop reference
runner. The runner replaces AVR memory access and assembly with portable
operations, fixes randomness at zero and records the six lower output bits.

2026-12-19 — Lattice contributors reordered the 25 Grids nodes, extracted
the Euclidean masks and adapted the generator and byte operations to portable
C++ with song-relative indices and repeatable variation.

## Media

The factory patterns and editor graphics are Lattice source and data.
The six WAVs in `resources/samples/` are included with permission for
redistribution in the source archive and embedded in the plug-in.
Original test tones are source fixtures only. AAC and M4A files exercise
rejection and recovery of older projects.
