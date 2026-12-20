# Windows validation

2026-12-19 · Zeus · Windows 11 10.0.22631.6199 · VS 2022 17.14.47 · MSVC 19.44.35230 x64 · Ninja · Lattice SDK module host 0.1.0 using Steinberg SDK revision `3cdf9ca5d1f5b1b21e0a86832aa4abe55607bd96`

In the isolated Windows workspace, hashing the same build inputs independently matched the [Mac identifier](macos.md) in full, `36ecb7cfba1bb8cdae7ae0031441bd9ec0113082e0f182dd19654c98a3c02b88`. Cached SDK and codec preparation are described in [foundation](foundation.md). The desktop drop check must run in the logged-in session. The SSH service session lacks desktop cursor access.

```bat
call C:\BuildTools2022\VC\Auxiliary\Build\vcvars64.bat
cmake -G Ninja -S . -B build/full -DLATTICE_BUILD_VST3=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build/full -j 12
set LATTICE_NATIVE_VIEW=1
set LATTICE_EXCHANGE_IN=%CD%\build\from-mac
set LATTICE_EXCHANGE_OUT=%CD%\build\from-win
ctest --test-dir build/full -C Release --no-tests=error --output-on-failure
```

The full suite passed 30/30 including 13 core and 17 integration. The Windows module resides in `scan/Lattice.vst3/Contents/x86_64-win` under the build. The earlier single-configuration placement issue was fixed in Plugin.cmake.

* The SDK host loaded the module, edited the map and densities, exercised loop, seek, stop and restart, and matched 444 events with an attached HWND and closed view. The state tests saved and restored settings. The media harness reopened saved component streams in new instances and checked closed-view playback.
* Ran `set LATTICE_NATIVE_DROP=1` and `build\full\tests\rack_editor.exe` in the interactive desktop via a temporary non-elevated task. Exit 0. Shell file data reached the actual native OLE drop target. The test checked assignment, preview, playback and clear. The temporary task was removed.
* Media import checked original pitch, mono and stereo PCM integer and float WAV, FLAC, VBR MP3, ADTS AAC and M4A AAC. media_replay confirmed stopped preview without outgoing notes and audible stereo output after reopen for all 12 cases. Tested full 30 seconds, one extra frame, damaged data, unsupported content and retention of a valid sound on failed replacement.
* Preset tests checked the resolved user directory, isolated library replacement, cancellation and errors. [Recovery](recall.md) and the two-way exchange preserved six identities, CC mappings and ordered playback. The tag-only test required confirmation even when decoded audio was identical.

The SDK harness exercises the native VST3 interface. No Windows DAW project, physical controller, audio device, Explorer gesture or Windows distribution package was tested. The callback guard on Windows checks behavior without Mac interposition.
