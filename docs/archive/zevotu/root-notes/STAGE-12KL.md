Stage 12K/L cumulative increment
- Screen-space labels with four candidate positions, priority and collision rejection; reserve player and destination marker space.
- Road hierarchy overlay, bridge distinction, north indicator, layer title, legend and metric scale (10 atlas units per meter).
- Relief sampling reduced from 40 to 200 atlas units to reduce initial map CPU and memory; viewport bounds used for drawing. This trades fine relief detail for speed; no FPS measured.
- New headless cartography test. Linux CMake/Ninja build and 76 CTest tests passed. Raylib not installed; graphical Atlas.cpp and Windows gameplay not compiled or tested here.
- Still outstanding: full urban redesign, detailed waterways, maritime access, save migration, physical road/bridge clearance and traversal audits, detailed building/entrance labels, underground label collision and full minimap redesign. This is not full Stage 12 acceptance.
Windows: extract cumulative archive over backed-up project; in UCRT64 run cd /d/eleeveon-worlds-labadi; cmake -S . -B build-ucrt -G Ninja -DCMAKE_CXX_FLAGS="-O1 -g0 --param=ggc-min-expand=10 --param=ggc-min-heapsize=4096"; cmake --build build-ucrt --parallel 1; ctest --test-dir build-ucrt --output-on-failure; ./build-ucrt/labadi.exe
