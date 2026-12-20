#!/bin/bash
# Export the unmodified engine build inputs only. No desktop media or executables.
set -euo pipefail
cd "$(dirname "$0")/.."
. port/versions.sh
dest=${1:-upstream/engine}
test ! -e "$dest"
mkdir -p "$dest"
git -C engine archive "$XW_REV" LICENSE CMakeLists.txt resources/config.yaml src/{xw,xw_dos94,xw_runtime} \
    src/xw_app/installation.{c,h} | tar xf - -C "$dest"
mkdir -p "$dest/aeron" "$dest/src/imuse" "$dest/src/landru"
git -C engine/aeron archive "$AERON_REV" LICENSE include src shaders/mesh_table_layout.hlsli config/scene3d_defaults.yaml \
    third_party/libyaml/{License,include,src} | tar xf - -C "$dest/aeron"
git -C engine/src/imuse archive "$IMUSE_REV" LICENSE CMakeLists.txt '*.c' '*.cpp' cmake include internal \
    third_party/nuked-opl3-fast ':(exclude)third_party/mt32emu' | tar xf - -C "$dest/src/imuse"
git -C engine/src/landru archive "$LANDRU_REV" | tar xf - -C "$dest/src/landru"
