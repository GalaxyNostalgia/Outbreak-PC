# fin.sh name stop input: hellfire's hall, the boss killed at 3560, our player put at the front door at tick 700 (vb 5317)
env PUTN=1 FIRST=90 STAY=90000 EVERY=300 FLAGS=50 FLAGLOG=1 ZONES=${Z:-690} NOIN="$3" PY=/tmp/claude-0/hits.py FN=func_0057EFA0 HITS=3560:0:0:5000 PUT=${P:-35,700,10450,300,7800,-32768} TMO=1500 sh /tmp/w/r4.sh $1 35 $2 > /tmp/w/o_$1 2>&1
grep -a "left out\|SIG\|FLAGS\|sofdec\|^THINGS\|^ROOM\|^PUT\|STATE\|overlay\|^#" /tmp/claude-0/r_$1/log | cut -c1-200 | tail -${N:-30}
