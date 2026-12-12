# Eleeveon Worlds: Labadi — Development roadmap
**Checkpoint: 29 November 2026 | Stage 08 foundation + directional shadow increment**

## Product vision
A fictional two-island African open world for entertainment and meaningful personal and societal development. English- and French-dominant islands, with Ga and Twi and other regional languages, combine compact urban districts with rural settlements, beaches, forests, farms and mountains. The first release should be small, polished and responsive rather than geographically huge. PC/controller first; console later. The reusable C++ engine and future Studio are separate long-term engineering goals.

## Verified baseline
Stages 01–07E: user reported Windows build 77/77 and 28/28 tests; game opened and vegetation improved. Stage 07F: user reported successful operation after modularization. These reports do not certify every gameplay feature. Stage 08 is a partial graphics foundation, pending Windows graphical acceptance.

| Stage | Deliverable | Status |
|---|---|---|
| 01 | 3D foundation, cameras, terrain, character physics | Baseline |
| 02 | Sky, time and map | Baseline |
| 03 | Roads, junctions, grades, bridges, minimap | Baseline |
| 04 | Buildings, selected interiors and services | Baseline |
| 05 | Vehicles, driving and traffic | Baseline |
| 06 | NPC geometry, movement, schedules, dialogue and population | Baseline |
| 07 | Vegetation, farms, street objects, weather, assets, LOD and renderer split | Baseline |
| 08 | Graphics profiles, shader water, terrain sunlight and contact-shadow foundation | Partial; Windows acceptance pending |
| 09 | Advanced physics, collision, animation and navigation | Planned |
| 10 | Spatial audio, music, ambience and voice | Planned |
| 11 | World interaction, inventory, objects, buildings and activities | Planned |
| 12 | NPC planning, relationships, commitments, memory and navigation | Planned |
| 13 | Personal life: needs, accommodation, skills, careers and finances | Planned |
| 14 | Economy: jobs, businesses, production, trade and transport | Planned |
| 15 | Community development: sanitation, infrastructure and public services | Planned |
| 16 | Law, crime, institutions and governance with consequences | Planned |
| 17 | Mission engine, evidence, branching dialogue and persistent consequences | Planned |
| 18 | Good Boy (Torman), Bad Boy, Adventure (Bruku), Cruise/free play | Planned |
| 19 | Configurable education: subjects, grade levels, NaCCA indicators, languages | Planned |
| 20 | Eleeveon Worlds Studio: world, mission and asset editing tools | Planned |
| 21 | UI, accessibility, controller support, save migrations and polish | Planned |
| 22 | Release testing, packaging, performance targets and distribution | Planned |

## Stage 08 remaining work
Real shadow maps and occlusion; GPU lighting for world geometry, point/spot lights and interiors; water reflections/refraction; PBR material and texture pipeline; batching/instancing, spatial culling and measured profiling. Existing CPU lighting and fog remain. Current shader affects ocean only; contact shadows are approximate, not geometry shadows. Graphics profiles are runtime-only. No new external art assets are required.

## First release priorities
One compact, polished settlement and surrounding nature; convincing movement, driving, interactions and responsive NPCs; a bounded Torman investigation with player-driven trust and suspect lists; Cruise free play; a small functioning economy and selected learning challenges. Bruku and Bad Boy can follow when the core is reliable. The wider two-island world and Studio should grow incrementally. This release prioritization is proposed, not a fixed commitment.

## Pause and resume checklist
1. Back up the verified Stage 07F source and saves before applying Stage 08.
2. Build and run all tests; verify all graphics profiles, day/night, rain, ocean, walking and driving. Record FPS and frame time (F6). If shader fails, use Low (F10 cycles profiles).
3. Record Windows results and commit the accepted checkpoint. Keep a separate backup of source and assets. Do not treat core tests as GPU validation.
4. On resumption, finish Stage 08 outstanding effects before Stage 09. Keep low-spec fallback and regression tests at every stage.

## Build commands (MSYS2 UCRT64)
```bash
cd /d/eleeveon-worlds-labadi
cmake -S . -B build-ucrt -G Ninja -DCMAKE_CXX_FLAGS="-O0 -g0 --param=ggc-min-expand=10 --param=ggc-min-heapsize=4096"
cmake --build build-ucrt --parallel 2
ctest --test-dir build-ucrt --output-on-failure
./build-ucrt/labadi.exe
```
If memory pressure returns, use `--parallel 1`. Keep the internal A: paging file and free space on C:. No disk partition changes are required.

## Stage 08 graphics increment
High/Ultra enable approximate planar player shadows projected away from the sun. Medium and above use view-dependent ocean tint (Fresnel approximation), not actual reflections. Low retains the original fallback. Projected shadows may clip on uneven terrain; real shadow maps remain outstanding. Windows graphical compilation and visual acceptance are pending. The graphics configuration unit test was compiled and executed independently.

## Stage 08 local lighting increment
Medium and above add finite-radius warm interior lighting to nearby public building surfaces and furniture, and height-aware headlight cone attenuation. Low retains the earlier CPU headlight approximation and ambient furniture lighting. Interior lamps are always active in eligible detailed interiors; no switching or occlusion yet. This is CPU per-object shading, not GPU per-pixel lighting, and may leak through walls. Full GPU lighting, shadow maps, PBR, reflection/refraction and instancing remain outstanding. Added tests cover finite radius, cone direction, vertical attenuation and color saturation. Windows graphical verification remains required.

## Stage 08E material foundation increment
High/Ultra use six lazily generated 64x64 grayscale surface textures for nearby detailed building boxes (plaster, concrete, metal, wood, glass and roof). Existing lighting tint is preserved. Low/Medium retain solid cubes; texture allocation failure falls back to solid cubes. Textures are released on scene unload. Roughness and metallic metadata are defined for future shaders but not yet consumed by a PBR shader. No external assets required. Roof triangles, roads, vegetation and imported models are not yet textured by this increment. UVs span each face once; world-scale tiling and normal maps remain outstanding. CPU material and quality tests passed independently; Windows graphics build, visual verification and performance measurement remain pending. Next: Stage 08F culling and profiling, then outstanding advanced GPU effects.

## Stage 08F optimization increment
Conservative sphere-based camera frustum rejection for global buildings, fleet vehicles, traffic and pedestrians, supporting perspective and orthographic cameras. Existing actor distance limits remain. F6 reports rejected versus considered objects (not draw calls). No changes to simulation or collision. Terrain, roads and vegetation are not frustum culled in this increment. CPU graphics tests cover front/behind, side boundaries and orthographic visibility. Windows build and visual checks across all six cameras are required; no measured FPS improvement is claimed. Spatial indexing, batching, GPU instancing and advanced GPU effects remain outstanding.

## Stage 08G.1 — GPU directional material shading
High/Ultra textured building cubes now use a shared normal-bearing mesh and GLSL directional diffuse shading, with a default shader fallback. Existing CPU lighting remains. This is not shadow mapping or GPU local lighting. Windows graphical build and visual verification are pending; graphics math test passed. Next: depth shadow pass, receiver integration, GPU point/spot lights, and profiling. Low/Medium retain existing rendering.

## Stage 08G.2 — experimental local GPU shadow map
High/Ultra allocate a 1024/2048 square color-encoded depth render target with hardware depth testing. A sun-facing orthographic camera renders nearby building, vehicle, pedestrian and tree proxies; terrain samples the map with nine-tap filtering. Low/Medium retain previous rendering. Only terrain receives this experimental map; roads, building surfaces and imported meshes do not yet receive it. Proxy silhouettes are approximate and vehicles are axis-aligned. The local coverage is 160 metres across, centered on the player; no cascades or terrain self-shadowing. Existing projected shadows remain. Shader compilation, texture sampling, visual quality and frame cost require Windows verification; no graphical build was run here. Existing standalone graphics mathematics test passed. Next: validate this pass, extend receivers and then GPU point/spot lights.

### 08G.3 — Local GPU lighting prototype
High/Ultra textured building meshes now receive up to eight camera-nearest point/spot lights from street lamps and fleet headlights. World-space positions and transformed normals support per-fragment attenuation and cone filtering. Existing CPU lighting remains, so overlapping illumination can be brighter than intended. Terrain, roads, actors and imported models retain their prior lighting paths. GPU compilation, visual validation and performance remain pending; no claim of completed full-scene lighting.

### 08H — analytic water optics prototype
The global ocean shader now uses world-space waves, analytic wave normals, Schlick Fresnel, sky-color reflection, sun glint, and approximate refracted-ray absorption using a water index of 1.333. Medium uses simplified sky blending; High/Ultra enable the fuller optics calculation; Low remains a solid plane. No additional render targets or assets are required. This is not scene reflection or screen-space refraction: buildings and terrain are not reflected, submerged geometry is not sampled, and local rivers/pools are unchanged. Existing graphics mathematics test passes; Windows build, GLSL execution, visual and performance validation remain outstanding. Next: 08I material shading, then 08J optimization and 08K verification. Full scene water reflections/refraction remain outstanding.

### 08I — PBR-inspired material prototype
High/Ultra detailed building cubes now use GGX distribution, Schlick Fresnel and Smith-style geometry terms with existing material roughness/metallicity, direct sun and local lights. Six lazily generated 64x64 normal textures derive from periodic finite differences of procedural height samples; glass uses a flat normal. Derivative-based tangent frames avoid additional mesh attributes. Normal textures are released at shutdown; failed allocation uses geometric normals. Low/Medium remain unchanged. Ambient illumination is approximate; existing CPU tint is retained, glass is opaque, and no environment BRDF, image-based lighting or full-scene PBR is implemented. CPU graphics tests including all normal texels, wrapping and flat glass passed. Windows graphical build, GLSL execution and visual/performance validation remain pending. Next: 08J spatial partitioning and instancing, then 08K regression.

### Stage 08J.1 — Static environmental spatial partitioning
- Added a reusable 64-metre spatial grid, built once alongside existing immutable environmental site caches.
- Natural sites, vegetation (including shadow casters), and street furniture query nearby cells before existing exact distance/LOD checks. Original iteration order is retained.
- Tested candidate completeness against brute force across 10,000 points, including negative coordinates and cell boundaries; existing graphics math assertions also pass.
- GPU instancing, dynamic actor indexing, terrain/road partitioning and measured frame-time improvements remain outstanding. Windows graphical compilation and full regression are pending. Existing static cache lifetime assumptions remain unchanged.

### Stage 08J.2 — Dynamic actor spatial queries
Corrected the earlier failed candidate bound: a 290 m query interval can intersect six 64 m cells per axis, but the covered point lattice in this test is bounded by 21 points per axis (441). The brute-force completeness check remains unchanged and now passes. Added grid clearing and movement regression assertions. Traffic and pedestrian indices are rebuilt each rendered global frame and reused for shadow and visible actor queries; exact distance and frustum checks remain. Fleet rendering and simulation are unchanged. Rebuilding the grids has a cost; no speedup is claimed until profiling. GPU instancing and batching remain outstanding, as do Windows compilation and full regression.

### 08J.3 — GPU instancing prototype
High/Ultra simplified trees use cached cylinder/sphere meshes and GLSL instance transforms. Group by exact CPU-lit RGB, submit at most 256 transforms per call. Low/Medium, detailed plants, imported models and shadow pass retain previous paths. Shader failure falls back to immediate geometry. Resources released with scene graphics. Exact color grouping can reduce batching efficiency; trunk geometry is approximate. CPU chunk coverage and existing graphics math tests pass; raylib/Windows compilation, visual correctness and measured draw-call/FPS gains remain unverified. 08J.4 batching and 08K regression remain outstanding.

### 08J.4 — Tree batch optimization
Simplified tree instance colors are rounded to the nearest eight-level RGB bucket (maximum four channel values of error). This merges nearby lighting colors while retaining separate trunk and canopy meshes and the 256-instance submission limit. Empty tree batches no longer force a render flush. Low/Medium and non-instanced paths are unchanged. Standalone C++ graphics tests pass, including all 256 channel values, endpoint preservation, idempotence, grouping and prior chunk/spatial/material checks. Actual GPU submission savings and visual color banding require measurement; no graphical build or full regression was performed. This is a targeted optimization, not general scene batching. Next: 08K Windows build, full regression and profiling.

### 08K — CPU regression checkpoint
Reconstructed the November 28 source snapshot with Stage 07ABCDE, 07F and cumulative Stage 08 batching overlays. GNU C++ Debug/Ninja build completed 72/72 steps; CTest passed 29/29. Logs included under docs/verification. Raylib was unavailable, so the graphical target was not compiled. Windows GPU compatibility, visual correctness, memory and frame-time profiling remain acceptance gates. Stage 08 is not fully verified. No new rendering features were added in this checkpoint.
