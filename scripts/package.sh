#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
bash port/compile.sh "$PWD" "$PWD/build"
(cd build && tar czf openxw-mister.tar.gz openxw-mister)
