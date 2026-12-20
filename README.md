# Lattice

Lattice is a preview VST3 drum instrument for macOS and Windows. Move a point on the Grids rhythm map or set three Euclidean cycles. Each main part has a companion slot for accents or cycle starts. Seven factory grooves work offline. Bring your own sounds or route the notes to another instrument.

## Play a kit

1. Follow the [build and installation guide](specs/001-lattice-drum-rack/quickstart.md#2-full-build-and-targeted-boundaries). Scan the directory containing the complete `Lattice.vst3` bundle and insert Lattice on an instrument track. The rack starts empty.
2. Open **Browse samples** and drag a file onto each slot. Use local mono or stereo WAV, FLAC, MP3 or AAC (ADTS or M4A), up to 30 seconds each. **Preview** plays one sound locally, even when stopped if the host continues processing.
3. Start host playback with valid tempo and song position. In OpenStudio keep a clip on the timeline. Move the point and turn the three density dials. Turn two down to isolate a part. Incoming notes do not trigger samples.
4. Choose **Audio only**, **MIDI only** or **Both** in the header. Open **MIDI settings** for the six sends, channels, notes and velocities. In a routing-capable host monitor the receiving instrument. Right-click a performance control to edit a CC assignment. Host MIDI mapping support is required.

Keep the original files with the project. Saved songs reference external audio by path and content hash. Use **Relink** for a moved file and **Accept change** only for an intended replacement. Groove presets carry rhythm settings across kits and leave samples, mix, CC assignments and sends in place.

## Tagged builds

The VST3 publisher is **Malevolent Gods**. Install Python Commitizen with
`python -m pip install -r tools/requirements-release.txt` in a virtual
environment. Use conventional commits. From a clean release branch, run
`cz bump --check-consistency --increment PATCH` (or MINOR or MAJOR).
This commits the version in .cz.toml and CMakeLists.txt and creates a local
`vMAJOR.MINOR.PATCH` tag. CMake supplies the version to both VST3 classes,
the macOS plist and the Windows version resource.

Review the bump, then push the branch and its specific tag together, for
example `git push --atomic origin HEAD "v$(cz version --project)"`.
The [workflow](.github/workflows/release.yml) checks tag consistency,
builds and tests macOS arm64 and Windows x64 in Release mode, and uploads
[paired archives and checksums](tools/CI-BUILD.md) as Actions artifacts.
Artifact access follows repository permissions. No GitHub Release is published.

## Validation and distribution

See the [release review](specs/001-lattice-drum-rack/evidence/release.md) and [implementation tracker](specs/001-lattice-drum-rack/tasks.md). The [Mac rack check](specs/001-lattice-drum-rack/evidence/rack.md) describes the loaded-kit test. An empty-instrument probe that requires sound from a MIDI note will report silence.

Copyright 2026 Lattice contributors. You may redistribute and modify Lattice under the GNU General Public License as published by the Free Software Foundation, version 3 or any later version. Lattice comes without any warranty, including merchantability or fitness for a particular purpose. See [LICENSE](LICENSE).

The rhythm reference and map are by Emilie Gillet. Pair every distributed build with its matching source, licenses, scripts and relink materials. The local preview archives are on hold for [AAC distribution review](THIRD_PARTY_NOTICES.md#local-preview-review-2026-12-19).
