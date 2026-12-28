#!/bin/bash
# Replay an ARM frame offline. Only the test binary contains the training shortcut.
set -euo pipefail
cd "$(dirname "$0")/.."
driver=${PINEDRA_DRIVER:-"$PWD/../mdk_mister/pinedra-gpu/driver"}
mode=${XW_MODE:-640}
case $mode in
    320) year=1993 ;;
    640) year=1998 ;;
    1994) year=1994 ;;
    *) echo "Expected XW_MODE=320, 1994 or 640" >&2; exit 2 ;;
esac
data=${XW_DATA:-"$PWD/game-data/$year"}
game="$PWD/build/openxw-gl98-mister"
case ${1:-flight} in
    flight) capture="$PWD/build/glshot"; opts=(-e XW_TRAIN=1 -e XW_FRAME="${XW_FRAME:-10}") ;;
    savefail) capture="$PWD/build/glsavefail"; opts=(-e XW_MENU_TEST=savefail -e XW_USER=/game/resources/aeron) ;;
    pilot|shortcuts|pointer|roomsize|filter|nearest) capture="$PWD/build/gl$1"; opts=(-e XW_MENU_TEST="$1") ;;
    settings|timing|pad|bindings|axes|resolution|renderer|lasers|effects|effectsmenu|switch|classic|toggle)
        capture="$PWD/build/gl$1"
        opts=(-e XW_TRAIN=1 -e XW_MENU_TEST="$1")
        if [ "$1" = timing ] || [ "$1" = switch ] || { [ "$1" = settings ] && [ "$mode" = 640 ]; }; then data=${XW_DATA:-"$PWD/game-data"}; fi ;;
    replay) capture="$PWD/build/glreplay"; opts=(-e XW_TRAIN=1 -e XW_FRAME=85 -e XW_REPLAY_TEST=1) ;;
    menu) capture="$PWD/build/glmenu"; opts=(-e XW_FRAME="${XW_FRAME:-115}") ;;
    *) echo "Expected flight, replay, shortcuts, savefail, pilot, pointer, roomsize, filter, nearest, settings, timing, pad, bindings, axes, resolution, renderer, lasers, effects, effectsmenu, switch, classic, toggle or menu" >&2; exit 2 ;;
esac
if [ "$mode" = 320 ]; then capture=${capture}93; fi
if [ "$mode" = 1994 ]; then capture=${capture}94; fi
if [ "${1:-}" = switch ]; then
    # Expected order starts with the latest installed edition and wraps.
    order=
    for edition in 93 94 98; do
        if [ -d "$data/19$edition" ]; then order="$order$edition"; last="$edition"; fi
    done
    test "${#order}" -ge 4 || { echo "Switch tests need at least two edition folders" >&2; exit 2; }
    opts+=(-e XW_EXPECT_FLIGHTS="$last$order")
fi
test -x "$game/openxw" || { echo "Run bash scripts/package.sh gl98 first" >&2; exit 1; }
test -d "$data" && test -f "$driver/tools/render_capture.py" || {
    echo "Check XW_DATA and PINEDRA_DRIVER" >&2; exit 1;
}
mkdir -p "$capture"
docker run --rm --network none -u "$(id -u):$(id -g)" -e HOME=/tmp -e JOBS="${JOBS:-4}" \
    -v "$PWD:/w" -v "$driver:/driver:ro" -w /w pinedra-arm bash -ec '
    cmake -S port -B build/gltest -DCMAKE_TOOLCHAIN_FILE=/w/port/arm.cmake \
        -DXW_GL98=ON -DXW_DRIVER=/driver -DCMAKE_BUILD_TYPE=Release
    cmake --build build/gltest -j "$JOBS"
'
# Load all symbols in the release build and validate the user's data read-only.
arm=(docker run --rm --platform linux/arm/v7 --ulimit core=0 --network none --tmpfs /tmp
     -v "$data:/data:ro" -v "$PWD/build/runtime/lib:/runtime:ro" -v "$game:/game:ro" -w /game
     -v "$PWD/build/gltest:/driver:ro" -e LD_LIBRARY_PATH=.:/driver:/runtime -e LD_BIND_NOW=1 -e XW_MODE="$mode" -e XW_DATA=/data -e XW_USER=/tmp/user
     -e HOME=/tmp -e SDL_VIDEODRIVER=dummy -e SDL_AUDIODRIVER=dummy)
"${arm[@]}" debian:bullseye-slim sh -ec 'mkdir /tmp/user; ./openxw --check-installation'

# Use the packaged resources, with an emulated GL device and temporary pilot storage.
run=$(mktemp -d "$capture/frame.XXXXXX")
"${arm[@]}" -v "$PWD/build/gltest/openxw:/game/openxw:ro" \
    -v "$PWD/build/gltest/libxw_io.so:/game/libxw_io.so:ro" \
    -e XW_HEIGHT -e XW_ASSET_FILTER -e XW_FULL_COCKPIT -e XW_DOS_REFERENCE -e XW_DOS_ORDERED -e XW_DOS_READBACK -e XW_DOS_DENSE \
    -v "$run:/capture" -e XW_CHASE_FX -e XW_TEST_TUNNEL -e XW_FX_TEST -e XW_RETAIN_TEST -e XW_THROTTLE_TEST -e XW_REFERENCE_SKY -e XW_CAPTURE_DIR=/capture "${opts[@]}" \
    debian:bullseye-slim sh -ec 'mkdir /tmp/user
        timeout 120 ./openxw --skip-intro'
python3 -B "$driver/tools/render_capture.py" "$run" --png "$run/result.png"
# Fail a blank frame even when all commands were accepted.
awk 'substr($2,3,6)!="000000" || substr($2,11,6)!="000000" {n++} END {exit n < 1000}' "$run/expect.txt"
mv "$run"/* "$capture/"
rmdir "$run"
echo "$capture/result.png"
