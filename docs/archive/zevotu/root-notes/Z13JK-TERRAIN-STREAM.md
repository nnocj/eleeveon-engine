# 13J–K: spherical terrain streaming foundation and survey

This cumulative update adds a bounded, deterministic, cube-sphere terrain mesh and a separate playable survey mode. The original 32 km² atlas, its physical terrain, recovery locations and normal game state are not replaced by this mode. All 15 planets, Lumera, and the artificial GPS constellation remain in the previous package.

## Try the survey

In Cruise mode, while on foot and outside menus, tunnels and active transport/servicing panels, press **Ctrl+Shift+G**. Press 1–6 to select a continental survey site. Use WASD/arrow keys to walk, hold the right mouse button and drag to look, and hold left Shift to run. Esc exits to the original player location. This is an independent preview, not an in-world teleport or travel mechanic. Normal world ticking and ground servicing are paused while the survey is open. No survey progress is saved as the main character's position.

## Technical foundation

- Cube-sphere face addresses, shared integer edge samples, double-precision body-fixed positions, and a local tangent camera frame.
- Fixed level 15, 16 subdivisions per tile edge, 289 samples and 512 triangles per tile. No planetary-size memory allocation. A maximum of 9 resident tiles (2,601 vertices / 4,608 triangles), one new tile generated per update, deterministic regeneration. Generation is synchronous and budgeted, not a background worker yet.
- Collision height intersects the same mesh triangle as the renderer. Movement stops at missing tiles, non-solid water, authored-region boundaries, and slopes exceeding the configured limit. Coarse shoreline classification is conservative. Land and permanent ice are walkable in this survey; water is a surface proxy, not swimming or bathymetry.
- Terrain colors, elevation and climate values derive from the existing shared planetary geography. GPS readout uses the ideal pseudorange receiver and calendar epoch, not fabricated coordinates.

## Verification

New headless test: 2,040 shared edge vertex comparisons across all six cube faces; 7,584 mesh collision vertex checks; 30,000 accepted movement steps with 48 tile-boundary crossings across all six continental survey sites; cache budget, missing-tile handling, authored-region flag and water blocking checks. Six other geography/navigation tests were compiled and run, plus six unchanged recovery/transfer regression executables rerun. CMake configures with 186 registered tests. Full suite not rerun. Raylib is absent from the Linux test environment: the Windows graphical build and survey gameplay are unverified.

## Remaining

Full intercontinental gameplay, aircraft and ship routes, physical handoff between the existing authored atlas and streamed terrain, continuous global GPS zoom, distant multi-resolution terrain, detailed drainage and water physics, world persistence, and graphics performance validation are still required. The survey has finite local draw coverage and is not yet a seamless planet-wide normal game world.
