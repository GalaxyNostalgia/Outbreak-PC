# batch.sh part lo hi n prefix [max]: the functions left there, n at a time, each lot in a file of its own (prefix + its first address)
cd /home/claude/outbreak-decomp; P=$1; LO=$2; HI=$3; N=$4; X=$5; M=${6:-999}
python3 -I ../outbreak-pc/tools/gen_f2src.py --decomp . --out ../outbreak-pc/build/f2/gen > /dev/null
sh /home/claude/outbreak-pc/tools/dev/session/f2left.sh $P $LO $HI | tr ' ' '\n' > /tmp/w/batch_$P.lst
split -l $N /tmp/w/batch_$P.lst /tmp/w/batch_$P.x.; k=0
for l in /tmp/w/batch_$P.x.*; do
  [ -f /tmp/w/stop ] && break; k=$((k+1)); [ $k -gt $M ] && break
  a=$(head -1 $l | sed 's/^00//'); echo "=== $(date +%H:%M) $a ($(wc -l < $l))"
  timeout 2400 python3 tools/dev/f2auto.py $P $X$a.c $(cat $l) > /tmp/w/log_${P}_$a.txt 2>&1
  grep "^taken\|^M2C\|^after\|Error\|^into" /tmp/w/log_${P}_$a.txt | cut -c1-120
  cp build/f2auto/v0.c /tmp/w/v0_$X$a.c; cp build/f2auto/v1.c /tmp/w/v1_$X$a.c; [ -f build/f2auto/$X$a.c.left.c ] && cp build/f2auto/$X$a.c.left.c /tmp/w/left_$X$a.c
  python3 -I ../outbreak-pc/tools/gen_f2src.py --decomp . --out ../outbreak-pc/build/f2/gen > /dev/null
done; rm -f /tmp/w/batch_$P.x.*; echo done
