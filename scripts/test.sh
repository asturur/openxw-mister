#!/bin/bash
# Test the title under ARM emulation without a core, network or game files.
set -euo pipefail
cd "$(dirname "$0")/.."
work=${1:-$PWD/build}
game=$work/openxw-mister
test -x "$game/openxw"
test -z "$(find "$game" -iname '*.lfd' -o -iname '*.gog' -o -iname '*.pnl' -o -iname '*.xwi')"
docker run --rm --platform linux/arm/v7 --ulimit core=0 --network none --tmpfs /tmp \
    -v "$game:/game:ro" -v "$work/runtime/lib:/runtime:ro" -w /game \
    -e LD_LIBRARY_PATH=.:/runtime -e LD_BIND_NOW=1 -e XW_DATA=/tmp/data -e XW_USER=/tmp/user \
    -e HOME=/tmp -e SDL_VIDEODRIVER=dummy -e SDL_AUDIODRIVER=dummy debian:bullseye-slim bash -ec '
    mkdir -p /tmp/user /tmp/data/{resource,cp,mission,classic}
    timeout 15 ./openxw --self-test
    if ./openxw --check-installation >/tmp/log 2>&1; then exit 1; fi
    grep "RESOURCE/MAINMENU.LFD" /tmp/log
    cd /tmp/data
    for f in resource/{mainmenu,blast,sfx,speech,xwing,species,adlib,roland,gmidi,lgmusic,tlmusic,inmusic,missions}.lfd \
        resource/bwing.cft cp/{xwing,ywing,awing,bwing}{p.pnl,.int} cp/{parts,camerap}.pnl cp/{camera,film}.lfd \
        tiny.fnt micro.fnt vga.pac; do echo synthetic > "$f"; done
    cd /game
    ./openxw --check-installation
    mkdir /tmp/data/ivfiles
    if ./openxw --check-installation >/tmp/log 2>&1; then exit 1; fi
    grep "1998" /tmp/log
'
