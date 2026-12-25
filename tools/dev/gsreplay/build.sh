#!/bin/sh
# build.sh [out]: gsreplay, 32 bits like the game (so the rasterizer does the very same arithmetic)
cd "$(dirname "$0")/../../.." || exit 1
O=${1:-build/gsreplay}; T=$O.o; mkdir -p "$T"
F="-m32 -g -msse2 -mfpmath=sse -fno-pie -Isrc -Ithird_party/khronos -fno-strict-aliasing -Wall -Wextra -Wno-unused-parameter"
X="-std=c++17 -fno-exceptions -fno-rtti"
for f in gs.c log.c glcontext.c; do gcc $F -O2 -c src/$f -o "$T/$f.o" || exit 1; done
gcc $F -O2 -c tools/dev/gsreplay/replay.c -o "$T/replay.o" || exit 1
g++ $F $X -O3 -msse4.1 -c src/gsraster.cpp -o "$T/gsraster.o" || exit 1
for f in texcache.cpp gpu.cpp; do g++ $F $X -O2 -c src/$f -o "$T/$f.o" || exit 1; done
g++ -m32 -no-pie -o "$O" "$T"/*.o -lm -lpthread -ldl
