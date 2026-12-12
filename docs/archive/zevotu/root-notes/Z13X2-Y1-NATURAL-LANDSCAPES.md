# Stage 13X.2–Y.1: natural landscape and geothermal previews

Apply cumulatively over the same Stage 12 baseline as the preceding Stage 13 package. Hunu and all previously delivered paths are preserved. 

In Cruise mode, Ctrl+Shift+G opens the survey selector. F opens Norlith Cedar Forest; I opens Iskarya Blue Ice Glacier; H opens Theryn Varo Hot Springs; J opens Theryn Kera Geyser Field. V and K retain the previous volcanic lookouts. Tab/F searches the GPS catalogue when exploring. These are separate survey environments, not ordinary travel or teleport destinations.

- 100 anchored procedural tree instances and 24 ice-ridge visual instances, with nearby-distance culling. No tree or ice-mesh collisions, forestry or glacier motion yet.
- Two geothermal site previews: illustrative pool, steam, geyser jet. Three-minute geyser cycle with an 18-second eruption window, max 14 m. No fluid, thermal injury or geothermal reservoir simulation.
- Two bounded downslope lava paths (81 points each, sampled at 35 m). The active length increases over the eruption window, then remains during cooling until the cycle becomes dormant. Entry protection uses proximity to active samples; no fluid flow, damage, deposit accumulation or terrain deformation. The path begins at the outer crater rim, not a physically modeled magma vent. 
- Local tremor signal helper is provided but not wired to structural damage or camera shaking.
- The four sites are searchable using actual geographic positions and terrain elevations, and are labelled at regional map scale. Site names, dimensions and cycles are provisional.

Verification: compiled and ran test_z13_natural_landscapes plus ten existing targeted regression executables (global geography/navigation, terrain stream/LOD, volcanic geology, regional weather, marine sites, weather hazards, celestial sky, departure preview) with g++ C++17 -O1 and assertions enabled. All eleven passed. CMake configured with 215 registered tests. The full suite, Windows graphics, visual appearance and frame rate were not verified (raylib unavailable in the headless test environment).

Next: terrestrial wildlife, ecosystem behavior, natural resources and eventual persistent world integration. Complete unfinished atmosphere/time synchronization, terrain/vehicle integration and airport/maritime work before claiming a seamless release.
