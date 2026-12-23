# many.sh <stop> seeds...: random runs, two at a time, no frames; what was left out and how each ended
cd /home/claude/outbreak-pc; cmake --build build/trace32 2>&1 | grep -E " error|undefined|isn.t|owners"
S=$1; shift; B=START@1300,CIRCLE@1700,CIRCLE@1900,CIRCLE@2100,CIRCLE@2300,CIRCLE@2500,CIRCLE@2700,START@2900,START@3000,START@3100
one() { mkdir -p /tmp/claude-0/many/$2/saves; cd /tmp/claude-0/many/$2; OUTBREAK_GS_THREADS=1 OUTBREAK_STOP=$1 timeout 560 /home/claude/outbreak-pc/build/trace32/outbreak-f1 --headless --keep-going --input $B,$(python3 /tmp/claude-0/rnd.py $2 $1) --saves saves ~/outbreak-work/f1disc >log 2>&1; echo "seed $2: exit $? $(tail -1 log | cut -c1-90)"; }
while [ $# -gt 0 ]; do one $S $1 & [ -n "$2" ] && one $S $2 & wait; shift; [ $# -gt 0 ] && shift; done
cat /tmp/claude-0/many/*/log | grep -a "left out\|warn" | sed 's/ (v-blank.*//' | sort | uniq -c | sort -rn
