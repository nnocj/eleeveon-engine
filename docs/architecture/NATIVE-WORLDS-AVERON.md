# 15P.8B — Authored Averon surface preview

The independent `eleeveon-worlds-native` target now starts on the nearest valid surface road to Labadi Beach. It reads the existing Zevotu roads, buildings and places CSVs in the universe package; authored coordinates are preserved in decimetres and converted to metres for motion. It reuses WorldCoasts, Terrain, RoadSurface, RoadEngineering, BuildingChunks, VehicleController and VehicleGeometry. The current data yields 74 surface roads, 145 accepted building footprints, and 62 places. Three tunnel rows are excluded; invalid, overlapping, shore-crossing and road-conflicting building footprints are filtered conservatively. The preview does not yet generate legacy procedural infill or regional extensions. Road heights are individually grade-balanced; the full legacy junction solve, earthwork, bridge structure and tunnel collision system are not ported. Local terrain is sampled in a bounded grid; coastline precision and road cuts are approximate. Building volumes are exterior proxies, not detailed architecture or interiors. Road and building rendering is distance-limited. The minimap shows authored coast outlines, roads, places and player position, not route planning.

## Run

From the repository root:

```sh
cmake -S . -B build-native -G Ninja -DELEEVEON_BUILD_WORLDS=OFF -DELEEVEON_BUILD_NATIVE_GRAPHICS=ON
cmake --build build-native --parallel 1 --target eleeveon-worlds-native
./build-native/eleeveon-worlds-native
```

Append `.exe` on Windows. `--atlas PATH` overrides the authored atlas directory. `--averon-smoke` validates the local HUD, world framebuffer and actual vehicle movement; `--smoke` retains the existing remote-airport test. Q cycles from Averon to the five remote airports and back. Averon session state is retained while cycling; remote region starts are resets, not simulated travel. W/S and A/D move/turn, Space brakes, E spawns/parks/reboards, V changes vehicle before spawn. On-screen buttons use the same portable actions. No legacy save is read or modified. Full desktop Worlds remains the separate Raylib-compatible application.

## Next

15P.8C native civil aviation, with a shared flight controller and native airport/terrain visuals. 15P.8D aerospace and 15P.8E navigation, audio, persistence and remaining interactions follow. Before full backend parity, finish Averon road network, terrain streaming, architecture, vegetation, interiors, traffic, tunnels and navigation. Android acceptance remains playable real Zevotu exploration/driving with multitouch and lifecycle support; not yet an APK or a claim of device compatibility.
