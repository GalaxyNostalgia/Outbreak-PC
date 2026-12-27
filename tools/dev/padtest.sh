#!/bin/sh
# The controller code against made-up controllers (needs libsdl2-dev): sh tools/dev/padtest.sh
cd "$(dirname "$0")/../.." || exit 1
D=${OUTBREAK_DECOMP_DIR:-../outbreak-decomp}; o=$(mktemp -d)
gcc -g -w -DHAVE_SDL2 -DPLATFORM_PC -DNON_MATCHING -Isrc -I$D/include tools/dev/padtest.c src/pad.c src/padmap.c src/settings.c src/keys.c $(sdl2-config --cflags --libs) -lm -o $o/padtest && cd $o && ./padtest
