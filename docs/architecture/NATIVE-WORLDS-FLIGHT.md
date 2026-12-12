# 15P.8C — native civil aviation preview

The independent desktop target `eleeveon-native-flight` uses the shared `AircraftPhysics`, `CivilFlightWorld` (geographic rebasing, terrain floor and runway recovery), `CivilRunwayTrack` and `CivilAutoLanding`. It does not link Raylib. The legacy Worlds target and native ground preview remain available and unchanged. This is a separate flight preview, not yet a continuous ground-to-aircraft gameplay handoff.

Build from the project root in MSYS2 UCRT64:

```sh
cmake -S . -B build-native -G Ninja -DELEEVEON_BUILD_WORLDS=OFF -DELEEVEON_BUILD_NATIVE_GRAPHICS=ON
cmake --build build-native --parallel 1 --target eleeveon-native-flight
./build-native/eleeveon-native-flight.exe --airport 0
```

Airport IDs: 0 Averon, 1–5 in the existing regional infrastructure order. `--approach` creates a controlled practice approach 6.5 km from the selected runway, 300 m above airport elevation, with the engine running. It is an explicit practice start, not a flight teleport in normal gameplay.

Controls: Y engine; O parking brake (stopped); U flaps; W/S throttle; arrows pitch/steer or bank; Space brakes; J flight hold; T 1/8/64x selected pace; Q cycle destination; L start/cancel auto landing; R nearest airport recovery (explicit reset); V switch camera; E close after stopping, parking and switching engine off; Esc close. On-screen controls use the same actions, including simultaneous contact IDs; desktop mouse is single contact. Native mobile adapters remain outstanding. Takeoff uses the existing aligned-runway 4x ground-roll criterion; high-rate airborne physics is bounded to normal substeps, not extrapolated 480/960x cruise. Automatic landing is available within the existing controller's 150 km search range; manual commands cancel it. After touchdown, the automatic controller holds the brakes until a manual command or engine change. Manual landing has no forced autopilot takeover.

Rendering: local spherical terrain sampling using existing geography and elevations, runway strips and markings, volumetric simplified light aircraft using its live attitude, chase and forward cameras, ground clearance, power, flaps, bank, vertical speed, destination distance and runway-entry bearing. This is not the complete legacy terrain/airport scene, aircraft catalog or HUD. Weather, wind, aircraft structure/traffic collision, audio, full map, accelerated long-haul pacing, boarding/disembarkation and saves are not migrated. No Android APK is in this package.

Next: 15P.8D aerospace, then 15P.8E shared application integration, navigation, audio and persistence. Mobile acceptance remains playable Zevotu with native touch controls.

## 15P.8G.1 update
T cycles 1/8/64/480/960x. Shift+T (or DESCENT button) toggles terrain-aware accelerated descent, with T selecting 8/64/480x during descent. J cancels hold/descent; manual inputs cancel automation. Actual delivered pace is calculated from simulated elapsed time, not just selection. The settled-cruise extrapolator uses bounded segments with sampled terrain, airport approach and weather checks; high rates depend on flight state and processing capacity. Weather is a procedural advisory and cruise-rate cap, not yet a wind-coupled or visually rendered weather model. Automatic landing remains calm-air and stops with engine off and parking brake applied. The legacy game is unchanged. See verification/FOUNDATION-15P8G1.md for tests.
