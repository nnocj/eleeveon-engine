# Stage 09A — runtime foundation, increment 1

Overlay this ZIP at the existing project root. No assets or save files are removed. Restart after editing assets/config/runtime.cfg. The configuration controls window title and size, target FPS, initial music volume, maximum simulation frame delta and optional FPS/frame-time overlay. Invalid settings produce warnings and retain the previous/default value. Planned dimensions are metadata only, not a geometry change.

RuntimeConfig.hpp is independent of raylib and Labadi. It also provides a sorted filesystem asset discovery helper (not yet wired to the existing asset manager) and frame profiler. Game.cpp integrates configuration and profiler. Existing save format and cover remain unchanged.

Build in UCRT64:

```sh
cd /d/eleeveon-worlds-labadi
cmake -S . -B build-ucrt -G Ninja -DCMAKE_CXX_FLAGS='-O0 -g0 --param=ggc-min-expand=10 --param=ggc-min-heapsize=4096'
cmake --build build-ucrt --parallel 2
ctest --test-dir build-ucrt --output-on-failure
./build-ucrt/labadi.exe
```

Verification: Linux headless CMake build and 30/30 CTest tests passed. Raylib not installed in verification environment; graphical target not built. Test on Windows with profiler=true, target_fps=30, then restore defaults. Check cover, movement, music and save/load.

Outstanding 09A: full asset registry integration, scene lifecycle abstraction, event system, resource budgets, memory and render counters, world geometry configuration and save migration architecture. Do not mark full 09A complete yet. Subsequent packages remain unchanged.
