#!/usr/bin/env bash
set -euo pipefail

config=${1:-Release}
if [[ $# -gt 1 || ( "$config" != "Release" && "$config" != "Debug" ) ]]; then
    echo "Usage: $0 [Release|Debug]" >&2
    exit 2
fi

cmake -S . -B "build/cmake-$config" \
    -G Ninja \
    -DCMAKE_TOOLCHAIN_FILE=cmake/toolchain-xwin-x86.cmake \
    -DCMAKE_BUILD_TYPE="$config"
cmake --build "build/cmake-$config" --parallel
scripts/verify-build.sh "build/$config"
