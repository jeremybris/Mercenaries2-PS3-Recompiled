#!/bin/bash
# One hidden test run: bash tools/run.sh NAME [SECONDS]     log, pictures and saves in build/runs/NAME. More TMX_ variables may stand in front.
cd "$(dirname "$0")/.." || exit 2
name=${1:?name}; seconds=${2:-40}; o=build/runs/$name
case "$name" in *[!A-Za-z0-9_-]*) echo "bad name"; exit 2;; esac
mkdir -p "$o"; : > "$o/log.txt"
export TMX_EXACT_REPORTS=${TMX_EXACT_REPORTS-1} TMX_DIRECT=${TMX_DIRECT-1} TMX_RELAY=${TMX_RELAY-1} TMX_RELAY_SHOW=${TMX_RELAY_SHOW-1} TMX_ANSWERS=${TMX_ANSWERS-1} TMX_ABOVE=${TMX_ABOVE-1} TMX_RING=${TMX_RING-ram}      # as [start] of game.txt says
export TMX_HIDDEN_WINDOW=${TMX_HIDDEN_WINDOW-1} TMX_SECONDS=$seconds TMX_LOG=$o/log.txt TMX_USER=${TMX_USER-$o/user} TMX_NO_BOX=1
python $(cat kit.txt)/tools/run_queue.py --minutes ${MINUTES-4} "$(cygpath -m "$PWD")/build/runtime/tmx.exe" > "$o/out.txt" 2>&1; echo "exit $?"
