# one.sh target file.c [func]: File 2's difftest of one file, written into tested.txt
cd /home/claude/outbreak-decomp; t=$1; f=$2
python3 -I tools/dev/difftest.py $t --f2 --all --file $f ${3:+--func $3} -n ${NR:-100} --json /tmp/w/one.json $4 2>&1 | cut -c1-${W:-220} | grep -v " skip\|absent"
python3 - $t <<'P'
import json,re,sys
t=sys.argv[1]; p=f'/home/claude/outbreak-decomp/config/SLPM_656.92/{t}.tested.txt'; L=open(p).read().splitlines()
back={m[1]:m[0] for m in re.findall(r"(?m)^(func_\w+) (func_\w+) ",open(p.replace('tested','map')).read())}
r={x[1]:x[3] for x in json.load(open('/tmp/w/one.json')) if isinstance(x[3],dict)}
for g,d in r.items():
    bad=sum(v for k,v in d['bad'].items() if k.isdigit())
    if g in back and not bad and d['ok']>=20:
        L=[l for l in L if not l.startswith(back[g]+' ')]+[f"{back[g]} {g} right {d['ok']} {d['cov']}"]
L=[L[0]]+sorted(L[1:]); open(p,'w').write("\n".join(L)+"\n")
P
