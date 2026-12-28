# stop.sh NAME...: ends test sessions
for n in "$@"; do echo 'g.close(); import os; os._exit(0)' | timeout 5 /tmp/w/pl $n >/dev/null 2>&1; done
