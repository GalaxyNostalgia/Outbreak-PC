# sc2.sh "<extra input>" <stop>: scenario 2 from the save
cd /home/claude/outbreak-pc
rm -rf /tmp/claude-0/t/frames /tmp/claude-0/t/saves; mkdir -p /tmp/claude-0/t/frames; cp -r ~/outbreak-work/${SAVE:-save_s2} /tmp/claude-0/t/saves
rm -f /tmp/claude-0/t/reads.log; OUTBREAK_READLOG=/tmp/claude-0/t/reads.log OUTBREAK_STOP=$2 timeout ${TMO:-560} gdb -q -batch -x ${PY:-/tmp/claude-0/sc2.py} --args build/trace32/outbreak-f1 --keep-going --input START@1950,CIRCLE@2150,CIRCLE@2350,CIRCLE@2550,CIRCLE@2750,CIRCLE@2950,START@3150,START@3200,START@3250,START@3300$1 --saves /tmp/claude-0/t/saves --dump-frames /tmp/claude-0/t/frames ~/outbreak-work/f1disc > /tmp/claude-0/t/log 2>&1
grep -a "left out\|SIG\|^#\|NEED\|rror\|^\\$\|vu1" /tmp/claude-0/t/log | tail -${L:-40} | cut -c1-200
python3 tools/dev/sparse.py need /tmp/claude-0/t/reads.log > /tmp/claude-0/t/req.txt; [ -s /tmp/claude-0/t/req.txt ] && { echo "NEED DISC DATA"; head /tmp/claude-0/t/req.txt; }
ls /tmp/claude-0/t/frames | tail -1
