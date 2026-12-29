#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
d=$(mktemp -d)
trap 'rm -rf "$d"' EXIT
flags=(-DNV_LG_CLASSIC_UI=1 -ffunction-sections -fdata-sections -Isrc -O1)
if [[ $(uname) == Darwin ]]; then
 flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wl,-dead_strip)
else
 flags+=($(pkg-config --cflags sdl2) -Wl,--gc-sections -lm)
fi
cc "${flags[@]}" tests/bingepile.c src/js.c src/qr.c -o "$d/test"
"$d/test"
