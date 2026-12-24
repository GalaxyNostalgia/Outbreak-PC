# play.sh name save seed from stop: random input from a scenario's save, no debugger
D=/tmp/w/p_$1; rm -rf $D; mkdir -p $D; cp -r ~/outbreak-work/$2 $D/saves
S=START@1950,CIRCLE@2150,CIRCLE@2350,CIRCLE@2550,CIRCLE@2750,CIRCLE@2950,START@3150,START@3200,START@3250,START@3300
[ $2 = saves ] && S=START@1300,CIRCLE@1700,CIRCLE@1900,CIRCLE@2100,CIRCLE@2300,CIRCLE@2500,CIRCLE@2700,START@2900,START@3000,START@3100
OUTBREAK_TRACE_VU=1 OUTBREAK_STOP=$5 timeout 900 /home/claude/outbreak-pc/build/trace32/outbreak-f1 --keep-going --input $S$(python3 /tmp/claude-0/rin.py $3 $4 $5) --saves $D/saves ~/outbreak-work/f1disc > $D/log 2>&1
echo "== $1 exit $?"; grep -a "left out\|SIG\|rash\|vu1: program 0\|unknown\|address\|NaN\|x87" $D/log | cut -c1-170 | sort | uniq -c | sort -rn | head -30
