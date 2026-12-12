# Phase 15P.8F.2 — native interface and gameplay presentation restoration

This is a partial parity increment, not the full 15P.8G migration. The existing Raylib game and its assets are unchanged in this increment.

## Implemented
- MAP -> F / Search Places: case-insensitive substring search of the six airport names/codes and authored Averon named places. Arrow keys, Enter and mouse selection. Ground-place destinations provide a direct geographical bearing/distance and minimap indicator, not turn-by-turn road routing. Flight search is restricted to airports. Selecting a destination does not teleport the player.
- Ground checkpoints v3 store the selected place name; v2 remains readable. Active flight/space mission saves are not supported yet.
- F2 switches minimap north/heading orientation; F7 cycles four ground views and five aircraft views. H hides/shows the persistent shared landing advisory. Existing V flight-camera control continues to work.
- Native aircraft instruments include heading, indicated airspeed, altitude in feet, vertical speed, pitch and approximate simulated/play-time arrival estimate. Existing landing guidance and terrain/bank/low-energy warnings are used without applying a recovery or flight-control command. ETA is an estimate and actual elapsed time can differ. Weather inputs are still simplified.
- Regional airport taxiways, aprons, roads and structures use the same infrastructure definitions in airborne and ground views. This is not complete terminal/city visual parity.

## Build and verify
From repository root, configure with `-DELEEVEON_BUILD_WORLDS=OFF -DELEEVEON_BUILD_NATIVE_GRAPHICS=ON -DELEEVEON_BUILD_NATIVE_AUDIO=ON`, build `eleeveon-native-journey`, and run from the root. The tests ran with the existing Linux CMake build `/tmp/p8cbuild`, Mesa OpenGL 3.3 under Xvfb, including the native framebuffer tests: 32/32 CTest entries passed. Extended tests cover search, no teleport on selection, v2/v3 checkpoint compatibility, camera switching, landing-guide visibility and the existing all-airport takeoff/landing tests. The search panel and four ground views were rendered in the journey smoke test. No Windows build or real GPU/phone test was performed.

## Outstanding
Complete original HUD, full GPS routing and place catalog beyond Averon, all eight legacy flight camera modes, original 480x/960x cruise and fast descent, full weather/time, continuous audio, terrain/vegetation/model detail, tunnels, interiors, other original gameplay, full active mission saves, planetary exploration and refuelling. Keep the original game as compatibility reference. Next: continue 15P.8G in tested increments; do not mark full native parity complete prematurely. Android APK remains a subsequent milestone.
