# Zevotu — Stage 13 planetary expansion

Baseline: 12G.4–12G.7 cumulative build fix, with all earlier required stages applied. Each package is a delta from the preceding accepted baseline. Preserve the existing 32 km² atlas, geography, assets, stories, buildings, units and all nine spacecraft profiles. Use SI physical units, stable IDs, deterministic seeds, offline operation, low RAM and bounded LOD/streaming. Never equate a theoretical globe area with generated or accessible terrain.

## Agreed specification and provisional layout
- Radius 6,100 km; constant reference density (mass about 5.24e24 kg; gravity about 9.40 m/s²); 24 h day; Hunu orbit 1.12 AU (approximately 433-day year for current stellar mass). Fifth orbital position, fifteen planets plus Lumera as home moon. Existing IDs remain fixed; new inner planets get IDs 8 and 9, six additional outer planets get IDs 10–15. Provisional orbital distances are not active physics. Names, masses, eccentricities and inclinations of all eight new bodies remain design work; validate orbital stability and travel feasibility before activation. Independent planetary phases; no permanently lined-up planets. Keep one authoritative simulation epoch and ephemeris for rendering, sky, routes, timing and fuel predictions. Never implement inclination as a display-only shift while guidance assumes the old coordinates.
- Surface area about 467.59 million km²; proposed 45% open ocean, 30% ice-free continental surface (including inland waters), 25% ice-covered surface (land or sea). Count categories once using area-weighted spherical samples. Seasonal ice overlays may vary separately. Six continents proposed; three initially inhabited, three mainly wilderness or ice. Existing 32 km² detailed atlas is the anchor of the primary continent. Provisional new regional budgets 16 km² each, 64 km² total detailed areas; this is not a cap on generated natural terrain. Natural regions need not be populated. No existing locations renamed or removed.
- Navigation: universe -> planet globe -> continents -> regional/city/street GPS, continuous zoom and pan, rotation/touchpad, search, waypoints, live tracking, geographic coordinates, routes, airport/port labels, schematic versus true scale where appropriate. World geography and detailed map must agree.
- Aviation: passenger and cargo flights between functioning airports, manual/assisted/automatic operation, great-circle navigation, wind/fuel/range checks, runway alignment, landing and taxi to terminals, meaningful optional cruise acceleration without teleport. Maritime routes and ports. Remote industries: mines, forestry/timber, hydro/geothermal/wind/solar, agriculture, scientific expeditions, tourism. Regional weather, snow, fog, storms, ocean waves, scenic clouds and sunsets, auroras tied to climate/stellar activity, consistent local sky and celestial positions. Diverse mountains, rivers, wetlands, forests, glaciers, deserts, volcanic landscapes.

## Ordered packages and acceptance gates
| Package | Work and acceptance gate |
| --- | --- |
| 13A | Independent stellar phases, shared departure-window calculations, numerical orbit stability; staged physical specification and great-circle geometry. Delivered in this package; active physical dimensions still unchanged. |
| 13B–C | Correct booster camera and world integration first: use booster position and its own clock, render ground/approach with same atlas, show actual pad/tower/arms, retain captured/landed physical vehicle, live map marker, ground observers and recovery facility collision. Never report capture without physical contact. Keep first-stage state progressing independently of upper-stage flight, including transfers. Include Starship crew access bridge, elevator, boarding, and tower inspection/refuelling with finite supply; keep craft suspended. Test all nine boosters and physical world view; fix F9 branch that currently excludes surface rendering. |
| 13D–E | Activate smaller planetary radius/density/gravity and atmospheric parameters from central source, calibrate terrestrial/aircraft dynamics, launch and deorbit, powered/chute/runway/tower returns, orbit geometry and Lumera. Test all flight/recovery profiles before proceeding. Existing local region remains metric, no asset shrink. |
| 13F–G | Activate fifth orbit and eight new planets (two inner, six outer) with stable IDs, fix all destination lists, arrays, materials, fuel tenders, orbital periods, transfer and sky calculations. Add validated eccentric/inclined ephemeris and trajectory targeting; retain circular approximation as tested fallback if necessary. Continuous common time and lunar position, no discontinuity on mission start/end. |
| 13H–I | Deterministic global continents, ocean and permanent ice; equal-area verification; preserve handcrafted atlas in regional patch. Hydrology, elevation, coasts, regional frames, coordinates and terrain collision continuity. |
| 13J–K | Spherical terrain streaming with camera-relative coordinates, seams/poles/antimeridian, cached chunks, bounded budgets, save seed/version, walk/drive/boat/fly across local boundaries. No invisible floors or fake land transitions. |
| 13L–M | Global GPS and universal navigation hierarchy, continuous zoom, rotation, touchpad alternatives, search, markers and routes; labels and maps sourced from same geometry. |
| 13N–O | Two additional developed regions, modular settlement layouts, functional airports, ports, roads, buildings, services and collision. Preserve 32 km² region and develop only bounded local areas. |
| 13P–Q | Intercontinental air navigation, physical takeoff/cruise/approach/landing/taxi, passenger and cargo schedules, ATC and fuel/range/weather. Scalable cruise time without skipped spatial travel. |
| 13R–S | Global maritime routes, vessels, ports, wave/weather effects, rescue and cargo operations. Regional resources and industries: mining, forestry, power, agriculture, logistics. |
| 13T–U | Climate zones, seasons, altitude and latitude, regional weather fronts, snow, fog, thunderstorms, wind and ocean waves. Correct relationship between insolation and climate; no claim that orbital order alone makes a planet cold. |
| 13V–W | Scenic atmosphere, realistic skies, auroras, clouds, sunsets, eclipse geometry and night sky, terrain/sky blending; adaptive quality, no excessive particles or hitching. |
| 13X–Y | Wildlife, forests, rivers, waterfalls, glaciers, research and tourism, natural resource distribution and industrial activities; settlements and transportation give gameplay purpose. |
| 13Z | Integrate remaining reusable spacecraft logistics (access platform, salvage, towing, hangar, assembly, refuel and relaunch), NPC aerospace traffic, persistence, career/mission history, interiors; complete outstanding prior requirements rather than discard them. |
| 13AA | Integration, test matrix and hardware verification: Windows UCRT64 build, full CTest with assertions enabled, actual graphical/physical continuity, memory/FPS/hitch measurements on target hardware, offline/save/reload and content coverage audit. Only then describe the actual navigable launch area. |

## Safety and regression rules
Keep existing safety limits and fuel accounting. Reject unreachable routes or unsafe trajectories rather than forcing success. Do not disable tests. Update test expectations only where an agreed specification or correct equation changes. Measure actual world radius/positions, route endpoints, fuel conservation, collision contact, velocity and time. Never promise full planetary accessibility from physics constants alone. Separate tests of mathematics, headless simulation, rendered behavior and actual Windows performance.

## 13A verification and known limits
- 13 targeted executables passed, compiled with GNU C++17, -O2 -UNDEBUG. New foundation test covers 36 stellar interception window checks and geodesics across antimeridian and antipodal endpoints. Orbital fuel test covers 14 journeys to home orbit; one return correctly rejects automatic descent while in safe orbit. Existing recovery tests: nine booster profiles, seven shuttle landings, six assigned crew modes, three Starship captures; no disabled tests. CMake configure/generate passed; 180 registered tests. The complete test suite and Windows graphical build have not been run in this environment (raylib unavailable).
- Independent phases are active for the existing seven stellar planets. Orbital shape remains circular/coplanar. Existing lunar transfer visual approximation remains; a continuous physically targeted lunar ephemeris is future work. New GPS routines and proposed radius/orbital layout are library foundations, not an active global map or physical migration. Booster rendering correction, full planetary geography and new airports are not yet delivered.
- The periapsis/apoapsis eccentricity calculation now uses the eccentricity vector to avoid cancellation near circular orbits; the existing centimetre tolerance in the orbital fuel test was preserved. Transfer planning test retains its phase residual assertion, extended to include the new initial phase difference.

## 13B–C implementation and verification
- F9 selects the booster using its independent mission clock and georeferenced contact position. The local renderer is selected below the existing 18 km mapped-region transition, including after capture. Physical landing deck, tower arms and booster mesh use the same position reference; local map and mini-map track the booster. Ground collision checks cover the booster facility's fixed deck and supports. Crew and booster simulation remain distinct, including accelerated transfer time, with bounded integration backlog.
- Starship: crew wait for recovery personnel, use E or Exit spacecraft, cross an access bridge, descend by lift, walk to ground exit, and use E at the lift entrance to reboard. The captured vehicle stays in the tower; the crew access route does not change vehicle position. Terminal services (Shift+E on ground or QUICK) include inspection, heat shield maintenance and finite depot refuelling. Tow, lowering and stack assembly remain subsequent work; booster servicing and relaunch not yet implemented.
- 15 planned stellar planet slots (Zevotu fifth, Lumera separate); no new planets or reduced radius activated in this package. Proposed outer orbital distances and stability require further validation.
- Seven targeted headless executables passed: global foundation, booster world, tower access, terminal service, terminal tow, marine recovery, Starship capture. The new booster test covers all nine profiles and independent clock, and the tower access test performs a full return followed by continuous exit/reboarding and fuel conservation. CMake configure/generate succeeded; 182 tests registered. No full Windows graphical build or complete CTest run in this environment. Check actual F9 view, facility collision, platform geometry, ground exit and map tracking on Windows.

## 13D–E interim release: GPS and recovery services
- A separate 24-satellite artificial navigation constellation uses six inclined circular orbital planes. Lumera remains the natural moon. Regional GPS maps calculate an ideal pseudorange position/clock-bias solution, report visible satellites and latitude/longitude, and suppress the fix in occupied tunnels. The existing map geometry, streets, rotation and zoom remain. The local Zevotu orbital map displays the satellite markers when paths are enabled. Receiver and orbital display use world calendar time; a continuous unified mission/calendar epoch remains outstanding. No terrain blockage or RF/noise modelling beyond the tunnel flag. Global map streaming and cross-continent navigation remain 13L–M work.
- Existing Starship bridge/lift and marine rescue are retained; tower exit blocked status and recovery readiness corrected. Capsule-land and vertical-pad crews can now request ground inspection, heat shield maintenance and finite refuelling at verified recovery sites; busy service prevents reboarding. Heavy-lift refuelling stops at finite depot exhaustion. Ground service state is implemented; detailed tanker visuals for non-runway craft and resupply/logistics remain to be developed.
- Candidate 6,100 km physics migration was exercised but not shipped: cargo capsule return and lunar transfer arrival failed regression tests. Existing 6,371 km active constants restored; proposed 6,100 km target remains unchanged. Never bypass those checks.
- Seven targeted executables passed: navigation satellites (1,872 ideal fixes, 7 minimum visible), land services (four actual returns), tower access, terminal service, marine recovery, assigned recovery and orbital fuel. CMake configure/generate passed, 184 tests registered. Raylib unavailable in this environment, so the Windows graphical build and full suite remain unverified.

## 13D–E follow-up: smaller radius activated
- The 6,100 km radius, equal-density mass, gravity, atmospheric scale height and aircraft physics have been activated. This supersedes the earlier radius holdback, not the remaining terrestrial/climate work.
- Fixed the lunar transfer endpoint rounding and cargo capsule terminal steering without bypassing fuel, range or safe-contact checks. See `Z13DE-RADIUS-MIGRATION-COMPLETE.md` for measured results and verification limitations.
- Next phase: 13F–G celestial catalog and orbital migration. The fifteen-planet system is still a target; seven existing stellar planets are active. Zevotu is not yet fifth and its 1.12 AU stellar orbit is not yet activated.

## 13F–G follow-up: fifteen active planets, circular baseline
- The agreed fifth stellar orbit and 15 planets are active. Stable IDs, orbital order and physical catalogue are shared across navigation, transfers, fuel tenders and destination selection. Lumera remains separate. See `Z13FG-CELESTIAL-CATALOGUE.md` for names, assumptions and tests. This supersedes the earlier seven-planet/1 AU status.
- 24 targeted tests passed, including 30 complete orbital round trips and 84 departure-window checks. Character, road and hydropower gravity use the active planetary constant. Windows graphics and full-suite rerun outstanding. Finish eccentric/inclined ephemeris and unified time before claiming 13G complete; no global terrain streaming yet.

## 13H–I progress
- Shared deterministic global geography, provisional six continent names/IDs and planned inhabited flags. Equal-area classification: 45.3550% open ocean, 29.7248% ice-free continental surface, 24.9201% permanent ice. Authored region preserved; common macro terrain data powers globe, orbital/transfer colour and survey. Preliminary rivers/lakes and elevations generated; physical spherical terrain streaming and collisions not yet enabled. Hold Ctrl+G, left-drag, Home to recenter. See Z13HI-GLOBAL-GEOGRAPHY.md for verification and limitations.
- 15 targeted headless tests passed; 185 registered CMake tests. Windows/rendered behavior remains unverified. Eccentric/inclined orbit solver and long-term stability validation remain open.

## 13J–K progress (partial)
- Deterministic fixed-resolution cube-sphere tiles, bounded local cache, camera-relative rendering and mesh-consistent contact sampling. Independent playable continental survey (Ctrl+Shift+G, 1–6, WASD/RMB, Esc). 30,000 movement steps, 48 tile crossings, 2,040 shared edge checks and 7,584 mesh contact checks passed. 186 registered tests. See Z13JK-TERRAIN-STREAM.md.
- Seamless handoff to normal gameplay, multi-resolution distant terrain, vehicle/aircraft/ship global travel and persistent world state remain outstanding. Windows graphical build unverified.

## 13J–K continuation / initial 13L progress (partial)
- Added bounded multiresolution distant terrain to the independent survey with shared cube-sphere coordinates, render-only edge skirts and near-first generation. Survey sites remember their location for the current session.
- Added the first browsable global GPS chart to the normal Cruise ground map (Tab, then G): geographic pan, zoom, player position, continent labels and great-circle waypoint distance/bearing; G returns to the unchanged street map.
- 188 registered tests, 3 targeted terrain/chart tests passed. Windows graphics, normal-world physical transition, persistent global exploration and full global route integration remain outstanding. See Z13JK2-DISTANT-TERRAIN-GPS.md.

## 13N–O.1 progress and aviation requirements
- Two 16 km² graded regional cores with shared airport/road/building layouts and walkable terrain survey previews; GPS search, detail and named destination markers. Existing 32 km² authored region unchanged. See Z13NO-CONTINENTAL-INFRASTRUCTURE.md. This is partial infrastructure, not fully operating airports or normal-world regional handoff.
- 13P–Q explicitly requires reciprocal scheduled passenger and cargo flights among all three airports, plus private free flight and automatic/manual operation with smooth override, continuous geographical travel, fuel and safe approach/taxi/disembarkation. Current civilian runway performance must be checked before long-haul service; do not conflate civil and aerospace runways. Complete remaining 13N–O traffic, ports and facility systems before claiming operational international network.
- Seven targeted headless tests passed, 190 registered; Windows rendering and full suite remain unverified.

## 13N–O.2 aircraft fidelity / version policy
- Permanent product name Eleeveon Worlds: Zevotu; releases use versions instead of replacement titles. Maintain save compatibility/migration policy. No version bump in this development package.
- Shaped existing light aircraft, cockpit and cabin views; reusable regional and cargo jet visual models; two parked-aircraft stands and timed ground-service previews in each new airport survey. No actual intercontinental flights or additional flyable classes yet. See Z13NO2-AIRCRAFT-FIDELITY.md.

## 13P.1 implementation — intercontinental cruise study

Added range-checked bidirectional passenger/cargo timetable proposals for three airport anchors, private coordinates and an isolated continuous airborne cruise preview with auto/assisted manual controls and fuel tracking. The existing aerospace runway is a shared-use planning candidate only; no change to actual airport traffic. Remaining 13P–Q work: aircraft-specific validated flight models, airport runway coordination, physical takeoff/approach/taxi, integrated global terrain and player/aircraft handoff, real timetables/boarding, private landing site validation, weather and refuelling, detailed aircraft interiors. No gameplay teleportation or automatic landing claim.

### 13P.2b continuation
Implemented checked stationary-apron departure, taxi, runway roll, initial climb, continuous cruise handoff, and survey-only parked aircraft exit/reboard at VHI/SVA. Twelve complete kinematic route previews and eight remote ramp exits passed. Actual aerodynamic flight, AVR shared-runway clearance and main-world handoff remain outstanding. See Z13P2B-DEPARTURE-RAMP-PREVIEW.md.

### 13Q.1 — Flight presentation continuation
- Read-only 3D chase, cockpit and cabin views with geographic terrain; GPS remains accessible via F7. Existing departure and arrival simulation unchanged.
- Six targeted headless tests passed. Full graphical build and complete 195-test suite remain unverified.
- Next: actual aerodynamic controller, continuous main-world regional handoff, airport operations and disembarkation. Do not claim preview as full intercontinental gameplay.

### 13Q.2a — Force-based cruise continuation
- Four aircraft-specific point-mass lift, drag, thrust, fuel mass, bank and flight-path controllers now drive cruise; assisted manual throttle and stall/overspeed warnings. Existing departure/arrival remain kinematic. See Z13Q2-CRUISE-AERODYNAMICS.md.
- Next: aerodynamic departure and arrival, direct control surfaces, engine-out handling, main-world aircraft/player handoff, airport traffic, schedules and disembarkation. Do not equate the independent preview with ordinary intercontinental gameplay.

### 13Q.2b continuation
- Force-based take-off roll and braking, flap-dependent speeds and guided final speed/flare are integrated. Guided climb and vertical glide path, manual surface control, go-around and wind remain outstanding. See Z13Q2B-RUNWAY-AERODYNAMICS.md.

### 13Q.2c partial delivery
Engine-off and fuel-exhausted cruise motion, direct pitch, provisional speed-limited flap controls and glide-range indication implemented. Seven targeted headless tests passed. Go-around, emergency touchdown, crosswinds, full manual runway controls and live-world handoff remain open. See Z13Q2C-EMERGENCY-CRUISE.md.

### 13Q.2d continuation
- Screened diversion airport selection, eligible go-around climb and retry, actual engine-off surface contact and conditional emergency runway braking implemented in the independent preview. Eight targeted tests passed; 199 registered. Four emergency stopping tests start at seeded contact states, not complete engine-out approaches. See Z13Q2D-FLIGHT-SAFETY.md.
- Remaining: complete engine-out approach/flare, crosswind and direct runway controls; main-world airport integration, traffic coordination and operational scheduled flights. No claim of graphical verification or full regression coverage.

### 13Q.3b — Connected aircraft assignment and ramp service
- Pre-boarding profile assignment at the existing Averon stand, type-specific ramp geometry, locked aircraft identity through connected flights; verified cargo and private-jet round trips. Private propeller range remains insufficient for existing intercontinental routes.
- Optional timed inspection and finite route-based fuel service during onward planning. Cancellation preserves delivered fuel; dispatch reuses it without double charging. No animated truck or persistent fleet yet. Ten targeted tests pass; 201 registered. See Z13Q3B-RAMP-SERVICES.md.
- Next: operational schedules, runway/stand coordination and expanded private routing; retain incomplete manual runway and emergency approach work for follow-up.

### 13T.1 update
Hunu is the official stellar name; the fifteen-planet catalogue and 1.12 AU home orbit remain unchanged. Seasonal, local solar-time and regional weather sampling are implemented in the independent continental, aviation and marine views. Weather-driven vehicle forces, worldwide clock synchronization, physical snow cover, cloud geometry and lightning remain future integration.

### 13W.2 / 13X.1 — Volcanic terrain and hazard preview
- Hunu's existing sky model and orbital catalogue are retained. Two provisional Theryn volcanic sites (Mount Varo and Mount Kera) add deterministic crater relief and geothermal shading to shared spherical terrain. Four searchable GPS entries cover vents and research lookouts; orange map markers are displayed at regional zoom.
- In the independent continental survey select V or K for the respective lookout; walking into or deeper into a hot exclusion zone is blocked while retreat remains available. Simulation time drives unrest, eruption, cooling and dormancy cycles; stylized ash plumes follow local wind and reduce terrain visibility. Tremor is a readout, not a structural earthquake model.
- Eruption cycles are fictional gameplay parameters, not geological predictions. No lava-flow physics, aircraft ash ingestion, damage, deformation or persistent deposits. Unified astronomical clock and advanced atmospheric rendering remain unfinished. Windows graphical compile and performance are unverified.
- New geology test plus nine existing targeted headless executables passed. CMake configured 214 tests; complete suite not run.

## 13Z.1c and Niiman lore
- Niiman replaces Nima (formerly Tavorek), stable body ID 3, at 1.65 AU. See WORLD-LORE-NIIMAN.md for proposed naming history, story concepts and design constraints. Only the name is confirmed canon; the narrative proposals are not gameplay or established history.
- Starship landing-burn evidence and visible nozzle exhaust; onward ground carrier transfer to launch-side assembly bay. Mechanical stacking and relaunch remain pending. See Z13Z1C-NIIMAN-LANDING-BURN.md.
