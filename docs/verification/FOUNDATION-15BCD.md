# 15B–15D verification

Baseline: Phase 15A clean source ZIP, reported successfully built on the user's Windows PC. This package moves Worlds launcher and universe files under applications/worlds, introduces a separate engine static library, profiles, a headless runner and a graphical profile adapter. It does not replace existing gameplay logic.

Checks performed in Linux/GCC 14:

- Engine-only configure/build with `ELEEVEON_BUILD_WORLDS=OFF`, no raylib. Both CTest cases passed. Standalone runner printed `ticks=120 simulated_seconds=2`.
- Worlds headless configure succeeded, with 226 registered tests. Built and ran 12 selected tests; all passed: engine_foundation_tests, standalone_clock_demo, worlds_profile_tests, systems_tests, world_tests, aircraft_physics_tests, planetary_frame_tests, regional_connections_tests, z13_runway_aerodynamics, z13_relaunch, z13_robot_fuel_industry, z13_civil_flight_world. The remaining registered tests were not rerun for this package.
- Configuration tests cover types, parent overrides, cycles, invalid IDs, unknown/duplicate keys, numeric limits, malformed lists, missing data, mode mismatch, module ordering, duplicate registrations, missing dependencies, start rollback and fixed-step timing.
- The Worlds adapter rejects unsupported Earth, standalone and missing legacy module profiles before launching graphics.
- Compared 283 pre-existing .cpp/.hpp/.h/.c files in the engine, universe and launcher directories (excluding changed main.cpp) against the Phase 15A ZIP, and 725 runtime assets. All matched SHA-256 hashes. Package layout check passed; no shared/local asset collisions. Runtime staging included both required profiles and the Zevotu manifest. Shell script syntax checks passed.

Not verified: Windows graphical compilation, installer execution or in-game smoke testing; full 226-test rerun. Legacy gameplay is still compiled around Zevotu; the new profile does not supply runtime planetary parameters or drive the original game loop clock. The engine-only demo is a clock, not yet a physical engineering simulator. No GitHub remote was created or pushed. No licensing, store or universe switching is implemented.
