#!/usr/bin/env bash
# Native Linux staging; requires compatible host Raylib and graphics/system libraries.
set -euo pipefail
cd "$(dirname "$0")/.."
[[ $(uname -s) == Linux ]] || { echo 'Run on Linux.'; exit 1; }
BUILD=build-worlds-linux
FINAL=release/linux/EleeveonWorlds
mkdir -p release/linux
STAGE=$(mktemp -d release/linux/.Worlds-stage.XXXXXX)
trap 'rm -rf -- "$STAGE"' EXIT
cmake -S . -B "$BUILD" -G Ninja -DELEEVEON_BUILD_WORLDS=ON -DELEEVEON_HEADLESS=OFF -DELEEVEON_RAYLIB=ON -DELEEVEON_BUILD_NATIVE_GRAPHICS=OFF -DELEEVEON_BUILD_NATIVE_AUDIO=OFF -DELEEVEON_TEST_NATIVE_GRAPHICS=OFF -DELEEVEON_TEST_NATIVE_AUDIO=OFF -DELEEVEON_TEST_NATIVE_REGIONAL=OFF -DCMAKE_CXX_FLAGS="${ELEEVEON_OPT:--O1} -g0"
cmake --build "$BUILD" --target zevotu --parallel "${ELEEVEON_JOBS:-1}"
cp "$BUILD/runtime/eleeveon-worlds" "$STAGE/"
cmake "-DSOURCE_ROOT=$PWD" "-DRUNTIME_ROOT=$PWD/$STAGE" -P cmake/StageAssets.cmake
ldd "$STAGE/eleeveon-worlds" > "$STAGE/runtime-dependencies.txt"
if grep -q 'not found' "$STAGE/runtime-dependencies.txt"; then cat "$STAGE/runtime-dependencies.txt"; exit 1; fi
python3 scripts/stage_worlds_selector.py "$STAGE"
python3 scripts/package_app.py seal "$STAGE" --id eleeveon.worlds --name 'Eleeveon Worlds' --version 0.1.0 --division applications --category "Interactive worlds" --description "Browse and explore available universes." --tag exploration --tag simulation --entrypoint applications/worlds/selector_entry.py --runtime python
python3 scripts/package_app.py verify "$STAGE"
# Never overwrite a previous stage which may contain user saves from direct play.
[[ ! -e "$FINAL" ]] || { echo "Existing package $FINAL: move it first to preserve any local data."; exit 1; }
mv "$STAGE" "$FINAL"
echo "Staged $FINAL; install with python3 scripts/package_app.py install $FINAL"
