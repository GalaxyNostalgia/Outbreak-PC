# tall.sh part [n]: every C function of a part for File 2 beside its original -> /tmp/w/tall_part.json
cd /home/claude/outbreak-decomp; P=$1; N=${2:-60}; W=build/difftest; mkdir -p $W/tall
python3 -I ../outbreak-pc/tools/gen_f2src.py --decomp . --out $W/f2 --all > /dev/null
ls $W/f2/src/$P/*.c | xargs -n1 basename | xargs -P4 -I{} timeout 280 python3 -I tools/dev/difftest.py $P --f2 --all --same-source -n $N --file {} --json $W/tall/$P.{}.json > /tmp/w/tall_$P.log 2>&1
python3 - $P <<'P2'
import glob,json,sys
r=[]
for f in glob.glob(f'build/difftest/tall/{sys.argv[1]}.*.json'):
    r+=[(f.split('.')[-3]+'.c',x) for x in json.load(open(f))]
json.dump(r,open(f'/tmp/w/tall_{sys.argv[1]}.json','w')); print(len(r),r[0] if r else '')
P2
