#!/bin/bash
set -euo pipefail
src=$1
work=$2
x=$src/engine
docker run --rm --network none -u "$(id -u):$(id -g)" -e HOME=/tmp -e JOBS="${JOBS:-4}" \
    -v "$src:/w" -v "$work/runtime:/w/build/runtime:ro" -w /w pinedra-arm bash -ec '
    cmake -S port -B build/obj -DCMAKE_TOOLCHAIN_FILE=/w/port/arm.cmake -DCMAKE_BUILD_TYPE=Release
    cmake --build build/obj -j "$JOBS"
    arm-linux-gnueabihf-strip build/obj/openxw build/obj/libxw_io.so
    arm-linux-gnueabihf-readelf -d build/obj/openxw build/obj/libxw_io.so | grep NEEDED
    # Exporting static SDL3 symbols would interpose on the runtime SDL2 ABI.
    if arm-linux-gnueabihf-nm -D build/obj/openxw | grep " SDL_"; then exit 1; fi
'
out=$work/openxw-mister
mkdir -p "$out/resources/aeron"
install -m 755 "$src/build/obj/openxw" "$src/build/obj/libxw_io.so" "$(dirname "$0")/run.sh" "$out/"
install -m 644 "$(dirname "$0")/VERSION" "$x/LICENSE" "$out/"
install -m 644 "$x/aeron/third_party/libyaml/License" "$out/LICENSE.libyaml"
install -m 644 "$x/src/imuse/third_party/nuked-opl3-fast/LICENSE" "$out/LICENSE.opl3"
install -m 644 "$src/build/SDL/LICENSE.txt" "$out/LICENSE.SDL3"
install -m 644 "$x/aeron/config/scene3d_defaults.yaml" "$out/resources/aeron/"
sed -e 's/version: xw98/version: xw94/g' -e 's/arrangement: windows/arrangement: gmid/' \
    -e 's/update_rate: unlocked/update_rate: native/' -e 's/hdr_output: true/hdr_output: false/' \
    -e '/^# Flight starts in modern mode/d' "$x/resources/config.yaml" > "$out/resources/config.yaml"
