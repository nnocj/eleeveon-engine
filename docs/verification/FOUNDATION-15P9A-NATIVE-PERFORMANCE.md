# 15P.9A — Native performance and instrumentation

This slice retains the existing render resolution, geometry counts and physics. It is not a full native/legacy parity claim.

## Changes
- Averon render-only terrain cache: 49 x 49 samples, 8 m outdoor grid or 3 m tunnel grid, exact world-coordinate reuse when the grid shifts. Cold grid: 2,401 samples; stationary: zero; a one-cell shift: 49. Reloading the atlas invalidates the cache. Collision queries remain independent and unchanged.
- Native draw list: initializer-list primitives avoid temporary heap vectors; transform validation occurs on new batches; bounded reusable vertex-buffer storage (8 MiB idle cap, at most 512 retained buffers). Active geometry is not capped or discarded. Scene rendering order is unchanged.
- Regional terrain: transform each shared tile vertex once per frame instead of repeatedly per triangle. Minimap geography colours are cached only for exactly unchanged horizontal location, heading orientation and scale; moving or zooming invalidates the cache. Dragging and resizing do not require new geography sampling.
- Unified native journey: default 30 FPS cap, optional `--fps 60`; sleep only for the remaining frame budget. Fixed ground/flight steps are unchanged. `--perf` logs FPS, mean simulation/input/update time, CPU draw-list build time, graphics submission time, presentation time, peak work duration, over-budget frames, batch and vertex counts every two seconds. Submission timing is not a direct GPU timer.

## Measured CPU scene-construction benchmark
Linux container, same GCC toolchain and unoptimized CMake configuration, 960x540, 3 warm-up frames and 30 measured stationary frames per scene; no OpenGL submission or presentation in the benchmark. Previous source executable vs new source executable run serially. Times in ms/frame; same submitted vertex counts.

| Scene | Before | After | Vertices/frame |
|---|---:|---:|---:|
| Labadi + minimap | 38.1608 | 14.9331 | 72699 |
| Old City School + minimap | 38.5853 | 16.9838 | 68219 |
| Rainforest + minimap | 9.87981 | 5.08006 | 50014 |
| Full GPS map | 8.32332 | 4.06477 | 64452 |

These measurements are not overall game FPS or target-device measurements. Movement, scene transitions, physics load and GPU costs vary. Reproduce using `cmake --build build-native --parallel 1 --target eleeveon-native-benchmark` and `./build-native/eleeveon-native-benchmark.exe applications/worlds/universes/zevotu/assets/world/atlas` from the source root. Use `./build-native/eleeveon-native-journey.exe --fps 30 --perf` for interactive profiling. Compare the same location, build flags, resolution and camera.

## Verification
Built all native targets in `/tmp/p8cbuild`. `MESA_GL_VERSION_OVERRIDE=3.3 xvfb-run -a ctest --test-dir /tmp/p8cbuild --output-on-failure -j 2`: 41/41 passed, including OpenGL framebuffer, school, tunnel, flight, planetary, probes and checkpoints. Added tests for terrain cache overlap, stationary reuse, bounded draw-list reuse and minimap invalidation. Native journey has no Raylib linkage on Linux. Actual Windows laptop performance and Android device performance are not measured. GPU upload batching, broader performance profiling, complete legacy-game parity and Android remain outstanding.
