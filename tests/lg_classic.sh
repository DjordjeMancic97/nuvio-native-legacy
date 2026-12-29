#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
tmp=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-lg-classic.XXXXXX")
trap 'rm -rf "$tmp"' EXIT
sources=(tests/lg_sources.c tests/lg_classic.c tests/lg_classic_player.c tests/lg_classic_home.c tests/lg_guide.c tests/lg_search.c tests/lg_perfil.c)
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/streams.c|src/busca.c|src/guia.c|src/home.c|src/ajustes.c|src/player.c) continue;; esac
  sources+=("$source")
done
flags=(-DNV_LG_CLASSIC_UI=1 -Isrc -O0 -g)
if [ "$(uname -s)" = Darwin ]; then
  flags+=(-I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -Wno-deprecated-declarations -Wno-macro-redefined)
  libs=(-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL)
else
  flags+=(-D_GNU_SOURCE $(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib))
  libs=($(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -lm -lpthread -ldl)
fi
"${CC:-cc}" "${flags[@]}" "${sources[@]}" -o "$tmp/test" "${libs[@]}"
NUVIO_DADOS="$tmp" NUVIO_TESTE_DIR="$tmp" "$tmp/test" "$tmp"
