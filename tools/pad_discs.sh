#!/bin/bash
# Does START on a pretended DualSense get past the title? bash tools/pad_discs.sh [SECONDS] [DISC ...]: one short hidden run for each folder of build/pad_discs (full, novo = without the English voices, films = with the two logo films, both).
cd "$(dirname "$0")/.." || exit 2
s=${1:-48}; shift; [ $# = 0 ] && set -- novo films both
P=""; for t in $(seq 9 4 "$s"); do P="$P$t:start,$((t+2)):cross,"; done; export TMX_PLUG="${TMX_PLUG-${P%,}}" TMX_SHOT_AT=+4s
for v; do
    export TMX_DISC="$(cygpath -m "$PWD")/build/pad_discs/$v" TMX_SHOT=build/runs/pad_$v/shots; bash tools/run.sh "pad_$v" "$s"
    if grep -q 'SHELL_MAINMENU.BIK as' "build/runs/pad_$v/log.txt"; then echo "$v: main menu"; elif tail -n +1 "build/runs/pad_$v/log.txt" | grep 'MOVIES/' | tail -1 | grep -qE '(EA|PANDEMIC).BIK as'; then echo "$v: still in the logo films, or at the title after them: look at the pictures"; else echo "$v: NEVER past the title"; fi
done
