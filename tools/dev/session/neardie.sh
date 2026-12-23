# door.sh "<extra input>" <stop>  (env AT ZONE END): a run under gdb with door.py
cd /home/claude/outbreak-pc
I=START@1300,CIRCLE@1700,CIRCLE@1900,CIRCLE@2100,CIRCLE@2300,CIRCLE@2500,CIRCLE@2700,START@2900,START@3000,START@3100
rm -rf /tmp/claude-0/t/frames; mkdir -p /tmp/claude-0/t/frames
rm -f /tmp/claude-0/t/reads.log; OUTBREAK_READLOG=/tmp/claude-0/t/reads.log OUTBREAK_STOP=$2 timeout 580 gdb -q -batch -x /tmp/claude-0/neardie.py --args build/trace32/outbreak-f1 --keep-going --input $I,$1 --saves /tmp/claude-0/t/saves --dump-frames /tmp/claude-0/t/frames ~/outbreak-work/f1disc > /tmp/claude-0/t/log 2>&1
grep -a "^zone\|^tick\|left out\|SIG\|^#\|NEED\|error\|Error" /tmp/claude-0/t/log
python3 tools/dev/sparse.py need /tmp/claude-0/t/reads.log > /tmp/claude-0/t/req.txt; [ -s /tmp/claude-0/t/req.txt ] && echo "NEED DISC DATA"
