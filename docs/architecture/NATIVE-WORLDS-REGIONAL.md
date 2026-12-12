# 15P.8A: native Zevotu regional gameplay migration

**Update:** 15P.8B adds an authored Averon surface preview and changes the default startup to Labadi Beach. See [current native ground preview](NATIVE-WORLDS-AVERON.md). The following describes the original 15P.8A regional slice.

The default `eleeveon-worlds` remains the full Raylib compatibility application. The separate `eleeveon-worlds-native` target is a playable ground-mode slice, not the full native replacement. The native target shares the existing `RegionalGroundPlay`, `Survey`, procedural geography, cube-sphere terrain tiles, airport structures, aircraft obstruction and vehicle designs. Its presentation uses Eleeveon DrawList, UI text, platform window and input actions. It does not load Raylib. It does not modify existing save files.

The preview starts at Velora Haven and can cycle Sorevia, Norlith, Theryn and Iskarya; changing airport is a preview reset, not simulated travel. Walk, turn, choose one of six vehicle designs before spawning, drive, brake, park and reboard. The airport surface geometry, terrain tile contact triangles and map derive from the same legacy data. Parked aircraft and people are simplified visual proxies, and the authored Averon/Labadi world is not yet migrated. Neither aircraft operation nor space travel is implemented in this native slice. No existing legacy gameplay controller is replaced. Vehicle selection requires no currently spawned/parked vehicle (cycle airport to reset the preview). No saves or audio output are wired into this preview.

## Build

```sh
cmake -S . -B build-native -G Ninja -DELEEVEON_BUILD_WORLDS=OFF -DELEEVEON_BUILD_NATIVE_GRAPHICS=ON
cmake --build build-native --parallel 1 --target eleeveon-worlds-native
./build-native/eleeveon-worlds-native
```

Append `.exe` on Windows. `--smoke` exercises real framebuffer rendering and driving. Keyboard: W/S or Up/Down move, A/D or Left/Right steer, Space brake, E spawn/park/reboard, V choose vehicle, Q next airport, Escape quit. Pointer controls also drive the shared input actions. Multiple distinct pointer IDs can hold simultaneous actions; existing desktop adapters report ID zero, and a real Android event adapter remains pending. Focus loss clears input. The default legacy build and release scripts stay unchanged. Headless-only regional testing may be enabled using `-DELEEVEON_TEST_NATIVE_REGIONAL=ON`.

## Mobile acceptance target

At 15P.11–15, prioritize an actual installable playable Zevotu Android preview rather than an isolated sample. Reuse this portable regional session; do not create separate vehicle or geography simulation. Implement Android NativeActivity/NDK (or equivalent native host), EGL/OpenGL ES shader and resource path, touch contact IDs and cancellation/lifecycle, landscape safe-area responsive controls, storage, graphics caps and thermal/memory budgeting. Build an ARM64 APK for real-device testing. Initial acceptance: start into a real Zevotu region, walk, drive, brake, use two simultaneous touch contacts, show the geographic minimap, background/resume safely and retain the session where supported. Expand toward Averon, civil aviation and aerospace as their native migrations are completed. Full desktop parity is not guaranteed for the first Android build. Performance, compatibility, battery use, install size and crashes must be measured on actual devices; an APK alone is not proof of mobile support.

## Further 15P.8 work

- Native authored Averon terrain, road network, buildings, player interactions, existing saves and traffic.
- Civil flight and spacecraft render/input/UI bridges using existing controllers; maintain physical parity and landing safety.
- Shared native model rendering, graphics caching and real-time audio; progressively replace direct Raylib calls.
- 15P.9 verify visual, behavioral and hardware performance parity. 15P.10 allow full Worlds to build and run with Raylib disabled. The optional regional target is not full parity.
