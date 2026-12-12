# Stage 12 natural refinement
Adds smooth highland drainage-valley shaping and coastal floodplain shaping to the shared terrain height function; wetland tint in terrain and overview map; cache namespace bumped. Existing road earthwork adjustment remains applied after natural height. No new water bodies, flowing water, maritime access or verified bridge traversal. The floodplain is a terrain/visual feature, not a hydrological simulation. Existing building heights may change locally; graphical and collision acceptance remains necessary.
Tests: standalone GCC C++17 natural_regions and existing terrain tests passed. Full suite and graphical build not run for this increment.
Changed: CMakeLists.txt, include/eleeveon/engine/{NaturalRegions,Terrain}.hpp, src/Atlas.cpp, src/rendering/TerrainRenderer.cpp, tests/test_natural_regions.cpp, this report.
Build in UCRT64: cmake -S . -B build-ucrt -G Ninja; cmake --build build-ucrt --parallel 1; ctest --test-dir build-ucrt --output-on-failure.
