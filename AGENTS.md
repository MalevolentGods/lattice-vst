# Repository Guidelines

## Project Structure

Lattice is a C++20 VST3 drum instrument for macOS and Windows. Keep rhythm and transport logic in `src/core/`, playback and MIDI in `src/engine/`, and host integration in `src/vst3/`. Use `src/editor/` for the UI, `src/media/` for sample handling, and `src/state/` for projects and presets.

`resources/` holds Grids tables and factory presets. Regenerate derived headers with `tools/reference/extract.py` and `tools/reference/compile_bank.py`. Keep test media and reference traces in `tests/fixtures/`.

## Build and Run

Use CMake 3.25+ with Xcode command line tools or a Visual Studio 2022 developer shell. Run commands from the repository root.

Build and test the core without a DAW or network access.

```sh
cmake -S . -B build/core -DLATTICE_BUILD_VST3=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build/core --config Release
ctest --test-dir build/core -C Release --no-tests=error --output-on-failure
```

For the full instrument, run `python3 tools/prepare.py --locked` with Python 3.11+ to verify dependencies, including the audio headers. Repeat the commands above with `build/full` and `-DLATTICE_BUILD_VST3=ON`. See the [quickstart](specs/001-lattice-drum-rack/quickstart.md) for Windows prerequisites and host checks.

Scan `build/full/scan` in a VST3 host. Insert Lattice and start transport. New instances load the six WAVs in `resources/samples/`. Click a slot header or filename to replace a sound.

## Coding Style and Real-Time Safety

Use `clang-format` with the repository’s LLVM-based style, four-space indentation, 105 columns and left-aligned pointers. Use PascalCase for types and filenames and lowerCamelCase for functions and variables.

Bound callback work and preallocate storage. Keep allocation, deallocation, locks, I/O, synchronous logging and editor waits off the audio thread. Preserve deterministic timing across buffer sizes and playback with the editor closed.

## Testing Guidelines

Reproduce each behavior change or bug with a failing test first. Keep the regression. Define `void test()` using `CHECK` in `tests/core/` or `tests/integration/`. CMake registers `ModuleReplay.cpp` as `module_replay`. Run it with `ctest --test-dir build/full -C Release -R module_replay --output-on-failure`.

For host-only or listening checks, record repeatable steps and expected results before editing. Rerun afterward. Test compatibility when changing saved state.

## Commits and Pull Requests

Use Conventional Commits such as `fix(editor): support decimal entry`. Use Commitizen for version bumps. In PRs, describe the behavior at risk, commands run, results and platform gaps. Link relevant issues or specification tasks and include screenshots for visible changes.
