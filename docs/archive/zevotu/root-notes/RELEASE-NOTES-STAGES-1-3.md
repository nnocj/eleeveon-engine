# Labadi staged refactor — 2D gameplay foundation and road/building improvements

## Changes
- Extracted initial shared systems into src/core, src/movement, src/interactions, src/ai, src/physics, src/missions, src/economy, src/environment, src/social, and src/world.
- Added reusable movement, deterministic AI scheduling, inventory operations, purchase/balance rules, interaction range, collisions, road path smoothing, road-width and connectivity diagnostics.
- Preserved original two-island landmass, five smaller islands, assets, cover, roads CSV, characters and story content.
- Road curves receive smoothed segments and filled joins. These are **visual improvements**, not finished traffic intersection controls.
- Generated urban buildings once on atlas load with unique IDs, road exclusion clearances and building-building separation.
- Player movement respects building collision and can slide against building outlines.
- Added CBD high-rise towers (16–64 floors, approximate height recorded) and waterfront apartments while retaining current 2D building art.

## Not yet complete
- Fully navigable vehicle interchange graph and right-of-way controls, signal operation and responsive vehicle collision AI.
- Vertical 3D building geometry and interiors; the 2D sprites represent heights symbolically.
- Engine-independent persistence of every new building or an Unreal import converter.
- Reliable automated atlas graphics tests on Windows. This release was not run on the user's actual Windows device.

## Install
Back up your project and saves. Extract `labadi-project` contents over the existing folder. In MSYS2 UCRT64 run `bash make-windows-release.sh`, then use release/Labadi/Install-Labadi.bat.
