# Phase 15E–15F verification

Base: `Eleeveon-Engine-15BCD-Complete-Source.zip`. Drop-in applies at the existing repository root. All original files retained; existing application, engine source and shared assets byte-identical to base. Only CMake, documentation and newly introduced files change. No generated builds or personal saves included.

## Actual tests

Linux GCC 14.2, C++17, Ninja, fresh standalone Release build (`ELEEVEON_BUILD_WORLDS=OFF`): 5/5 CTest cases passed: engine foundation, standalone clock, component/math/unit/frame/scheduler checks, constant-force demo, inherited heavier-body demo. Independent runner output: 120 ticks, 2 seconds, body position 10 m, speed 10 m/s; inherited 4 kg body position 5 m, speed 5 m/s. Analytic constant-acceleration reference used for numeric checks. New test suite also checks bad IDs, missing parents, duplicate connections, wrong dimensions, invalid quantities, transforms, scheduler fault behavior and multirate cadence.

Existing headless Worlds build reconfigured and targeted targets built incrementally: 12/12 selected CTest cases passed (the five above plus Worlds profile, aircraft physics, regional connections, runway aerodynamics, relaunch, robotic fuel industry and civil flight world). Legacy unchanged binaries reused by Ninja when up to date. 229 tests registered in the combined build; the full suite was not rerun. Windows graphical build, native renderer and actual gameplay were not tested here. No changes to legacy gameplay, assets, platform backend or save format. Raylib remains required for the graphical Worlds application. The new math/frame APIs and scheduler are not yet used by that legacy runtime.
