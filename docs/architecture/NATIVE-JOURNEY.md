# Native journey integration — 15P.8C.1

This package integrates the native Averon, regional ground and civil flight previews into one executable, `eleeveon-native-journey`. The original Raylib Worlds executable, UI, assets, controls and saves are not replaced. The native journey uses the existing shared geography, vehicle and aircraft controllers, but still has simplified scene rendering and controls. It is not full feature or visual parity.

## Run
From the repository root:

```bash
cmake -S . -B build-native -G Ninja -DELEEVEON_BUILD_WORLDS=OFF -DELEEVEON_BUILD_NATIVE_GRAPHICS=ON
cmake --build build-native --parallel 1 --target eleeveon-native-journey
./build-native/eleeveon-native-journey.exe
```

On Linux omit `.exe`. Start at Labadi Beach. Q or QUICK opens an explicit quick-travel airport list; click a destination or press 1–6. This places the player near a parked aircraft at the selected runway, not a simulated trip. E boards when on foot within 12 m. The same aircraft persists when disembarking and reboarding. Flight controls: Y engine, O parking brake, U flaps, W/S throttle, arrow keys pitch/turn, space brake, J hold, T time pace (1/8/64x), Q cycle destination, L automatic landing, R recover, V camera. After stopping at an airport, switch engine off, set parking brake, press E. The ground session uses a safe point 8–10 m to the side of the actual landed position and shows the parked aircraft. Tab opens the airport position map, M/Esc toggles pause. Ground W/S and A/D, V select car, E spawn/park/reboard when not near aircraft. Quick travel intentionally resets the parked aircraft. Per-continent persistent vehicles and saves are not implemented. `--approach 0` through `--approach 5` explicitly starts a landing practice scenario. `--smoke` exercises the graphical handoff.

## Parity policy
Keep the original desktop application as the reference, not the simplified previews. Migrate existing menu/HUD layout, maps, flight instruments, complete camera sets, sound and gameplay before changing the default backend. Native journey is an incremental test vehicle. Full native aerospace (15P.8D), complete navigation/audio/persistence (15P.8E), original UI and visuals (15P.8F), gameplay parity (15P.8G), and compatibility/performance checks (15P.9–10) remain required. Android target remains a playable, touch-adapted version, not a desktop-only demo. No claim of complete original gameplay or Windows/Android graphics verification.
