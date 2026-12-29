# msrv.sh NAME N SAVE
[ -S /tmp/w/play_$1.sock ] && echo 'm.end(); import os; os._exit(0)' | timeout 10 /tmp/w/pl $1 >/dev/null 2>&1
rm -f /tmp/w/play_$1.sock
(cd /home/claude/outbreak-pc; setsid env SERVER_ARGS="$SARGS" python3 tools/dev/player/match.py serve $1 ${2:-2} ${3:-save_c5} > /tmp/w/serve_$1.log 2>&1 &)
while [ ! -S /tmp/w/play_$1.sock ]; do sleep .2; done
