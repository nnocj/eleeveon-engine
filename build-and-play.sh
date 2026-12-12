#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
flags="${ELEEVEON_OPT:--O1} -g0"
if [[ "${MSYSTEM:-}" == UCRT64 ]]; then flags="$flags --param=ggc-min-expand=10 --param=ggc-min-heapsize=4096"; fi
cmake -S . -B build-worlds -G Ninja -DELEEVEON_BUILD_WORLDS=ON -DELEEVEON_HEADLESS=OFF -DELEEVEON_RAYLIB=ON -DELEEVEON_BUILD_NATIVE_GRAPHICS=OFF -DELEEVEON_BUILD_NATIVE_AUDIO=OFF -DELEEVEON_TEST_NATIVE_GRAPHICS=OFF -DELEEVEON_TEST_NATIVE_AUDIO=OFF -DELEEVEON_TEST_NATIVE_REGIONAL=OFF -DCMAKE_CXX_FLAGS="$flags"
cmake --build build-worlds --target zevotu --parallel "${ELEEVEON_JOBS:-1}"
if [[ "${MSYSTEM:-}" == UCRT64 ]]; then
  bash scripts/bundle-windows-runtime.sh build-worlds/runtime/eleeveon-worlds.exe build-worlds/runtime
fi
cd build-worlds/runtime
exe=./eleeveon-worlds
if [[ "${MSYSTEM:-}" == UCRT64 ]]; then exe="$exe.exe"; fi
exec "$exe" "$@"
