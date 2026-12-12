#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
[[ "${MSYSTEM:-}" == UCRT64 ]] || { echo 'Run in MSYS2 UCRT64.'; exit 1; }
BUILD=build-worlds
EXE="$BUILD/runtime/eleeveon-worlds.exe"
JOBS="${ELEEVEON_JOBS:-1}"
mkdir -p release
FINAL=release/EleeveonWorlds
STAGE="$(mktemp -d release/.Worlds-stage.XXXXXX)"
trap 'rm -rf -- "$STAGE"' EXIT
cmake -S . -B "$BUILD" -G Ninja -DELEEVEON_BUILD_WORLDS=ON -DELEEVEON_HEADLESS=OFF -DELEEVEON_RAYLIB=ON -DELEEVEON_BUILD_NATIVE_GRAPHICS=OFF -DELEEVEON_BUILD_NATIVE_AUDIO=OFF -DELEEVEON_TEST_NATIVE_GRAPHICS=OFF -DELEEVEON_TEST_NATIVE_AUDIO=OFF -DELEEVEON_TEST_NATIVE_REGIONAL=OFF -DCMAKE_CXX_FLAGS="${ELEEVEON_OPT:-${ZEVOTU_OPT:--O1}} -g0 --param=ggc-min-expand=10 --param=ggc-min-heapsize=4096"
cmake --build "$BUILD" --target zevotu --parallel "$JOBS"
cmake --build "$BUILD" --parallel "$JOBS"
ctest --test-dir "$BUILD" --output-on-failure --no-tests=error -j1
test -s "$EXE"
cp "$EXE" "$STAGE/eleeveon-worlds.exe"
cmake "-DSOURCE_ROOT=$(pwd -W)" "-DRUNTIME_ROOT=$(cd "$STAGE" && pwd -W)" -P cmake/StageAssets.cmake
mkdir -p "$STAGE/universes/zevotu"
cp applications/worlds/universes/zevotu/universe.json "$STAGE/universes/zevotu/"
cp packaging/windows/{Install-EleeveonWorlds.ps1,Install-EleeveonWorlds.bat,Play-EleeveonWorlds.bat,Uninstall-EleeveonWorlds.ps1,Uninstall-EleeveonWorlds.bat} "$STAGE/"
bash scripts/bundle-windows-runtime.sh "$EXE" "$STAGE"
cmp "$EXE" "$STAGE/eleeveon-worlds.exe"
test -s "$STAGE/assets/ui/cover.jpg"
PRIVATE_PY="$(cygpath -u "${LOCALAPPDATA:?LOCALAPPDATA is required}")/Eleeveon/Runtime/Python314/python.exe"
if [[ -x "$PRIVATE_PY" ]]; then PY=("$PRIVATE_PY"); elif command -v python3 >/dev/null 2>&1; then PY=(python3); elif command -v python >/dev/null 2>&1; then PY=(python); elif command -v py >/dev/null 2>&1; then PY=(py -3); else echo 'Python 3 is required to seal the application package.'; exit 1; fi
"${PY[@]}" scripts/stage_worlds_selector.py "$STAGE"
(cd "$STAGE" && find . -type f ! -name SHA256SUMS.txt -print0 | sort -z | xargs -0 sha256sum > SHA256SUMS.txt && sha256sum -c SHA256SUMS.txt >/dev/null)
# Generic application manifest for the future Hub; local desktop packages only.
"${PY[@]}" scripts/package_app.py seal "$STAGE" --id eleeveon.worlds --name 'Eleeveon Worlds' --version 0.1.0 --division applications --category "Interactive worlds" --description "Browse and explore available universes." --tag exploration --tag simulation --entrypoint applications/worlds/selector_entry.py --runtime python --platform windows --arch x86_64
"${PY[@]}" scripts/package_app.py verify "$STAGE"
# Preserve existing player data, not generated caches or obsolete assets.
if [[ -d "$FINAL" ]]; then
 for f in "$FINAL"/labadi-*.cfg "$FINAL"/zevotu-*.cfg "$FINAL"/labadi-*.save* "$FINAL"/zevotu-*.save* "$FINAL"/labadi-*.position; do
  [[ ! -f "$f" ]] || cp -p "$f" "$STAGE/"
 done
 if [[ -d "$FINAL/user-data" ]]; then cp -r "$FINAL/user-data" "$STAGE/"; fi
 if [[ -d "$FINAL/assets/audio/custom" ]]; then mkdir -p "$STAGE/assets/audio/custom"; cp -r "$FINAL/assets/audio/custom/." "$STAGE/assets/audio/custom/"; fi
fi
# Keep the previous release if promotion fails; never delete a preexisting backup.
PREVIOUS="$FINAL.previous"
[[ ! -e "$PREVIOUS" ]] || { echo "Backup already exists: $PREVIOUS. Move it before rebuilding."; exit 1; }
if [[ -e "$FINAL" ]]; then mv "$FINAL" "$PREVIOUS"; fi
if ! mv "$STAGE" "$FINAL"; then [[ ! -e "$PREVIOUS" ]] || mv "$PREVIOUS" "$FINAL"; exit 1; fi
rm -rf -- "$PREVIOUS"
echo "SUCCESS: $PWD/$FINAL"
