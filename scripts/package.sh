#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
bash port/compile.sh "$PWD" "$PWD/build" "${1:-gl98}"
name=openxw-mister
if [ "${1:-gl98}" = gl98 ]; then name=openxw-gl98-mister; fi
(cd build && tar czf "$name.tar.gz" "$name")
