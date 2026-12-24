# sc3bg.sh name rooms stop: a tour in its own folder
cd /home/claude/outbreak-pc
D=/tmp/claude-0/r_$1; rm -rf $D; mkdir -p $D/frames; cp -r ~/outbreak-work/${SAVE:-save_s3} $D/saves; cp ~/outbreak-work/maps/${MAPF:-map3.json} $D/map.json
[ -n "$NOIN" ] && I="$NOIN" || I=$(python3 /tmp/claude-0/rin.py ${SEED:-5} 3400 $3)
MAP=$D/map.json ONLY=$2 STAY=${STAY:-450} FROM=3400 OUTBREAK_READLOG=$D/reads.log OUTBREAK_STOP=$3 timeout ${TMO:-900} gdb -q -batch -x ${PY:-/tmp/claude-0/rooms.py} --args build/${B:-trace32}/outbreak-f1 --keep-going --input START@1950,CIRCLE@2150,CIRCLE@2350,CIRCLE@2550,CIRCLE@2750,CIRCLE@2950,START@3150,START@3200,START@3250,START@3300$I --saves $D/saves $([ -n "$NODUMP" ] || echo --dump-frames $D/frames) ${DISC:-$HOME/outbreak-work/f1disc} > $D/log 2>&1
