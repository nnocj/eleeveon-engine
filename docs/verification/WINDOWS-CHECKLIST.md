# Stage 08K Windows acceptance
Apply this cumulative Stage 08 overlay to your working Stage 07F project (back up local changes first). From MSYS2 UCRT64:

```bash
cd /d/eleeveon-worlds-labadi
cmake -S . -B build-ucrt -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_FLAGS="-O0 -g0 --param=ggc-min-expand=10 --param=ggc-min-heapsize=4096"
cmake --build build-ucrt --parallel 2
ctest --test-dir build-ucrt --output-on-failure
./build-ucrt/labadi.exe
```

Confirm 29 tests pass and labadi.exe is built. Record any compiler or shader warnings. Start on Low; hold F6 for FPS/frame time and F10 to cycle quality. Test each profile in the same location and camera view, allowing 30 seconds to settle; record FPS, frame time and Task Manager process memory. Test daytime/nighttime, trees, buildings, ocean, vehicles, pedestrians, entering/exiting vehicles and buildings, save/load and repeated profile switching. High/Ultra: check terrain shadows, building lighting/materials and simplified tree instancing. Stop if rendering becomes unstable. Record screenshots or console errors. No fixed FPS target is imposed without a baseline. Compare with Stage 07F at equivalent location/settings if available.

Known limitations: terrain-only shadow reception, approximate shadow proxies, local GPU lighting and PBR restricted to detailed building cubes, analytic ocean optics without scene reflections, simplified tree-only instancing. No verified performance gain or GPU acceptance yet.
