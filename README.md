# Eleeveon Engine

A C++17 modular simulation foundation. Eleeveon Worlds is the first application; Zevotu (Hunu system) is its existing playable universe. Earth is planned. The independent engine library provides configuration, module lifecycle, native math, typed components, SI units and scheduling primitives; the Worlds application still uses its legacy compiled simulation.

## Quick start (Windows/MSYS2 UCRT64)

Install the same GCC, CMake, Ninja and raylib packages used by the previous Zevotu project. Extract this repository as `D:/eleeveon-engine` (or another directory). Do not extract over the previous project.

```bash
cd /d/eleeveon-engine
ELEEVEON_OPT=-O1 bash make-windows-release.sh
cd release/EleeveonWorlds
./eleeveon-worlds.exe
```

Or run `bash build-and-play.sh` from the project root for a development build. Builds default to one job to support low-memory machines. Run from the directory containing the executable and staged `assets/`. Do not run the executable with the repository root as its working directory.

## Native Worlds preview without Raylib (15P.10)

Native backend development is paused. The normal build and release scripts always select Raylib. The archived native preview can still be built explicitly with `bash build-native-and-play.sh` for research only.
The original Windows build/release command remains the default and explicitly requires Raylib.
The native preview has its own saves and is not complete original-game parity.
CMake accepts `ELEEVEON_RAYLIB=AUTO|ON|OFF`; OFF never searches for or links Raylib.
See [backend selection and verification](docs/architecture/OPTIONAL-RAYLIB.md).
15P.10B adds a stitched native terrain exterior ring, shared palette, wider building visibility and improved procedural vegetation. See `ZEVOTU-15P10B-NATIVE-SCENERY.txt` for verification and limitations.

## Standalone engine (no Worlds, no raylib)

```bash
cmake -S . -B build-engine -G Ninja -DELEEVEON_BUILD_WORLDS=OFF
cmake --build build-engine --parallel 1
ctest --test-dir build-engine --output-on-failure
./build-engine/eleeveon-sim configurations/profiles clock-demo 120
```

On Windows the runner is `eleeveon-sim.exe`. This demonstration advances two simulated seconds using 120 fixed steps, with no planetary context. See [configuration schema](docs/architecture/SIMULATION-PROFILE-V1.md).

## Standalone mechanical assembly (no Raylib)

After the standalone engine build above:

```bash
./build-engine/eleeveon-components simulations/mechanical/constant-force demo 60 120
./build-engine/eleeveon-components simulations/mechanical/constant-force heavy-demo 60 120
```

On Windows append `.exe` to the executable name. See [components and physical foundations](docs/architecture/COMPONENTS-AND-PHYSICAL-FOUNDATIONS.md) and [native backend roadmap](docs/architecture/NATIVE-BACKENDS.md).

## Native environment catalog (no Raylib)

After building the independent engine, inspect Zevotu or a standalone laboratory:

```bash
./build-engine/eleeveon-environment applications/worlds/universes/zevotu/configuration zevotu 86400
./build-engine/eleeveon-environment simulations/environments/laboratory vacuum-chamber
```

Append `.exe` on Windows. See [environment catalog schema](docs/architecture/ENVIRONMENT-CATALOG-V1.md). Worlds now loads the staged catalog at startup for reference atmosphere and initial orbital phases; most legacy geography and physics remain compiled. See [portable assets and runtime migration](docs/architecture/PORTABLE-ASSETS-AND-RUNTIME.md).

## Standalone session persistence

After the independent build, see [session and portable platform guide](docs/architecture/SESSIONS-AND-PORTABLE-PLATFORM.md) for checkpoint, replay, input actions and device profiles. Existing Worlds saves and controls are unchanged.

## Native graphics demonstration (no Raylib)

```bash
cmake -S . -B build-native -G Ninja -DELEEVEON_BUILD_WORLDS=OFF -DELEEVEON_BUILD_NATIVE_GRAPHICS=ON
cmake --build build-native --parallel 1 --target eleeveon-native-demo
./build-native/eleeveon-native-demo
```

Append `.exe` on Windows. Use Left/Right or A/D to orbit, Up/Down to zoom, Escape to exit. A separate demo, not the Worlds application. See [native desktop graphics](docs/architecture/NATIVE-DESKTOP-GRAPHICS.md).

## Native UI and audio demonstrations (no Raylib)

See [native UI and audio](docs/architecture/NATIVE-UI-AUDIO.md) for independent UI and audio builds, usage and current limitations.

## Headless tests

```bash
cmake -S . -B build-tests -G Ninja -DELEEVEON_HEADLESS=ON
cmake --build build-tests --parallel 1
ctest --test-dir build-tests --output-on-failure -j1
```

See [documentation index](docs/README.md), [architecture](docs/architecture/PLATFORM.md), [migration and GitHub](docs/development/MIGRATION.md), and [roadmap](docs/ROADMAP.md). Historical material is preserved under `docs/archive/zevotu` and may describe obsolete paths or controls.

## Ownership

This source snapshot is intended for private development. No open-source licence is granted by this README. Audit rights and third-party dependency/asset licences before commercial distribution. The existing raylib dependency remains external.

## Native Zevotu ground preview (15P.8A–B)

Build with `-DELEEVEON_BUILD_WORLDS=OFF -DELEEVEON_BUILD_NATIVE_GRAPHICS=ON`, then build the `eleeveon-worlds-native` target. This independent preview starts near Labadi Beach using the authored Averon atlas and also supports the five remote-airport terrain/contact sessions. The full legacy application is unchanged. See [native Averon gameplay](docs/architecture/NATIVE-WORLDS-AVERON.md) and [regional gameplay](docs/architecture/NATIVE-WORLDS-REGIONAL.md).

### Native journey integration (15P.8C.1)
See [native journey instructions and parity policy](docs/architecture/NATIVE-JOURNEY.md). The separate Raylib game remains the complete reference application.

## Independent application packaging (15P.16)

The normal Windows release now produces a local application package manifest (requires Python 3.8+). The generic desktop package manager and Linux staging script are documented in [application packaging](docs/architecture/APPLICATION-PACKAGING.md). Existing Windows play/installer commands remain available. Android continues to use its APK deployment tool. Native graphics research remains paused.

### Independent engine SDK (developer preview)

See [Eleeveon Engine SDK](sdk/README.md) for the portable C++ core installation and standalone application template. `ELEEVEON_SDK_ONLY=ON` builds just the reusable core; the normal Worlds production build remains Raylib-based.

### Consolidated platform checks (15P.19)

Run `python3 scripts/check_platform.py --jobs 1` for headless, packaging, deployment-fixture and SDK checks. Optional `--desktop` and `--android` build the production Raylib game and Android APK, respectively, when the required tools are installed. Reports distinguish passed, failed and not-run steps. See [platform acceptance](docs/verification/PLATFORM-ACCEPTANCE.md) for device acceptance gates.

### Eleeveon Hub desktop application (15Q.2)

Run `python3 -m hub status` from the repository root (Windows: `py -3 -m hub status`). Discover explicitly supplied local sealed packages with `--catalog PATH` before `status`. See [Hub developer preview](hub/README.md) for installation, verification, launch and data-preserving removal. Open the graphical Hub with `python3 -m hub` (Windows: double-click `open-eleeveon-hub.cmd`, requires Python 3 with Tkinter). No Worlds or Raylib dependency.

### Eleeveon Hub installation and catalogs (15Q.3)

On Windows with Python 3/Tkinter installed, close Hub and run `Install-EleeveonHub.cmd` for a per-user independent Hub installation with Desktop and Start menu shortcuts. Local catalogs persist across sessions. Use `Uninstall-EleeveonHub.cmd` to remove Hub only. See [Hub guide](hub/README.md) for CLI commands, prerequisites, catalog handling and Windows acceptance limitations.

### 15R.1 — Eleeveon Applications

The general application foundation extends the existing Hub package format with optional searchable descriptive metadata and adds an independent C++ SDK project generator plus descriptor-based package sealing. See [Eleeveon Applications](applications/README.md). This is not the Worlds universe selector or a complete graphical application runtime. Raylib remains the production Worlds backend.

### Eleeveon Worlds universe selector (15R.2)

Open `open-eleeveon-worlds.cmd` (Windows) or `python3 -m applications.worlds.selector` (Linux) from the source tree. The desktop developer preview discovers universe manifests and can launch a previously built Zevotu runtime. Earth is listed as planned, not playable. See [selector guide](applications/worlds/selector/README.md). The existing build-and-play and installed-game entrypoints remain unchanged until the universe management integration phase.

### Managed Worlds desktop package (15R.3)

The release scripts now stage a Python/Tkinter universe selector as the managed `eleeveon.worlds` entrypoint. Update Hub before installing this package; see `applications/worlds/selector/README.md`. Existing direct Raylib build-and-play and Android entrypoints remain unchanged. Earth is catalog-only for now.
