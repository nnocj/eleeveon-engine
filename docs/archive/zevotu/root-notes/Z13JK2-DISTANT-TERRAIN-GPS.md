# 13J–K continuation / initial 13L global GPS preview

Apply this cumulative package over the 12G.4–12G.7 baseline or any earlier Stage 13 package. All previous Stage 13 changes remain included. No new assets are required.

## Distant terrain survey

Ctrl+Shift+G in Cruise mode, on foot, outside menus and active transport or service panels. Choose continent 1–6. WASD/arrows walk, Shift runs, right mouse drag looks, Esc returns to the original character. Reopening a survey site resumes its previous location during the same running game session, after validating the terrain. Survey state is not saved to disk and does not move the main character.

Near collision meshes retain their nine-chunk limit. Distant render-only meshes use a dyadic cube-sphere quadtree partition from depth 9 through 15. No overlap with the nine requested near tiles in cube-face address space. Maximum 192 distant tiles; 81 vertices each; 72 distant tiles was the maximum observed across 216 tested layouts. One tile generation per normal survey update, prioritizing near collision geometry. Distant skirts mask LOD boundary cracks, and atmospheric haze increases with distance. Distant terrain never authorizes movement or acts as a physics floor. There may be transient empty tiles while streaming; graphical seam appearance and performance require Windows validation. No background threads or global terrain allocation.

## Initial global GPS chart

Open the existing Cruise ground map with Tab, then G to switch to the planetary GPS chart. Drag left mouse to pan; scroll or +/- to zoom; Home recentres on the actual player; middle click marks a coordinate, Backspace clears it; G returns to the existing street map, Tab/Esc closes the map. F2 retains the existing orbital map shortcut. The regional map and its street rotation remain intact.

The chart uses azimuthal equidistant projection centred on the selected location, true spherical radial distances, continuous zoom down to 750m chart radius, six continent labels, a player marker and great-circle waypoint distance and initial bearing. Waypoints are not road or flight routes and do not move the character. The antipode is the projection singularity; recenter/pan to inspect it. The terrain colour raster is sampled on a bounded 100x60 grid, refreshed only on viewport changes. At deep zoom, the chart is terrain only: G switches to the original detailed atlas. Underground GPS loss is retained. The chart is available in the normal Cruise ground map, not yet on the spacecraft surface map or as an integrated global flight navigator.

## Verification

CMake configuration and generation successful. 188 registered tests. Newly built and run via CTest: z13_terrain_stream, z13_terrain_lod, z13_global_chart, all passed (3/3). LOD checks: 216 coverage cases, 11,088 disjoint distant tile keys, 44,352 elevation samples, 72 maximum distant tiles. Global chart: 23,916 spherical coordinate round trips, zoom bounds, antimeridian pan, east and north bearing checks. Existing terrain stream test repeats its six continent movement and collision checks.

Windows graphical build and game performance unverified; raylib unavailable in this headless test environment. Full suite not rerun. Physical handoff from the authored 32 km² region to streamed terrain, normal vehicle simulation across continents, saved survey state, asynchronous terrain preparation, true street-to-universe continuous map hierarchy, regional search and real road/flight routing remain outstanding. No change to aerospace physics, planet IDs, GPS satellite orbits or existing recovery state in this increment.
