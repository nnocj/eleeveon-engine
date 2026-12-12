# 15G–15I verification

- Fresh Linux C++17 Release build, `ELEEVEON_BUILD_WORLDS=OFF`: 8/8 CTest entries passed (prior five plus native environment suite, laboratory inspector and Zevotu inspector).
- Separate headless Worlds build `-O1 -g0`: 3/3 targeted tests passed: `planetary_frame_tests`, `z13_civil_flight_world`, `environment_zevotu_parity_tests`.
- Parity suite compares legacy IDs, dimensions, masses, orbital phases and periods, relative orbital positions at three epochs for all 16 orbiting bodies, continent centers/extents and six airport anchors/lengths.
- Native suite checks spherical coordinate round trips (including poles and antimeridian), frame orientation, surface distance, rotation, a non-Zevotu eccentric/inclined orbit, inherited ambient properties, standalone placements and rejection of malformed catalogs.
- Standalone vacuum chamber output: gravity 9.81 m/s², pressure 0 Pa, temperature 298.15 K, frame lab, position (3,1,2) m.
- Windows graphical build and live gameplay not tested here. All 233 registered suites were not rerun. Native environment module is an independently tested foundation, not a migration of legacy graphical gameplay or a validated engineering solver.
