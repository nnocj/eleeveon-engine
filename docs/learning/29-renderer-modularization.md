# Stage 07F — renderer modularization (candidate)
Overlay on the working Stage 07ABCDE project. Back up the project first. Extract into the project root, replacing CMakeLists.txt and src/rendering/Scene3D.cpp. New renderer files belong beside Scene3D.cpp. No assets or saves are replaced.

Build in UCRT64:
```
cd /d/eleeveon-worlds-labadi
cmake -S . -B build-ucrt -G Ninja -DCMAKE_CXX_FLAGS="-O0 -g0 --param=ggc-min-expand=10 --param=ggc-min-heapsize=4096"
cmake --build build-ucrt --parallel 2
ctest --test-dir build-ucrt --output-on-failure
./build-ucrt/labadi.exe
```
Hold F6 to show FPS and frame time. Compare roads, vegetation, buildings, driving, NPCs, weather and lighting against the previous build. Core tests passed in Linux before final graphics-only changes; Raylib unavailable here, so graphical compilation and runtime are not verified. Resource lifetime redesign and measured memory profiling remain future work. Restore backed-up CMakeLists.txt and Scene3D.cpp if needed; new files are not referenced by the old build.
