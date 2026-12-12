#!/usr/bin/env bash
# Independent native desktop preview; never links or searches for Raylib.
set -euo pipefail
cd "$(dirname "$0")"
build=build-native
flags="${ELEEVEON_OPT:--O1} -g0"
# The project uses GCC under UCRT64. Avoid GCC-only flags with other compilers.
if [[ "${MSYSTEM:-}" == UCRT64 ]]; then
 flags="$flags --param=ggc-min-expand=10 --param=ggc-min-heapsize=4096"
fi
cmake -S . -B "$build" -G Ninja \
 -DELEEVEON_BUILD_WORLDS=OFF -DELEEVEON_RAYLIB=OFF \
 -DELEEVEON_BUILD_NATIVE_GRAPHICS=ON -DELEEVEON_BUILD_NATIVE_AUDIO=ON \
 -DCMAKE_CXX_FLAGS="$flags"
cmake --build "$build" --target eleeveon-native-journey --parallel "${ELEEVEON_JOBS:-1}"
exe="$build/eleeveon-native-journey"
if [[ "${MSYSTEM:-}" == UCRT64 ]]; then exe="$exe.exe"; fi
# Native preview loads the authored atlas and shared audio relative to repository root.
exec "./$exe" "$@"
