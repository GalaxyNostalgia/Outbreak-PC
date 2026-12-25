# wrun.sh NAME SCENARIO STOP SEED [options]: the Windows build under Wine in a scenario from save_c5, random input; EXTRA="VAR=x" for its environment
n=$1; k=$2; st=$3; seed=$4; shift 4
R=""; at=2540; i=1; while [ $i -lt $k ]; do R="$R,RIGHT@$at+4"; at=$((at+54)); i=$((i+1)); done
o=$((54*(k-1))); IN="START@1950,CIRCLE@2150,CIRCLE@2350$R,CIRCLE@$((2550+o)),CIRCLE@$((2750+o)),CIRCLE@$((2950+o)),START@$((3150+o)),START@$((3200+o)),START@$((3250+o)),START@$((3300+o))"
IN="$IN$(python3 /tmp/claude-0/rin.py $seed 3600 $st)"
rm -rf /tmp/w/ws_$n; cp -r ~/outbreak-work/save_c5 /tmp/w/ws_$n; cd /tmp/w/win
OUTBREAK_STOP=$st OUTBREAK_GS_THREADS=1 WV="SDL_AUDIODRIVER=dummy $EXTRA" timeout 2500 sh /tmp/claude-0/wine.sh outbreak-f1.exe --keep-going --fast --input $IN --saves "Z:\\tmp\\w\\ws_$n" "$@" /root/outbreak-work/f1disc > /tmp/w/wine_$n.log 2>&1; echo "exit $?" >> /tmp/w/wine_$n.log
