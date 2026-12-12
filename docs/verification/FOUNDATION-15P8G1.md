# Phase 15P.8G.1 — native civil-flight parity increment

## Delivered
- All five original pace selections, including 480x and 960x; shared bounded cruise propagation and sampled terrain checks, approach handoff, work budget, actual delivered pace display.
- Shift+T and DESCENT button enable/cancel the shared terrain-aware accelerated descent logic. T selects 8/64/480x during descent; pilot input cancels automation. Manual down remains throttle-independent.
- Regional procedural weather summary and visibility displayed; hazardous weather caps cruise to 480x or less. The weather field uses the flight-session elapsed clock (not yet shared planetary calendar). Wind forces, weather visuals and weather-aware landing remain unimplemented; existing calm-air auto landing is retained.
- Automatic landing stops with engine off and parking brake applied. Windows/Linux adapters recognize Shift; standalone flight input also forwards guidance/descent edges.

## Verification
- Existing Linux native CMake build rebuilt; 32/32 CTest entries passed under Xvfb with Mesa OpenGL 3.3.
- Extended native flight regression took off from Averon, manually climbed to 2200 m, engaged hold, verified all five pace selections and actual delivered 480x and 960x during settled cruise, checked elapsed-time accounting, accelerated descent, manual throttle independence and Shift+T mapping. All 12 takeoff/landing runway direction pairs and the six journey landing-to-ground transitions still passed.
- The legacy Worlds game, assets and original HUD are unchanged. Windows compilation, physical GPU performance and actual mobile devices have not been tested. Delivered speed is hardware/state dependent.

## Remaining
This is not full parity: complete original visual presentation, detailed terrain/vegetation, tunnels/interiors, continuous environmental audio, actual wind and weather effects, all original flight cameras, active mission saves, planetary surface exploration and refuelling remain outstanding. Continue 15P.8G in increments before final native compatibility and playable Android packaging.
