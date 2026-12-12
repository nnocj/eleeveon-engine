# 15P.10 — Optional Raylib build selection

## Build contract

`ELEEVEON_RAYLIB` is a CMake cache string: `AUTO` (default) quietly discovers the optional reference backend, `ON` explicitly requires it when the reference application is enabled, and `OFF` bypasses package discovery entirely. `ELEEVEON_BUILD_WORLDS=OFF` excludes the legacy application and its suite; `ELEEVEON_HEADLESS=ON` disables reference graphics without removing the legacy core tests. Native graphics and audio are selected independently, currently Windows or Linux/X11 only. A headless build does not automatically enable native graphics. Configuration prints whether the reference target is enabled. The reference release script always explicitly selects Raylib so missing dependencies cannot silently change the shipped game.

## Windows MSYS2 UCRT64

```bash
cd /d/eleeveon-engine
# Complete reference game (unchanged default)
ELEEVEON_OPT=-O1 ELEEVEON_JOBS=1 bash build-and-play.sh
# Independent native preview (separate build directory, no Raylib)
ELEEVEON_OPT=-O1 ELEEVEON_JOBS=1 bash build-native-and-play.sh
```

The native launch script runs from the repository root, where its authored atlas and shared audio are found. It accepts native journey arguments, for example `--smoke` or `--fps 60`. Native and reference builds are separate; no old saves or binaries are deleted. Do not treat the preview as a complete replacement or interchange the two save formats. Use the existing reference release script for the original Windows installer. Native installer packaging is not included in this phase.

## Atlas separation

`labadi/AtlasData.hpp` declares the backend-neutral atlas model and `AtlasData.inl` contains the shared loading, road generation, building placement, spatial indexing, walkability and navigation route implementation. The reference renderer instantiates the model with its own point type and retains the original rendering methods. The Raylib-free `AtlasData<Vec2>` instantiation can run the exact same atlas placement rules without a graphics library. Native Averon remains a separate simplified presentation/session, with added regression checks for both campuses.

## Tests without Raylib

```bash
cmake -S . -B build-no-raylib -G Ninja -DELEEVEON_RAYLIB=OFF -DELEEVEON_HEADLESS=ON -DELEEVEON_TEST_NATIVE_REGIONAL=ON
cmake --build build-no-raylib --parallel 1 --target campus_atlas_tests native_averon_tests zevotu_map_viewport_tests zevotu_navigation_map_tests
ctest --test-dir build-no-raylib --output-on-failure -R '^(campus_atlas_tests|native_averon_tests|map_viewport_tests|navigation_map_tests)$'
```

Native desktop framebuffer checks require a display (Xvfb on Linux). The CI workflow contains a separate Raylib-free desktop job; the workflow itself has not been run in GitHub Actions as part of this delivery.

## Boundary

The independent native application and engine can build without Raylib. The complete reference game still uses Raylib for graphical presentation, input, audio and other legacy paths, and native parity is incomplete. This is build-level optionality and atlas decoupling, not a claim that the original executable is already Raylib-free. The reference Windows build and actual target GPU/mobile performance have not been verified. Android platform lifecycle, EGL/GLES, input and packaging are subsequent phases.


### Production decision (December 2026)
Raylib is the sole production backend. Native development and in-game switching are paused. Normal development and release builds explicitly disable native graphics/audio and launch Zevotu directly. Native sources remain for research; no saves are converted or deleted.
