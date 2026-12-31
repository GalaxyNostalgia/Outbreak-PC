# f2proto.sh <build folder of the PC build for File 2>: protocheck.py on File 2's source as the compiler sees it
B=${1:-/tmp/w/win/bl}; T=/tmp/w/f2proto; rm -rf $T; mkdir -p $T/root/tools/dev $T/root/src $T/dec/src $T/dec/include
cp /home/claude/outbreak-pc/tools/dev/protocheck.py $T/root/tools/dev/
ninja -C $B -t compdb > $T/db.json
python3 - $T $B <<'P'
import json,sys,subprocess,re,os
from concurrent.futures import ThreadPoolExecutor
T,B=sys.argv[1:3]
def one(e):
    f=e['file']; c=e['command']
    if not f.endswith('.c') or '/third_party/' in f: return
    if ' -c ' not in c: return
    a=re.sub(r' -o \S+','',c); a=re.sub(r' -MD| -MT \S+| -MF \S+','',a).replace(' -c ',' -E -P ')
    r=subprocess.run(a,shell=True,cwd=e['directory'],capture_output=True,text=True)
    n=re.sub(r'.*/(gen/)?','',os.path.dirname(f))+'_'+os.path.basename(f); open(f'{T}/dec/src/{n}','w').write(r.stdout)
s={}
for e in json.load(open(T+'/db.json')): s[e['file']]=e
with ThreadPoolExecutor(8) as x: list(x.map(one,s.values()))
P
python3 -I $T/root/tools/dev/protocheck.py $T/dec
