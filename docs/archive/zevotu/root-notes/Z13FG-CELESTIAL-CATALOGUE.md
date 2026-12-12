# Stage 13F–G — Active fifteen-planet catalogue (circular transfer baseline)

Apply the cumulative package over 12G.4–12G.7 with earlier prerequisites. It includes all delivered Stage 13A–E files, superseding earlier copies. No asset directories or builds are included.

## Active physical specification
Zevotu radius 6,100 km, gravity derived from its equal-density mass. Hunu has its existing Sun-like gravitational parameter. Zevotu now orbits at 1.12 AU (approximately 433 days), fifth from Hunu. The circular orbit model gives 79.72% of Earth-equivalent incident flux if Hunu's luminosity is Sun-like. This is not a climate simulation. Lumera (ID 7) remains the home moon, separate from the 15 stellar planets.

| Order | Name | Stable ID | AU |
|---|---|---:|---:|
| 1 | Orveth | 0 | .30 |
| 2 | Iravon | 8 | .45 |
| 3 | Kasoa | 1 | .65 |
| 4 | Veyra | 9 | .85 |
| 5 | Zevotu | 2 | 1.12 |
| 6 | Niiman | 3 | 1.65 |
| 7 | Kavoran | 4 | 5.2 |
| 8 | Seravon | 5 | 9.5 |
| 9 | Velthar | 6 | 19.2 |
| 10 | Otheryn | 10 | 29.5 |
| 11 | Nivarek | 11 | 43 |
| 12 | Asteron | 12 | 61 |
| 13 | Thalvek | 13 | 87 |
| 14 | Eryndor | 14 | 125 |
| 15 | Vaelith | 15 | 180 |

Niiman is the confirmed sixth-planet name (formerly Nima and Tavorek). See WORLD-LORE-NIIMAN.md for provisional fictional history and narrative concepts. The other creative physical specifications remain provisional. The farthest orbital radius makes the system unusually wide. Long-term N-body stability is not established.

## Changes
- One central physical catalogue and stable orbital order, with independent orbital phases and derived display periods. Map and transfer planner use the same circular orbits. The system map fits the expanded range using its existing logarithmic schematic scale. Labels/hit-testing cover all bodies. The destination computer shows 14 other planets plus Lumera in two columns, with fuel requirements, travel times, navigation by arrow keys or clicking, and Y orbital refuel.
- All 16 bodies have bounded finite fuel-tender inventory and valid orbital capture/return indices. Materials and survey condition tables cover the new bodies. Gas/ice giants do not have a solid landing surface. Physical landing/ascent beyond Zevotu is still limited to Lumera; other surface survey modes are not physical descents. The transfer solver is an idealized circular coplanar patched-conic model with impulsive burns and capture, not a full finite-thrust or N-body simulation.
- Shared Zevotu gravity now used for character falling/jumping, road vehicle grade, rolling resistance and grip, and hydro generation. Character jump impulse intentionally changed from 12 m/s to 3.8 m/s for more human-scale jumps (ideal height about .77 m). Water movement remains a simplified gameplay model. Original atlas size unchanged.

## Verification on reconstructed source
24 targeted C++17/O2 headless executables passed with assertions active: celestial_scale, transfer_planning, transfer_preview, surface_survey, z13_global_foundation, z12_orbital_fuel, z26mn_transfer_geometry, vehicle_physics, hydro_power, transfer_execution, z29_transfer_pacing, z28_transfer_scene, z13_navigation_satellites, z11_all_boosters, z12_assigned_recovery, z12_starship_capture, character_physics, aircraft_physics, posture_headroom, character_clearance, vehicle_controller, vehicle_suspension, z30_shuttle_approach, z12_lunar_landing. Expanded existing test loops to cover the full catalogue. 84 phase-interception checks across outbound/return legs and epochs; 30 refuelled outbound-and-return missions to home orbit (two carriers, 15 destinations); all nine booster profiles; existing shuttle and Starship scenarios. Existing Tavorek transfer-duration expectation updated to its new physical orbit. No test disabled. CMake configure and generation succeeded; 184 tests registered. Full suite not rerun for this package; Windows graphical build not performed (Raylib absent in this environment). Test counts refer to observed headless tests, not graphical verification.

## Remaining
Complete 13G: physically consistent eccentric/inclined transfers, common mission/calendar time, continuous lunar ephemeris and local sky agreement. No decorative false trajectories. 13H–I: global continent, ocean, ice and hydrology generation. 13J–M: spherical streaming and full GPS hierarchy; the existing regional GPS remains. All future settlement, air/maritime, industries, climate, sky, recovery logistics and persistence phases remain. Actual Windows camera/UI and performance must be tested.
