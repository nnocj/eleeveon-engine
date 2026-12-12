# Stage 13Y.2–Y.3 — Terrestrial ecology and resource foundations

Cumulative over 13A–13X.2–Y.1; apply to the existing project root. The Hunu catalogue, original region, aerospace, aviation, marine and weather features are retained.

## Playable survey additions

In Cruise mode, Ctrl+Shift+G opens the survey menu. F selects Norlith Cedar Forest, M selects Velora Iron Ridge and A selects Sorevia Coastal Grain Farm. Walk with WASD or arrows. Hold R within 8 m of a tree or 12 m of a mineral/grain work point to collect the local resource. U at the marked site centre unloads the carried resource into the survey's shared storage ledger. Tab then F opens GPS search. Search for Velora Iron Ridge, Sorevia Coastal Grain Farm, Iron Ore Collection Point and Grain Harvest Point. The work-point and site-centre positions are distinct.

36 geographically anchored wildlife instances (8 deer, 10 hares, 18 birds) follow bounded paths across the forest, mineral and agricultural surveys. Their locations are sampled from the shared geographical model. Rendering is limited to 24 nearby animals; this is simple procedural scenery, not a complete ecological or AI simulation.

Resource inventories: iron ore 180,000 kg, grain 2,400 kg, forest biomass per tree based on tree height. Collection rates are provisional game values. Carry capacity 50 kg. Forestry retains at least 65% of each initial tree biomass; regrowth restores up to 0.8 kg/tree/simulated day. Grain regrowth up to 45 kg/simulated day, capped by the initial field capacity. Iron is finite and does not regenerate. The resource inventory is session-local, pooled at storage, and advances with active walking-survey elapsed time. No new save format, mining machinery, manufacturing, commercial logistics, or real-world resource extraction model. Resource carrying is not integrated with main-world inventory; the survey is a separate preview. Wildlife and resource geometry are simple and visual-only.

## Verification

GCC C++17 headless compilation/execution passed for terrestrial_ecology, natural_landscapes, global_navigation, terrain_stream, volcanic_geology, regional_weather, global_geography, marine_sites and departure_preview (nine test executables). New ecology test validates 9,972 raw and resolved wildlife positions, two new sites and GPS work points, mass conservation, proximity and carrying limits, regrowth and finite ore. Existing departure test covers 12 flights. CMake configuration succeeded and registered 216 tests. Full suite and Windows/raylib graphical build not run. Actual FPS and appearance unverified.

## Remaining

Resource transport, industrial processing, agricultural seasons, richer wildlife behaviour, physical scenery collision, save persistence, full integration and the intelligent multimodal navigation stage remain outstanding.
