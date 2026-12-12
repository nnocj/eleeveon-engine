# Repository migration verification — 2026-12-07

Source: `eleeveon-worlds-zevotu(20261207-141003).zip`.

- Original archive: 3,047 files; 1,469 generated build/release files excluded (81,398,662 uncompressed bytes).
- All 292 active C++ source, header and inline files preserved byte-for-byte; moved, not rewritten.
- All 725 non-README runtime asset files staged and checked byte-for-byte against source; no shared/universe asset path collisions.
- Twelve inactive source backups excluded; original ZIP retains them. The root 2D prototype is retained as historical documentation.
- 104 root notes and 87 former top-level docs stage notes moved to indexed archive. Asset README files moved to docs/assets. Existing learning and system references preserved. User data kept in a separate archive, not in source.
- GCC 14.2 / CMake 3.31 / Ninja Linux headless configure and build succeeded (461 steps).
- 222 of 223 CTest suites passed at `-O0 -g0` across two runs; `z12_orbital_fuel` exceeded the retry's 90-second limit. Recompiled the unchanged orbital-fuel test at `-O1 -g0`; passed (exit 0, all 30 vehicle/body round trips reported). Thus all 223 distinct registered C++ suites passed across the tested configurations, not in a single CTest invocation.
- Python asset, visual asset (67 sprites), package layout checks passed. Original `test_atlas_data.py` and `validate_stage11.py` fail on stale 55-place count (current 64); `world_metrics.py` expects obsolete literal Atlas Width/Height expressions. Confirmed failures on the unmodified upload, left assertions unchanged rather than hide them. These old scripts are not registered CTest tests. They require separate repair.
- Shell syntax checks, Git staging (no builds, release output or personal saves), fresh asset staging to a path containing a space passed. Largest staged file 1,194,274 bytes. Git diff --check reported pre-existing whitespace issues in legacy sources; preserved them with the byte-identical baseline.
- No raylib development library or Windows/MSYS2 runtime in this environment: graphical compilation, actual gameplay, PowerShell installer, Windows dependency collection and GitHub remote push not verified. GitHub workflow added but not run on GitHub.

No new universe engine behavior, launcher store, independent universe runtime or licence enforcement is implemented in this stage. Earth is metadata only. See architecture and roadmap for the next dependency-inversion stage.
