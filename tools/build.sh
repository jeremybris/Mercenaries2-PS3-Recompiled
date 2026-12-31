#!/bin/bash
# Builds what changed: the SPU programs, the game's program, the runtime, and links: bash tools/build.sh
cd "$(dirname "$0")/.." || exit 2
K=$(cat kit.txt); mkdir -p analysis build; Q="python $K/tools/run_queue.py --build python"
python $K/tools/film_script.py build/film_scripts.h src/film/pause.py src/film/shell.py --before src/film/common.py || exit 1      # the scripts of our menu page
cmp -s build/film_scripts.h src/film_scripts.h || cp build/film_scripts.h src/film_scripts.h
if [ hooks.txt -nt generated/.translated ]; then      # a function that is not in the translation's list is never taken over, and nothing says so (29 December 2026: seven of split-screen's)
    $Q $K/tools/translate_game.py ppu > analysis/translate.log 2>&1 || { tail -5 analysis/translate.log; echo "translate failed"; exit 1; }; touch generated/.translated; echo "translated anew"
fi
for part in spu game runtime; do      # all three every time: after an update of the kit old libraries don't fit (27 December 2026: a stop at the first SPU thread)
    $Q $K/tools/build_$part.py 12 > analysis/build_$part.log 2>&1; r=$?
    grep -nE 'error|undefined|first: ' analysis/build_$part.log | cut -c1-300 | head -20; echo "build $part rc $r"; [ $r = 0 ] || exit $r
done
python $K/tools/make_exe.py > analysis/build_exe.log 2>&1; r=$?; tail -1 analysis/build_exe.log; echo "Mercenaries 2.exe rc $r"      # what the player opens: starts build/runtime/tmx.exe with [start] of game.txt. An open one is left as it is
exit $r
