#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"

cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --clean-first -j "${JOBS:-4}"
ctest --test-dir build --output-on-failure

echo
echo "All C++ tests passed."
