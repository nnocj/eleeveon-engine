#!/usr/bin/env bash
# Run from MSYS2 UCRT64. Stop on any build or test failure.
set -euo pipefail
cd "$(dirname "$0")/.."
cmake -S . -B build-release-check -G Ninja -DCMAKE_BUILD_TYPE=Debug '-DCMAKE_CXX_FLAGS_DEBUG=-O0 -g0 --param=ggc-min-expand=10 --param=ggc-min-heapsize=4096'
cmake --build build-release-check --target zevotu --parallel 1
cmake --build build-release-check --parallel 1
ctest --test-dir build-release-check --output-on-failure --no-tests=error -j1
