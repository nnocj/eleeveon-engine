# Labadi Asset Pack 005 — Vehicles

This is a collection of **36 original, top-down transparent RGBA PNG** vehicle prototypes. Each sprite is 256 × 256 pixels and oriented nose-up.

## Categories

- `cars/`: compact, hatchback, sedans, SUVs, pickups, vans, sport and luxury cars
- `public_transport/`: taxis, trotros, buses, coaches and a minibus
- `emergency/`: police vehicle and ambulance
- `freight/`: box, tanker, dump and flatbed trucks
- `two_wheelers/`: motorcycles, scooter, bicycle
- `watercraft/`: fishing boat, speedboat, ferry and cargo boat
- `construction/`: tractor, excavator, road roller

## Using the pack

1. Copy `assets/objects/vehicles` into the matching Labadi project directory.
2. Read `vehicles.catalog.json` to locate each sprite by ID and category.
3. Load PNGs with raylib `LoadTexture`, draw with `DrawTexturePro` and rotate according to heading. Cache textures rather than reloading each frame.
4. Set each vehicle's size, colliders and behavior in separate game definitions; the catalogue contains only provisional size estimates.

These **are not yet wired into v0.5**, so installing them will not cause vehicles to appear or move. Real traffic, steering, road lane alignment, NPC driving, passengers, ferry travel and physics are future development work. The art is lightweight prototype artwork, not final production-grade sprites.
