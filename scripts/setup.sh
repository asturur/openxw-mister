#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
. port/versions.sh
mkdir -p build game-data
checkout() {
    local repo=$1 rev=$2 dir=$3
    shift 3
    if [ ! -e "$dir/.git" ]; then
        gh repo clone "$repo" "$dir" -- --no-checkout "$@"
        git -C "$dir" checkout -q --detach "$rev"
    fi
    [ "$(git -C "$dir" rev-parse HEAD)" = "$rev" ] || { echo "Wrong revision in $dir" >&2; exit 1; }
}
if [ "${1:-}" = --snapshot ]; then
    test ! -e engine || { echo "engine already exists" >&2; exit 1; }
    cp -R upstream/engine engine
else
    checkout "$XW_REPO" "$XW_REV" engine --single-branch --branch main
    checkout elyosh/Aeron "$AERON_REV" engine/aeron
    checkout elyosh/imuse "$IMUSE_REV" engine/src/imuse
    checkout elyosh/landru "$LANDRU_REV" engine/src/landru
fi
checkout libsdl-org/SDL "$SDL_REV" build/SDL --depth 1 --branch release-3.4.0
bundle=pinedra-runtime-dev-0.5.83
if [ ! -f "build/$bundle.tar.gz" ]; then
    gh release download runtime-0.5.83 -R pinedra-collection/collection -p "$bundle.tar.gz" -D build
fi
echo "bcbb323e84a7667d1a5bdf5cfd84b42f28edcf25c747982cb4f15511ba4f6daa  build/$bundle.tar.gz" | shasum -a 256 -c -
tar xzf "build/$bundle.tar.gz" -C build --strip-components=1
docker image inspect pinedra-arm >/dev/null 2>&1 || docker build -t pinedra-arm build/toolchain
