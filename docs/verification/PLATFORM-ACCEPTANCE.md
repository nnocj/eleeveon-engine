# 15P.19 — Platform integration and acceptance

The production game uses Raylib. Native graphics/audio remain dormant research, not a production gate. The four ecosystem divisions are Eleeveon Hub, Eleeveon Applications, Eleeveon Studio and Eleeveon Engine. Hub and Studio are not delivered by this phase.

## Repeatable checks

From the repository root with Python 3, CMake and Ninja installed:

```sh
python3 scripts/check_platform.py --jobs 1 --cxx-flags='-O1 -g0'
```

On Windows, run in MSYS2 UCRT64 with the UCRT64 compiler, Python, CMake and Ninja. Add `--desktop` to compile the actual Raylib game (requires Raylib and desktop dependencies). Add `--android` to validate the pinned Android SDK/NDK/Gradle and build the APK. See `packaging/android/README.md` for prerequisites. Use `--sdk-path`, `--gradle` or `--raylib-source` if required. Run each option independently if disk space is limited. `--test-timeout` is per CTest case, default 600 seconds. No game launch, USB installation, uninstall or user-data migration occurs in this command.

Reports are stored under `out/platform-checks/<timestamp>/report.json` with per-step logs. Exit code 1 indicates a failed requested check; `not_run` explicitly means no evidence, not a pass. The script uses a separate headless and desktop build directory, with experimental native targets disabled. The normal CI workflow uses the same headless production runner; native graphics CI is manual opt-in only. CI has not been remotely executed for this delivery.

## Local evidence

Clean Linux headless build (GCC 14.2, `-O0 -g0`, assertions enabled): 526 build steps succeeded. Initial CTest: 247/248 passed; the only failure was `z13_global_chart` expecting the obsolete 750 m minimum chart span. The earlier map upgrade intentionally reduced the span to 25 m. The assertion now checks both 25 m and the published minimum, and the isolated rebuilt test passes. The initial `z12_orbital_fuel` passed in 104 seconds. No gameplay or map rendering code changed in this phase. All 248 headless cases therefore have passing evidence across the initial suite and corrected test, not a single final green suite.

## Required physical acceptance (not run)

| Gate | Evidence required |
|---|---|
| Windows | Actual Raylib build, launch and gameplay on target laptop |
| Windows map | Visit university/hospital, zoom in, inspect entrances and buildings |
| Windows simulation | Walking, vehicles, aviation, space, save/reload, audio |
| Windows performance | FPS and frame-time samples on laptop |
| Android | Real debug APK build and verified installation over authorized USB |
| Android controls | Walking, driving, flight, space, map, text input and menus |
| Android lifecycle | Background/foreground, input release, audio, resume, saves |
| Android resources | Actual memory, thermal, battery and stability observations |
| Linux graphical | Real Raylib executable build and launch |
| macOS/iOS/web | Actual platform-specific builds and tests, not supported by this checkpoint |

Use `bash build-and-play.sh` for Windows gameplay and `py -3 scripts/android.py deploy` in PowerShell after the required tools are installed. Record the actual device, build version, outcome and any logs. Do not claim a verified release until the requested device checks pass.
