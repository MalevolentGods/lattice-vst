# Callback budget

2026-12-19 · Mac17,15 · Apple M5 Ultra arm64 · macOS 27.2 (26B118) · Apple Clang 21 · [build inputs](macos.md) `36ecb7cfba1bb8cd`

## Instrumented checks

Ran `LATTICE_NATIVE_VIEW=1 ctest --test-dir build/pair -R "callback_guard|module_replay" -V`. Both passed. The Mac interposition guard caught its intentional malloc/free. It observed zero intercepted calls in the guarded sections. See [the hooked functions](../../../tools/host/CallbackGuard.cpp) and [the test](../../../tests/integration/CallbackGuard.cpp).

The engine checks include six full stereo voices, preview, a replacement, restore handoff, occupied readers, queue saturation, refusal and release recovery. The staged module checks also exercise start, stop, flush, oversize buffers and a stalled loader. Ten callbacks alternate between an attached native view and a closed view. Window creation and teardown run outside the guard. The separate replay matched 444 events. Interposition only covers the named functions on the guarded thread. Windows runs functional checks without interposition.

## Paced test

Built `callback_timing` in Release and ran `python3 tools/host/timing.py build/pair`. The SDK host loads the staged plug-in with a test-only file-open barrier. It runs without the guard library. Six distinct 30-second stereo 96 kHz tones, Euclidean lengths 1, densities 100%, Both, six sends, preview at start, polling native view and blocked replacement. Float32, 48 kHz, 64 frames and 120 BPM from song zero. A monotonic clock brackets process entry and return. Pacing sleeps are outside this interval.

| Run | Warm-up | Measured | Maximum | Over 1.333… ms | Starts / releases | Polls |
|---|---:|---:|---:|---:|---:|---:|
| Initial development build | 750 | 7,500 | 96,416 ns | 0 | 480 / 480 | 333 |
| Final clean build | 750 | 7,500 | 466,042 ns | 0 | 480 / 480 | 333 |

Both passed. The first measured frame was at sample 48,000. The receiver checked each six-note group every 6,000 frames, matching releases 3,000 frames later, absolute offset, pitch order and ID. No miss triggered an empty-rack control. Local traces are `build/evidence/first.csv` and `build/pair/timing/loaded.csv`. Final CSV SHA-256 is `54fea8eb1bcc669a13381dec0fbf110205c1a555361a1794de2939d6f493982a`.

This measures plug-in call time for the specified workload. Device deadlines, scheduler wakeup latency and DAW track scheduling were outside the measurement.
