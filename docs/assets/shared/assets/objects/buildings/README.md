# Labadi Building Assets v1

24 original transparent PNG sprites at 256 x 256 pixels. Perspective: stylized top-down oblique.

These assets are art prototypes, not final photorealistic artwork. The current Labadi v0.5 renderer does not automatically load them.

Integration: for each placed building read `buildings.catalog.json`, load `sprite` with raylib `LoadTexture`, scale based on footprint and zoom, draw at screen position using bottom-center origin, then add collision based on data. `UnloadTexture` on shutdown.

The footprint hints are provisional and must be reconciled with map game-unit scale.

Categories: residential, commercial, education, health, civic, industrial, transport, special, rural.

Do not overwrite your existing `assets/ui` cover or audio; this pack contains only `assets/objects/buildings`.
