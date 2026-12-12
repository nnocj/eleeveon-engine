# Zevotu Android platform foundation — 15P.11

This project targets the **existing Raylib game**, not the paused independent native renderer. It is a source-level Android integration; an APK has not yet been built or installed on a device. Do not treat this as 15P.15.

## SDK requirements

Use JDK 17, Gradle 8.9, Android SDK platform 35, SDK build-tools 35.0.0, NDK 27.2.12479018, CMake 3.22.1 and Git. Android Studio SDK Manager can install these components. No emulator is needed on a 4 GB laptop; use a physical arm64 phone for eventual testing. The selected development target is Android 8.0+ (API 26), arm64-v8a, landscape, OpenGL ES 2.0 as the compatibility baseline. It is not a statement of all supported devices or store eligibility. A flexible-page-size NDK flag is set, but 16 KB devices require actual verification.

Raylib 5.5 is pinned for the initial Android source build; it is downloaded into the build cache by CMake, never replacing the Windows MSYS2 Raylib package. For a local clone of the same version, pass `-PraylibSource=D:/dependencies/raylib-5.5` to Gradle. Network access is needed for Gradle/AGP dependencies and the first Raylib fetch unless cached. Raylib's upstream Android backend provides the NativeActivity event loop and EGL setup; Eleeveon does not implement a second game.

## Windows development setup

Put SDK/NDK and Gradle caches on a drive with sufficient space. In PowerShell, set `ANDROID_HOME` to your actual SDK directory and `JAVA_HOME` to your JDK 17 directory. Ensure Gradle 8.9 and Git are on PATH. For example, if the SDK is installed on D:

```powershell
$env:ANDROID_HOME = 'D:\Android\Sdk'
$env:ANDROID_USER_HOME = 'D:\Android\user'
$env:GRADLE_USER_HOME = 'D:\Android\gradle-cache'
Set-Location D:\eleeveon-engine\packaging\android
gradle --version
gradle :app:assembleDebug --no-daemon --max-workers=1
```

Alternatively open `packaging/android` in Android Studio and use the Gradle project with those pinned versions. No Gradle wrapper binary is bundled; install the indicated Gradle or generate a wrapper using `gradle wrapper --gradle-version 8.9`. On low-memory PCs, avoid concurrent Gradle builds and desktop compilation. The CMake Ninja compile/link pools are each limited to one job. Gradle uses a 1 GB heap. A full build on 4 GB may still be impractical.

Expected debug artifact, **only after successful build**: `packaging/android/app/build/outputs/apk/debug/app-debug.apk`. This phase does not claim it can be produced or launched yet. If produced, `adb install -r <path>` and `adb logcat -s EleeveonWorlds` can be used on a USB-debugging-enabled test phone. Do not uninstall a previous install merely to test an update: uninstalling removes app-private data.

## Asset storage and lifecycle

- Gradle calls `cmake/StageAndroidAssets.cmake`, which reuses the desktop `StageAssets.cmake` layout and produces an inventory with path, size and SHA-256. The generated directory is separate from game saves.
- `AndroidRuntime.cpp` stages packaged files into NativeActivity internal storage *before* the existing main loads profiles and catalogs. A fingerprinted manifest and size checks avoid recopying intact files on identical launches. A partial file copy fails without replacing the destination; an interrupted package update is retried. The hash inventory detects package changes, not runtime same-size corruption. Removed old assets are not automatically deleted.
- Saves and settings use the existing game paths relative to the private storage root. The custom music folder is excluded from the package. No broad storage or network permissions are declared. Existing Windows saves are unaffected, but Android/Windows save transfer is not implemented.
- NativeActivity owns the window; Raylib owns EGL and lifecycle event processing. Lifecycle interruption, activity recreation, focus/audio behavior, Android back navigation and process-death save behavior are **not yet device-tested**. No automatic save on suspension is claimed.
- 15P.12 adds shared GLSL shader bodies for desktop 330 and Android ES 100: animated ocean, textured sun/local-light materials, and packed-depth shadow casting/receiving. Medium is the initial Android profile (animated water; adaptive reduction enabled). High/Ultra can use mobile materials and shadow maps with two local lights, 512/1024 shadow resolution, four taps and two-channel depth. Mobile normal maps and instanced trees use their existing simpler paths to avoid ES2 extension assumptions. Shader compile failures and incomplete shadow framebuffers use fallback rendering. Fragment highp is required for these custom shaders; devices without it use fallbacks. Desktop defaults and shader math are unchanged. These paths have been shader-driver tested on Mesa, not integrated or device-tested. Real geometry/asset compatibility, driver performance and Android lifecycle remain device acceptance work. Controls and UI belong to 15P.13; memory, battery and thermal tuning to 15P.14.

## Verification on a host without Android SDK

```bash
cmake -S . -B build-android-host-tests -G Ninja -DELEEVEON_HEADLESS=ON -DELEEVEON_RAYLIB=OFF
cmake --build build-android-host-tests --target android_asset_stage_tests --parallel 1
ctest --test-dir build-android-host-tests -R android_asset_stage_tests --output-on-failure
```

The portable test checks staging/reuse/recovery/update, failed-copy handling, path validation and preservation of saves, settings and music. This does not compile the Android-specific bridge. The actual APK and device acceptance checks must be done with the NDK/SDK.

Upstream references: https://github.com/raysan5/raylib/wiki/Working-for-Android and https://github.com/raysan5/raylib/tree/5.5 .

## Shader verification (Linux host, optional Mesa software rendering)

```bash
cmake --build build-android-host-tests --target world_shader_source_tests --parallel 1
ctest --test-dir build-android-host-tests -R world_shader_source_tests --output-on-failure
./build-android-host-tests/world_shader_source_tests /tmp/zevotu-shaders
python3 tests/check_world_shaders_egl.py /tmp/zevotu-shaders
```

The Python script uses libEGL and Mesa software rendering on Linux and requests an ES 2.0 context and desktop core context. It compiles and links the same shader sources used by the game; it does not execute the Raylib renderer, perform frame readback, or prove device parity.

## Mobile input (15P.13)
The Android game uses the same simulation and existing commands as Windows. Contextual touch buttons offer movement, interaction, driving, aircraft controls, camera drag, maps, menu navigation and virtual keyboard pages. Use the game's existing aerospace action buttons for mission actions. Keys cycles through letters/numbers, function keys/modifiers and normal controls. Search and notes use a basic virtual keyboard; full IME/Unicode and all specialized panels are not yet adapted. Drag and pinch/twist the local atlas and GPS map, or use +/- buttons. Touch controls are compiled only for the Android game; the reusable touch-capture model is tested without Raylib. No Android device or full Raylib build has been verified; screen ergonomics, safe areas, suspension/resume, attached mouse and actual game performance remain acceptance work.

## Mobile performance (15P.14)
The Android runtime applies a conservative 30 FPS cap (or a lower configured target), Medium maximum graphics profile, 24 cached model entries and 8 MiB detailed terrain budget. Moderate thermal status lowers the cap to 24 FPS, Low graphics, 18 model entries and 6 MiB terrain; severe status lowers it to 20 FPS, Economy, 12 entries and 4 MiB terrain. Android low-memory notifications also temporarily select Economy and the smallest caches; this does not force the thermal frame cap. Thermal status is queried through the optional NDK API at 10-second intervals (Android 11/API 30 and later). Unsupported thermal reporting uses the default policy or retains the last known thermal restriction. Recovery is intentionally gradual; this does not measure battery drain or guarantee a given FPS or total memory budget. Windows caps and graphics policies are unchanged. F10 still permits lower graphics levels but the mobile budget limits maximum quality for the preview.
The lifecycle observer forwards every command to Raylib, gates rendering on background transitions, suspends audio stream service and resets touch captures and elapsed-frame timing on resume. No new save format or automatic save on backgrounding is introduced. Validate foreground/background, lock/unlock, incoming call interruptions, thermal recovery, OS process death and audio recovery on an actual phone. `MOBILE budget` messages report policy transitions in the runtime log. The host policy test can be built using `cmake --build build-android-host-tests --target mobile_performance_tests --parallel 1` followed by `ctest --test-dir build-android-host-tests -R mobile_performance_tests --output-on-failure`. The native bridge and full game have not been Android-compiled or device-tested.

## APK and USB workflow (15P.15 deployment increment)

This increment delivers build/install/launch automation, **not a compiled APK**. The Android SDK/NDK, Gradle and ADB were unavailable in the verification environment. Actual compilation and phone acceptance remain mandatory. Raylib remains the only production backend.

Install JDK 17, Python 3.8+, Gradle 8.9 and the pinned Android SDK packages. Use Android Studio SDK Manager or the [Android command-line tools](https://developer.android.com/studio#command-tools), without an emulator. PowerShell example, after installing the JDK, Gradle and extracting command-line tools into the indicated SDK directory (adjust paths):

```powershell
$env:ANDROID_HOME = 'D:\Android\Sdk'
$env:JAVA_HOME = 'D:\Java\jdk-17'
$env:GRADLE_USER_HOME = 'D:\Android\gradle-cache'
$env:ANDROID_USER_HOME = 'D:\Android\user'
$env:Path = "$env:JAVA_HOME\bin;D:\Gradle\gradle-8.9\bin;$env:Path"
& "$env:ANDROID_HOME\cmdline-tools\latest\bin\sdkmanager.bat" --sdk_root=$env:ANDROID_HOME --licenses
& "$env:ANDROID_HOME\cmdline-tools\latest\bin\sdkmanager.bat" --sdk_root=$env:ANDROID_HOME 'platform-tools' 'platforms;android-35' 'build-tools;35.0.0' 'ndk;27.2.12479018' 'cmake;3.22.1'
Set-Location D:\eleeveon-engine
py -3 scripts/android.py check
```

Accept SDK licenses yourself. Keep Gradle/Android user directories and debug signing keys consistent for updates. Do not run the desktop build at the same time. Network is needed for uncached dependencies. A 4 GB laptop may still exhaust memory; no system settings are changed.

Unlock your Android 8+ arm64 phone, enable Developer options and USB debugging, connect a USB data cable and accept debugging authorization. Then:

```powershell
py -3 scripts/android.py devices
py -3 scripts/android.py deploy
```

`deploy` checks API and ABIs, builds the debug APK, verifies ZIP CRCs, asset inventory hashes, package identity, ABI and signature, publishes `release/Android/Zevotu-debug.apk` with SHA-256 sidecar, installs with `adb install -r`, and requests launch with `am start -W`. Default selection uses one USB device (`adb -d`), then pins the serial. If several phones are connected use `--serial SERIAL` (explicit selection can also select another authorized ADB transport). No uninstall or data clear is performed. On signature mismatch recover the original signing key; do not erase saves. Debug keys are not production signing keys.

Individual commands:

```powershell
py -3 scripts/android.py build
py -3 scripts/android.py install
py -3 scripts/android.py launch
py -3 scripts/android.py logs
```

`logs` streams relevant logcat tags until Ctrl+C. Successful activity start does not prove gameplay. An older published APK remains unchanged if compilation/verification fails; do not mistake it for a new build. Optional flags: `--sdk`, `--gradle`, `--raylib-source`, `--serial`, `--apk` (install only). No SDK binaries, signing keys or APK included. Build-tools 35.0.0 explicitly pinned. 16 KB page compatibility, production signing and store submission remain unverified.

### Acceptance before calling 15P.15 complete

1. Build and verify the real debug APK; verify Windows still builds independently.
2. Install on USB phone; check startup logs, title screen and initial asset staging. Restart to check asset reuse.
3. Walk, drive, fly, perform a space mission, visit both campuses, test maps and touch menus; record FPS and resource use.
4. Save, restart and reinstall with same signing key; verify progress, lock/unlock, background/resume and Android Back.
5. Check actual rendering fallbacks and compatibility; a successful install on one device is not universal compatibility.

Host automation tests (synthetic ZIP, mocked SDK/ADB processes): `py -3 tests/test_android_deploy.py -v`.

References: https://developer.android.com/build/releases/agp-8-7-0-release-notes and https://developer.android.com/tools/adb .
