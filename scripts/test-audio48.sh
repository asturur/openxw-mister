#!/bin/bash
# Compare the ARM renderer with the original iMUSE filter using synthetic input.
set -euo pipefail
cd "$(dirname "$0")/.."
docker run --rm --network none -u "$(id -u):$(id -g)" -e HOME=/tmp \
    -v "$PWD:/w" -w /w pinedra-arm bash -ec '
    cmake -S port -B build/gl98 -DXW_GL98=ON -DXW_DRIVER= -DXW_REFERENCE_AUDIO=OFF \
        -DCMAKE_TOOLCHAIN_FILE=/w/port/arm.cmake -DCMAKE_BUILD_TYPE=Release
    cmake --build build/gl98 --target test_audio48 -j 4
'
docker run --rm --platform linux/arm/v7 --ulimit core=0 --network none \
    -v "$PWD/build/gl98:/tests:ro" debian:bullseye-slim /tests/test_audio48
