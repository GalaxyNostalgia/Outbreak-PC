import json,re,glob,os
c=json.load(open('/home/claude/outbreak-pc/config/f1.json'))['owners']
D='/home/claude/outbreak-decomp'
def starts(o):
    r=set()
    for f in glob.glob(f'{D}/**/{o}/**/*.s',recursive=True):
        for l in open(f,errors='ignore'):
            m=re.match(r'\s*glabel (func_\w+)',l)
            if m: r.add(int(m[1][5:],16))
    return r
S={o:starts(o) for o in('single','netaq')}
print({o:len(s) for o,s in S.items()})
use={}
for f in glob.glob(D+'/src/SLPM_654.28/*/*.c'):
    o=f.split('/')[-2]
    if o in('single','netaq'): continue
    for m in re.finditer(r'func_(008[2-9][0-9A-F]{4})\b',open(f).read()): use.setdefault(m[1],set()).add(o+'/'+os.path.basename(f))
for a in sorted(use):
    if 'func_'+a not in c: print(a,'single' if int(a,16) in S['single'] else '','netaq' if int(a,16) in S['netaq'] else '',use[a])
