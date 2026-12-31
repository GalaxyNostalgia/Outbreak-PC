# fsrv.sh NAME [SAVE]: a File 2 server for the player, with a copy of the newest build
[ -S /tmp/w/play_$1.sock ] && timeout 10 python3 /tmp/w/f2play/play.py do $1 "g.close(); import os; os._exit(0)" >/dev/null 2>&1
rm -f /tmp/w/play_$1.sock; pkill -9 -f "f2exe_$1 " ; pkill -9 -f "play.py serve $1 "; rm -f /tmp/w/f2exe_$1; cp /tmp/w/win/bl/outbreak-f2 /tmp/w/f2exe_$1
cd /tmp/w/f2play; F2EXE=/tmp/w/f2exe_$1 setsid python3 play.py serve $1 ${2:-f2save0} > /tmp/w/serve_$1.log 2>&1 &
for i in $(seq 100); do [ -S /tmp/w/play_$1.sock ] && break; sleep .2; done
