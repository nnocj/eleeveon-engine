# Labadi v0.5 — World Atlas and road design

## Status
Implemented as a navigable, original **2D Cruise prototype**, not a finished realistic 3D world. Geography is a working layout; names, sizes, road design and history remain changeable. The world's in-game title is **Labadi**.

## Geographic structure
- **Old Site** (western island): Labadi Beach, Torman heritage, old CBD, port-industrial area, airport, market/residential districts and rural edges.
- **New Site** (eastern island): urban area, Bruku highlands, mining region, forest, savannah, agriculture and settlements.
- **Archipelago** (five smaller islands in the southern waters): Fishing Island, Resort Island, Nature Reserve, Heritage Island, Eastern Islet.
- The **main bridge** joins the islands around northing 3500. It is a walkable surface bridge with a marked elevated road.
- The **undersea connection** is a **railway** between stations near (5340,5050) and (7430,5040). This is a separate *map-layer route*, not a traversable street or completed train ride; it is shown dashed on the full map. Operational stations and ride simulation come later.

## Road classification
| Road kind in CSV | Gameplay and geometry interpretation |
|--|--|
| residential | 1 lane each way; narrow streets |
| arterial | 1 lane each way with broader paved width |
| dual | 2 lanes each way, separated directions and median |
| motorway | 3 lanes each way, higher-capacity divided road |
| gravel | unpaved roads, farm/mountain access |
| interchange | curved one-way ramps on a different elevation layer |
| bridge | marked elevated cross-island road, traversable by player |
| rail_tunnel | separate underground railway shown only on world map |

Curved roads are polyline chains, not straight screen-aligned rectangles. Draw order considers levels 0 (ground), 1 (flyover/ramp), 2 (bridge). Intersections between different elevations are **not automatically routable**. A vehicle routing graph and actual lane-to-lane links are a later implementation stage.

## Assets and data ownership
- `assets/world/atlas/roads.csv`: author roads using `id,kind,forward,backward,level,points`; each point is `x:y` separated by `|`.
- `assets/world/atlas/places.csv`: `name,kind,x,y` for settlements and landmarks.
- `src/Atlas.cpp`: the coastline polygons, natural areas, building-cluster placeholder rendering, road drawing and atlas map presentation.
- `include/labadi/Atlas.hpp`: road/location records, map APIs and walkable geometry checks.

The current renderer uses programmatically drawn graphics. Asset folders from v0.4 remain available to accommodate future people, buildings, road decals, vehicles, animals, terrain and artwork.

## World-logic boundaries
The new Cruise coordinate map is **13,000 × 9,000 prototype units**. The old v0.4 story area maps are retained for Torman, Bruku and Outlaw. This is an intentional transitional architecture: Cruise has a continuous atlas, while the story scenes retain their previous local coordinates until fully migrated. World time, economy, notebook and story progress continue using the existing World object.

The player moves only on land or within the bridge corridor; the rail tunnel is not walkable. Some southern islands have map roads, but **no boat transport or crossing to them** is implemented yet. They are not falsely described as accessible without a vehicle or ferry.

## Future acceptance gates
1. New geography tests must pass; map can render both main islands, archipelago and infrastructure.
2. Cruise movement can follow the bridge from Old Site to New Site without a loading screen.
3. F5/F9 preserve Cruise atlas position without overwriting old story save formats.
4. Map and minimap derive geometry from the same atlas.
5. Implement vehicle routing, roundabouts/turn restrictions, rail station transport, ferry boarding, biome blending and streaming/culling before claiming a functional full-scale transport network.
