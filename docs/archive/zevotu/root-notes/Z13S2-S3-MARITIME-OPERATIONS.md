# Stage 13S.2–S.3: Coastal maritime operations foundation

Cumulative update over Stage 13R.4b–S.1. The original developed region, spacecraft rescue boats, and all previously delivered packages are retained. New facilities exist on the first and second offshore islands within Averon; they are not yet intercontinental ports.

## Use
- Cruise mode: Ctrl+Shift+G, then 0 for marine survey.
- 8: 38 m coastal passenger ship; 9: 54 m coastal cargo ship; 0: 12 m fishing vessel (after opening marine survey selection).
- W/S thrust, A/D helm; N plans the other island port when within 15 m of a berth and stopped. N again cancels the active route; manual helm or thrust cancels automatic mode. Automatic mooring requires distance <8 m and speed <0.35 m/s. No position snap is used. Docking is an offshore mooring zone, not a gangway or alongside collision model.
- Tab then F: search `Averon Island Passenger Port`, `Averon North Island Cargo Port`, their named approaches, or `Averon Coastal Fishing Ground`.
- Fishing vessel: manually navigate within 250 m of the fishing ground and slow to <=1 m/s. F deploys/retracts nets. Catch is finite (initial 1800 kg stock, 240 kg hold, 0.12 kg/s simplified rate). U unloads at a port within 10 m at <=0.35 m/s. Stock, hold and landed mass are conserved in the survey session. Catch is not yet connected to the economy or the rendered creature population. No sales or revenue are credited. No persistence across game restarts.
- T changes travel rate; H sonar; Esc returns to main gameplay. Existing submarine and river controls remain.

## Engineering
- Conservative vessel-specific hull margins and minimum water columns. Pier decks/supports share geographic origins with collision volumes. Larger ship clearance checks sample four hull-edge points. Three-leg route uses great-circle interpolation and verifies water/obstacles every 15 m at planning time; physics substeps recheck obstacles, shoals and depth. Throttle and helm steer against local current. Finite battery and energy-dependent propulsion retained. No simulated full hydrostatic stability or cargo loading mass model.
- New ports use long shore-connected piers and marked offshore berths; passenger/cargo hulls use lightweight primitive geometry. Fixed water geometry is reused. Route is local to these two island ports.
- Numerical verification: six connected route legs (three ship profiles, both directions) plus fishing vessel return/unload, GPS coordinates, 14 port structures, no teleportation, conservation of catch and energy. 12 selected CTest tests passed (including 11 previous regressions). CMake registers 209 tests; complete suite not run. No raylib installed in this test runtime, so graphical code, Windows build and FPS not verified.
- Pending: alongside docking, physical boarding/disembarkation, interiors, schedules, freight manifests and loading, economic integration, persistent fleets, main-world and intercontinental maritime travel, remaining airport expansion, and climate/geology work.
