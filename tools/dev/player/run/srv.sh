# srv.sh NAME SAVE: a fresh server
[ -S /tmp/w/play_$1.sock ] && /tmp/w/pl $1 <<'X' >/dev/null 2>&1
g.close(); import os; os._exit(0)
X
rm -f /tmp/w/play_$1.sock
(cd /home/claude/outbreak-pc; setsid python3 tools/dev/player/play.py serve $1 $2 $3 > /tmp/w/serve_$1.log 2>&1 &)
while [ ! -S /tmp/w/play_$1.sock ]; do sleep .2; done
