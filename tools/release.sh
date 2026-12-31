#!/bin/bash
# The package for players: bash tools/release.sh        -> dist/. LLVM=FOLDER: LLVM's own release for Windows. PYTHON=FOLDER: Python 3.12 (its files are packed)
cd "$(dirname "$0")/.." || exit 2; K=$(cat kit.txt); export PORT_GAME="$(cygpath -m "$PWD")"; mkdir -p analysis; V=$(python $K/tools/game_file.py value game.version | tr -d '\r'); N=Mercenaries2PS3
end() { echo "$*"; exit 1; }
L=${LLVM:-/c/Program Files/LLVM}; PY=${PYTHON:-$LOCALAPPDATA/Programs/Python/Python312}; PY=$(cygpath -u "$PY"); P=build/llvm-pack; d=dist/$N-$V-windows-x64; z=dist/$N-v$V-Windows-x64.zip
number() { "$1" --version 2>/dev/null | head -1 | sed 's/.*version \([0-9.]*\).*/\1/'; }
said=$(number "$L/bin/clang-cl.exe"); grep -q "Clang and LLD $said)" launcher/packaging/LICENCES.txt || end "LICENCES.txt does not name Clang '$said' (from $L)"
[ -e "$PY/python.exe" ] && [ -e "$PY/python312.dll" ] || end "Python 3.12 is not in $PY: PYTHON=FOLDER"
[ -e "launcher/packaging/Mercenaries 2 - Guide.pdf" ] || end "the guide is missing: docs/BUILDING.md, step 4"
for x in "$d" "$d.zip" "$z" "$z.sha256"; do [ -e "$x" ] && end "$x is there already: remove it first"; done
# make_release.ps1 looks for a folder called lib/clang/20: a copy of only what is packed, under that name (LICENCES.txt says the true version)
[ "$(number $P/bin/clang-cl.exe)" = "$said" ] && [ -e $P/bin/lld-link.exe ] || { mkdir -p $P/bin $P/lib/clang/20 && cp "$L/bin/clang-cl.exe" "$L/bin/lld-link.exe" $P/bin/ && cp -r "$L"/lib/clang/${said%%.*}/include $P/lib/clang/20/ || exit 1; }
touch launcher/src/options.cpp      # what the package is made of must not be newer than the program
python $K/tools/run_queue.py --build --minutes 60 python $K/launcher/build.py program config tests --input-layer --jobs ${JOBS:-5} > analysis/build_release.txt 2>&1 || { grep -nE 'error' analysis/build_release.txt | cut -c1-300; exit 1; }
powershell -NoProfile -ExecutionPolicy Bypass -File $K/tools/make_release.ps1 -NoZip -LLVM $P -Python "$(cygpath -w "$PY")" > analysis/make_release.txt 2>&1 || { tail -14 analysis/make_release.txt | cut -c1-400; exit 1; }
tail -4 analysis/make_release.txt | cut -c1-300; python $K/launcher/packaging/make_zip.py "$d" "$z" || exit 1
# RecompLauncher wants the file in the repository too: the same one, to be committed before the release
cmp -s "$d/recomplauncher.json" recomplauncher.json || { cp "$d/recomplauncher.json" recomplauncher.json; echo "recomplauncher.json has changed: commit it"; }
