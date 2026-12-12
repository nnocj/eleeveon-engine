# Labadi — Road Assets v1

**Real artwork, not placeholder READMEs.** 16 original top-down PNG road sprite concepts (256×256, transparent background) in `tiles/`.

## Contents
- `tiles/*.png` — individual source sprites, for use in rendering prototypes.
- `roads.catalog.json` — stable IDs, source paths, tile size, lane-count metadata.
- `ROAD_ASSET_CONTACT_SHEET.jpg` — visual overview (not a texture atlas).

## Important integration notes
These are **visual asset prototypes**, not a complete road-navigation implementation. The existing v0.5 atlas uses procedural `DrawLineEx` geometry from `assets/world/atlas/roads.csv`; merely adding these files does **not** replace the game's rendered roads. To put these graphics into gameplay, add a road-decal renderer or convert the continuous road-path mesh into texture-mapped road strips. The supplied sprites work best for fixed junctions, local-road details and exploration scenes; continuous highways should use road-path geometry with tiled surfaces.

The game currently models `residential`, `arterial`, `dual`, `motorway`, `gravel`, `interchange`, and `bridge`; the graphics catalogue expands visual subtypes, but the road graph and route permissions are not yet updated. Road widths in sprites are illustrative; `lanes_total` describes intended visual layout, not legal engineering standards.

## Suggested next asset category
Buildings (residential, markets, commercial, public, industrial), with matching top-down footprints and roof variants.
