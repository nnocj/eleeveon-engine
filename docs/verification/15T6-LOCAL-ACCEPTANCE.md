# 15T.6 — Consolidated local acceptance (Windows + Android)

This is a source drop-in, not an installer bundle or APK. Overlay the final cumulative ZIP at the root of your original `eleeveon-engine` tree. Back up your project and all existing saves/settings first. Do not extract the drop-in into a nested `eleeveon-engine` directory. No intermediate ZIP is needed if the base is the original archive from this conversation. Close all existing Eleeveon applications before updating. Keep Raylib as the production backend; do not enable native research builds.

## 1. Windows game first

From PowerShell launch a separate MSYS2 UCRT64 window:

```powershell
& 'D:\msys64\msys2_shell.cmd' -ucrt64
```

Inside UCRT64:

```bash
cd /d/eleeveon-engine
ELEEVEON_OPT=-O1 ELEEVEON_JOBS=1 bash build-and-play.sh
```

If CMake reports an incompatible cache, move the old `build-worlds` directory aside (it may contain runtime saves); do not remove it blindly. Record any build error before moving on. Play and check map zoom, university and hospital, walking, driving, forests/deserts, aviation, space travel, re-entry, audio, saves and FPS. Close the game before the next command.

## 2. Engine SDK

In UCRT64, from the repository:

```bash
cmake -S . -B build-sdk -G Ninja -DELEEVEON_SDK_ONLY=ON -DCMAKE_BUILD_TYPE=Release '-DCMAKE_CXX_FLAGS_RELEASE=-O1 -DNDEBUG -g0'
cmake --build build-sdk --parallel 1
cmake --install build-sdk --prefix "$PWD/out/engine-sdk" --component EngineSDK
```

The SDK is a library and headers, not a standalone graphical application. Test it from Studio; the Engine section in Hub is a package catalog, not a graphical engine editor.

## 3. Hub, Studio, Worlds

From PowerShell in `D:\eleeveon-engine`:

```powershell
.\Install-EleeveonHub.cmd
.\Install-EleeveonStudio.cmd
.\open-eleeveon-worlds.cmd
```

Installers automatically provision Python/Tk/Pillow when needed; internet access and Windows x64 are required for automatic downloads. The source Worlds selector can launch the existing local build; Earth is a catalog foundation, not a playable game. Open Hub and Studio from their shortcuts. To create the managed Worlds release after the game test passes, in UCRT64:

```bash
ELEEVEON_OPT=-O1 ELEEVEON_JOBS=1 bash scripts/make-windows-release.sh
```

The release script also runs the regression suite, so do not run simultaneous compilation. Add `D:\eleeveon-engine\release` as a local catalog in Hub. Install and launch Eleeveon Worlds from there, then select Zevotu. Existing source/legacy game saves are not automatically imported into the managed installation. Verify the four navigation sections, application details, install, verify and launch, and desktop shortcuts. The bundled Worlds release is the recommended first acceptance route; independent content installation is a separate test.

## 4. Studio publish workflow

Open Studio; create an independent project with an unused dotted ID, e.g. `example.localtest`. Create a Box, edit transforms, create terrain, import a small model/texture and reopen the project. Build & run using `D:\eleeveon-engine\out\engine-sdk`. Try Raylib preview; its first graphical build may fetch Raylib automatically. Click Publish and choose No for the C++ application or Yes for a standalone static scene viewer. Select an existing empty catalog directory (e.g. `D:\EleeveonLocalCatalog`). Add that folder in Hub and install, verify and launch the published application. The scene variant has a separate `.scene` ID. Neither modifies Zevotu's existing scene system. The publishing feature never overwrites an existing catalog package; choose a fresh catalog for a new build. Only build and install trusted local projects.

## 5. Android

Install pinned development tools as documented in `packaging/android/README.md` (JDK 17, Gradle 8.9, SDK 35, build-tools 35.0.0, NDK 27.2.12479018, CMake 3.22.1, platform-tools, Git). Set the actual paths, e.g.:

```powershell
$env:ANDROID_HOME = 'D:\Android\Sdk'
$env:JAVA_HOME = 'D:\Java\jdk-17'
$env:GRADLE_USER_HOME = 'D:\Android\gradle-cache'
$env:Path = "$env:JAVA_HOME\bin;D:\Gradle\gradle-8.9\bin;$env:Path"
py -3 scripts/android.py check
py -3 scripts/android.py devices
py -3 scripts/android.py deploy
```

Enable Developer Options and USB debugging on an Android 8+ ARM64 device; authorize the computer. The deploy command builds, validates, installs with `-r`, and launches. A successful activity start is not proof of gameplay. Check touch controls, graphics, audio, sleep/resume, thermal behavior and saves. `py -3 scripts/android.py logs` captures runtime diagnostics. The APK is not supplied in the cumulative ZIP. If Python is installed privately by the desktop bootstrap and `py` is unavailable, use its full `python.exe` path under `%LOCALAPPDATA%\Eleeveon\Runtime\Python314` or the compatible interpreter you already have.

## Acceptance record

Mark each separately: Windows compile/gameplay; SDK build; Hub install/open; Worlds selector/managed launch; Studio install/open/edit/build/preview/publish; Android build/install/gameplay. Record error output and actual device FPS/memory rather than assuming host tests establish compatibility. Do not proceed to commercial licensing until the core acceptance blockers are understood.
