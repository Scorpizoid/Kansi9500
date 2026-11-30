#!/bin/sh
# cubetest.sh - build Cube.cpp on the PC with the host GCC, render test frames and
# make tools/out/sheet.png (all frames side by side, 2x).

TOOLS=$(cd "$(dirname "$0")" && pwd)
GXX="$TOOLS/../../GBA9500/tools/dl/mingw64/bin/g++.exe"
OUT="$TOOLS/out"
mkdir -p "$OUT"

"$GXX" -std=gnu++98 -O2 -Wall -Wextra -Wno-unused-parameter -I"$TOOLS/host" -I"$TOOLS/.." \
    "$TOOLS/cubetest.cpp" "$TOOLS/../Cube.cpp" -o "$OUT/cubetest.exe" || exit 1
"$OUT/cubetest.exe" "$OUT" || exit 1
python -I "$TOOLS/sheet.py" "$OUT"
