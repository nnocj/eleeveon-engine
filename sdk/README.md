# Eleeveon Engine SDK — 0.1.0 (early developer preview)

Eleeveon Hub manages the ecosystem; Eleeveon Applications contains independent products (including Worlds); Eleeveon Studio creates applications; Eleeveon Engine supplies reusable technology. This SDK exposes the portable C++17 engine core without requiring any Worlds source at consumption time. Raylib remains the production graphics backend of Worlds. Independent native backend development is paused.

## Build and install the SDK

From the repository root, in MSYS2 UCRT64 (or Linux with CMake and a C++17 compiler):

```sh
cmake -S . -B build-sdk -G Ninja -DELEEVEON_SDK_ONLY=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build-sdk --parallel 1
cmake --install build-sdk --prefix "$PWD/out/engine-sdk" --component EngineSDK
```

The SDK-only mode builds just the static core, not Worlds, native graphics, native audio or the application test suite. It does not require Raylib. This is a core SDK, not a standalone graphical runtime. The installed static library is compiler, platform, architecture and build-configuration specific; build matching SDK binaries for each target. Use the same C++ toolchain and compatible runtime options in consumer projects.

## Create an independent application

Copy `out/engine-sdk/share/eleeveon/sdk/templates/console-simulation` to your own folder (outside this repository if desired). From the repository root, the following builds the installed sample without any source-tree dependency:

```sh
cmake -S out/engine-sdk/share/eleeveon/sdk/templates/console-simulation -B build-sdk-example -G Ninja -DCMAKE_PREFIX_PATH="$PWD/out/engine-sdk" -DCMAKE_BUILD_TYPE=Release
cmake --build build-sdk-example --parallel 1
ctest --test-dir build-sdk-example --output-on-failure
```

In a consumer CMake project:

```cmake
find_package(EleeveonEngine 0.1.0 EXACT CONFIG REQUIRED)
target_link_libraries(my_application PRIVATE Eleeveon::Engine)
```

## API scope

- Math, units, point-mass and force-law models, transport and engineering models.
- Configuration, deterministic scheduling, simulation sessions and assemblies.
- Environment models and asset resolution.
- Application settings, local storage, lifecycle and logging; caller supplies a trusted writable data root.
- CPU-side mesh, image, draw-list, material, UI and audio processing abstractions; input actions and touch routing.

The Window and Renderer interfaces describe host/backend responsibilities. The installed core does **not** implement `openNativeWindow` or supply an actual graphics/audio device backend; do not call backend factories unless linking their separately maintained implementations. No Raylib adapter for this installed SDK is provided yet. Worlds' existing Raylib build stays unchanged. No Worlds assets, simulation profiles, native OpenGL implementation, or game-specific headers are installed. Applications must supply their own configuration and assets. The SDK is an early preview, with no stable binary compatibility promised across versions. Android SDK-only installation and graphical external-app templates are future work.

## Verification

Run `python3 tests/test_engine_sdk.py` from the repository root. It builds and installs the SDK, relocates the installed tree, compiles each installed public header on its own, and builds/runs the independent sample outside the source tree.

## Application project generator (15R.1)

For a uniquely named independent application with a Hub-ready project descriptor, see `applications/README.md` in the source repository. `scripts/create_application.py` generates a console C++ project using this SDK; `scripts/package_app.py seal-application` packages its staged executable. The generator is a source-tree developer tool, not a standalone SDK executable. The installed `application` template contains a placeholder to be substituted by the generator; the original `console-simulation` sample remains directly buildable.
