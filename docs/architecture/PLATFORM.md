# Eleeveon Engine — platform architecture (15B–15I)

Eleeveon is the parent brand. Eleeveon Engine is the reusable technology; Eleeveon Worlds is the first commercial application, and Zevotu is its first universe. Future standalone simulations need not have any planet or universe. Eleeveon Schools is a separate product.

| Directory | Responsibility today |
|---|---|
| `engine/include/eleeveon/config`, `engine/src/config` | Typed configuration documents, validation, inheritance |
| `engine/include/eleeveon/simulation`, `engine/src/simulation` | Simulation profile, registry, dependency graph, lifecycle and fixed-step clock |
| `engine/include`, `engine/src` (legacy) | Existing simulation, rendering and gameplay systems; many still depend on Zevotu |
| `applications/worlds/launcher` | Existing graphical entry point and game controller |
| `applications/worlds/include` | Adapter validating the graphical legacy backend |
| `applications/worlds/universes/zevotu` | Existing world data, branding/config/audio, selected planet-specific headers and source, manifest |
| `applications/worlds/universes/earth` | Planned manifest only |
| `configurations/profiles` | Base, Zevotu and standalone clock profiles |
| `shared/assets` | Candidate shared models, sprites and generic sounds |
| `tools/simulation_main.cpp` | Independent headless fixed-step runner |
| `cmake`, `packaging/windows`, `scripts` | Build, staging, installer tooling |
| `tests`, `docs` | Regression tests and centralized documentation |

## Dependency boundary

The CMake `eleeveon_engine` library compiles from the configuration, simulation and component sources, with native math and physics headers. `ELEEVEON_BUILD_WORLDS=OFF` excludes the legacy application, its tests, its assets, raylib and universe-specific include paths. Applications can link the library directly. `eleeveon-sim` is a demonstration runner. The Worlds application uses the validated `zevotu` profile and application-owned adapter to launch the original `labadi::Game` loop. The legacy clock and physical properties are deliberately unchanged; `tick_hz` does not alter that loop. Legacy `zevotu_core`, CMake target `zevotu`, serialized IDs, asset lookups and player saves are retained.

## Configuration and modules

See [schema](SIMULATION-PROFILE-V1.md). The library uses strict typed key/value documents with one explicit parent and whole-field replacement. The application defines supported backend IDs. The module registry resolves transitive dependencies once, rejects missing modules, dependency cycles and mode mismatches. Session starts dependencies first, rolls back completed starts on error, steps active modules in order and stops in reverse order. Start callbacks that throw must clean up their own partial initialization; step failures are not transactional. Existing Worlds modules are grouped under a compatibility marker, not individually switchable. The standalone clock and configurable one-dimensional mechanical assembly are independent runtime demonstrations. See [components and physical foundations](COMPONENTS-AND-PHYSICAL-FOUNDATIONS.md).

## Asset staging and packages

CMake stages shared assets plus Zevotu assets and the two required profiles into the runtime directory. The Windows release also stages the Zevotu manifest. Earth assets and other profiles are not included in the installed Worlds release. The installer copies the configurations directory. The source package contains both manifests but physical universe parameters remain compiled. The existing save filenames and release executable name `eleeveon-worlds.exe` are preserved. Build runtime may retain old assets until cleaned; release staging starts fresh.

## Domain schemas and interfaces

The native environment catalog now covers celestial hierarchy and local containment, spherical geometry, test-particle orbits and inherited reference conditions. See [environment catalog v1](ENVIRONMENT-CATALOG-V1.md). The current game still uses legacy planet data; 15K will introduce runtime providers. Remaining detailed schemas are not yet implemented.

Detailed domain schemas must expand the current foundation for environment, universe, star system, planet, continent, region, place, building, room, object and component. Keep containment separate from configuration inheritance: a parent location supplies environmental context, while a template provides explicit defaults. Standalone environments have their own coordinate frame, units and local physical properties. Add stable IDs, reference validation, domain-specific constraints, and actual runtime consumers before declaring fields supported. Reusable systems should depend on typed context or provider interfaces, not on a particular universe. Scientific solvers require independent numerical validation; gameplay realism is not an engineering accuracy guarantee.

Future products may include engineering, architecture, industrial, laboratories and creation tools. These are proposed, not implemented. Universe selection, package ownership, installation/download management and licensing are later work.

## Native technology independence

The 15E–15F native math, units, frame, assembly and scheduler APIs are independent of Raylib. Existing Worlds code is unchanged. See [native backend roadmap](NATIVE-BACKENDS.md) for planned replacement steps.
