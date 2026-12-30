#!/bin/sh
# next_f2.sh: next.sh for File 2. Builds, runs, and for the first function that isn't there: File 1's of the same place (if the map knows one), where its C is, and the lines of the originals that differ.
PC=$(cd "$(dirname "$0")/../.." && pwd); WORK=${OUTBREAK_WORK:-$HOME/outbreak-work}
DECOMP=$(grep -s "^OUTBREAK_DECOMP_DIR" "$PC/build/f2/CMakeCache.txt" | cut -d= -f2)
export OUTBREAK_DISC=f2disc; mkdir -p "$WORK/f2/frames" "$WORK/f2/saves"
cd "$PC" && ninja -C build/f2 2>&1 | grep -E "error:|undefined reference|isn.t|multiple def" | grep -v "^FAILED: gen" | head -20
rm -f "$WORK"/f2/frames/*.ppm "$WORK/f2/reads.log"
OUTBREAK_READLOG="$WORK/f2/reads.log" timeout ${T:-60} ./build/f2/outbreak-f2 ${INPUT:+--input $INPUT} ${ARGS} --saves "$WORK/f2/saves" --dump-frames "$WORK/f2/frames" "$WORK/f2disc" > "$WORK/f2/run.log" 2>&1
grep -v "display: wrote\|ld.so" "$WORK/f2/run.log" | tail -${N:-5}
python3 "$PC/tools/dev/sparse.py" need "$WORK/f2/reads.log" > "$WORK/f2/req.txt"
[ -s "$WORK/f2/req.txt" ] && echo "NEED DISC DATA: $(wc -l < "$WORK/f2/req.txt") ranges in $WORK/f2/req.txt"
f=$(grep -o "the game called [a-z_0-9A-F]*" "$WORK/f2/run.log" | tail -1 | awk '{print $4}'); [ -z "$f" ] && exit 0
t=main; case $f in *__*) t=${f%%__*}; f=${f#*__};; esac
cd "$DECOMP" && python3 -I tools/dev/f2pair.py $t $f
