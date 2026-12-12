# Environment catalog v1 (15G–15I)

The native `eleeveon::environment` catalog is a headless library. It is independent of Raylib, Worlds, and the legacy planet headers. Only the compatibility test includes those headers. The `eleeveon-environment` executable is an inspector for configured environments, not a graphical game or an atmosphere/terrain solver.

## Package structure

A directory contains `catalog.cfg` (`schema-version = 1`, comma-separated `nodes`, optional `gravitational-constant` in SI) and one `<id>.cfg` per node. The existing typed configuration loader supplies strict keys, finite numeric values, explicit same-directory `extends` templates, and whole-field replacement. IDs are package-local stable strings. `legacy-id` preserves the original numeric IDs where supplied; it is not the containment key. Catalogs load independently. There is no automatic loading of every universe.

Each node requires `name`, `kind`, and a `parent` ID when nested. Supported kinds: universe, galaxy, system, star, planet, moon, continent, region, settlement, location, building, room, environment. Root nodes may be universes, systems or local environments/places. Galaxies belong to universes; systems belong to universes or galaxies; stars belong to systems; planets belong to stars; moons belong to planets; continents belong to planets/moons. Local nodes may nest beneath other local nodes or planets/moons. A parent is spatial/ambient containment, not a template. No full-world hierarchy is required for a lab or test track.

| Fields | Meaning |
|---|---|
| `radius-m`, `mass-kg`, `rotation-s`, `tilt-deg`, `solid` | Celestial body properties; rotation defaults to stationary in the inspector when unspecified; tilt is metadata until a full orientation solver exists |
| `orbit-m`, `phase-rad`, `inclination-deg`, `eccentricity` | Bound test-particle orbit; phase is mean anomaly at zero epoch; inclination about the x axis; optional eccentricity and inclination default to zero |
| `latitude-deg`, `longitude-deg`, `altitude-m` | Optional body-fixed anchor, degrees and metres |
| `east-radius-deg`, `north-radius-deg`, `inhabited` | Approximate continent footprint and population flag, not a coastline or population model |
| `offset-x-m`, `offset-y-m`, `offset-z-m` | Relative translation; cannot be combined with absolute geographic anchor |
| `width-m`, `height-m`, `depth-m` | Optional positive local extent; not a collision mesh |
| `code`, `runway-length-m`, `runway-width-m` | Airport metadata; both dimensions and anchor required when runway defined |
| `gravity-mps2`, `pressure-pa`, `temperature-k` | Explicit ambient reference values, optional |

Ambient conditions inherit nearest explicit values along containment, stopping at the containing celestial body (moons do not inherit planetary atmosphere). Gravity defaults to G*M/r² at the nearest geographic anchor, not a full vector field; a local override is an intentional simulation setting. Pressure and temperature are reference conditions, not automatically evaluated atmospheric lapse rates. An unset value remains unknown; zero pressure is a valid explicit vacuum. Local offsets do not automatically change ambient values. Use SI suffixes shown in the schema.

## Native calculations

- Bound Keplerian test-particle orbit with configurable semimajor axis, eccentricity, inclination and phase; parent position is added for moon orbits. Stars are fixed at their own system origin. Not an n-body or multi-star barycentric solver, no interstellar coordinates.
- Spherical Cartesian conversion, great-circle surface distance, body rotation, and tangent-frame transform. Native axes: world Y is north, longitude increases toward +Z; tangent coordinates are east/up/north (right-handed). Legacy Worlds uses east/up/south; future adapter must explicitly convert handedness. Rotation convention is native and is not a migration of the legacy rotation functions.
- Approximate continent membership uses spherical tangent ellipses. Real Zevotu coastlines, islands, elevation, rivers, airport grading and authored terrain are not replaced by this approximation.
- A placement reports its named root frame and rigid transform. An absolute geographic anchor establishes a new tangent frame in the body-fixed coordinate system. Nested offsets compose with that transform; unanchored standalone roots use identity. Independent frame IDs must not be mixed.

## Packages and examples

`applications/worlds/universes/zevotu/configuration/` contains an initial catalog extracted from `CelestialScale.hpp`, `Aerospace.hpp`, `PlanetaryFrame.hpp`, `PlanetaryGeography.hpp`, `ContinentalInfrastructure.hpp` and `IntercontinentalFlight.hpp`: Hunu, 15 planets, Lumera, 6 continents, 6 intercontinental airports and 5 regional settlements. Orbital/physical data are a snapshot of the existing implementation, with the star mass derived from its existing gravitational parameter. Zevotu's existing reference atmosphere and rotation are recorded; unspecified rotations/atmospheres are not invented. The authored Labadi region, local civil airport, building data, climate, real terrain and other details remain in legacy data. Since 15K the installed game loads the catalog at startup for reference atmosphere and orbital phases; other existing legacy data remain compiled. See [portable assets and runtime](PORTABLE-ASSETS-AND-RUNTIME.md) for the supported fields and compatibility checks. Earth remains a planned universe.

`simulations/environments/laboratory/` defines a standalone laboratory, building, room and vacuum chamber, with inherited gravity and temperature, explicit zero pressure and nested local placement. No star, planet, geography or rendering required. The demonstration does not solve real vacuum dynamics or structural physics.

```bash
cmake -S . -B build-engine -G Ninja -DELEEVEON_BUILD_WORLDS=OFF
cmake --build build-engine --parallel 1
ctest --test-dir build-engine --output-on-failure
./build-engine/eleeveon-environment applications/worlds/universes/zevotu/configuration zevotu 86400
./build-engine/eleeveon-environment simulations/environments/laboratory vacuum-chamber
```

Use `.exe` suffix on Windows. Omitting the node argument lists the catalog. The optional time is seconds from epoch and is allowed only for orbiting nodes. Unsupported fields fail validation instead of being ignored. Catalog content is trusted local development data; signed downloadable packages and security hardening are later work.
