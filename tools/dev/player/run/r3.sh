# r3.sh NAME PLAYERS SCENARIO SECONDS SEED HEALTHY : like run4.sh, the first two in third person
cd /tmp/w; sh msrv.sh $1 $2
(echo "MSC=$3; MCH=($5%8,($5+2)%8,($5+4)%8,($5+5)%8)"; cat mboot.py; echo 'for p in P[:2]: p.on3()') | ./pl $1 > out_$1.txt 2>&1
(echo "HEALTHY=$6"; echo "exec(open('/home/claude/outbreak-pc/tools/dev/player/wander.py').read())"; echo "wander($4,$5)") | ./pl $1 >> out_$1.txt 2>&1
