#!/bin/bash
cd "$(dirname "$0")"
. /media/fat/pinedra/settings.sh openxw-gl98
[ "$pnd_data_ok" ] || exit 1
export LD_LIBRARY_PATH="$PWD:/media/fat/pinedra/lib" PND_MODE=960x720
export XW_DATA="$pnd_data" XW_USER=/tmp/openxw-training PND_STATS=45 XW_STATS=1 XW_TRAIN=1
if [ "$XW_MODE" = 1994 ]; then
    export XW_DATA="$pnd_data/1994" XW_USER=/tmp/openxw-training94
elif [ "$XW_MODE" = 320 ]; then
    export XW_MODE=320 XW_DATA="$pnd_data/1993" XW_USER=/tmp/openxw-training93
fi
mkdir -p "$XW_USER"
export XW_BENCH_SECONDS=36
exec ./openxw-training --skip-intro
