# run4.sh NAME PLAYERS SCENARIO SECONDS SEED [HEALTHY]: a match with players that wander
sh /tmp/w/msrv.sh $1 $2
cd /tmp/w; (echo "MSC=$3; MCH=($5%8,($5+2)%8,($5+4)%8,($5+5)%8)"; cat mboot.py) | ./pl $1 > /tmp/w/out_$1.txt 2>&1
(echo "HEALTHY=${6:-True}"; echo "exec(open('/home/claude/outbreak-pc/tools/dev/player/wander.py').read())"; echo "wander($4,$5)") | ./pl $1 >> /tmp/w/out_$1.txt 2>&1
grep -h "left out\|x87\|crash\|smash" /tmp/w/g_$1*/log | sed 's/(v-blank.*//' | sort | uniq -c >> /tmp/w/out_$1.txt
echo done >> /tmp/w/out_$1.txt
