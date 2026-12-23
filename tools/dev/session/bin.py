# bin.py ovl addr [n words | s]: bytes of an overlay / main
import sys,glob,re,struct
R='/home/claude/outbreak-decomp/'
def dump(sym,n=24):
    for o in ('single','game','main','submain'):
        for f in sorted(glob.glob(R+f'asm/SLPM_654.28/{o}/data/*.s')):
            s=open(f).read(); m=re.search(rf"[dj]label {sym}\n(.*?)(?=\nenddlabel|\Z)",s,re.S)
            if m: print(sym,o); print("\n".join(re.sub(r'/\*.*?\*/','',l).strip() for l in m[1].split('\n')[:n])); return
    print(sym,'?')
a=sys.argv[1:]
n=24
if a and a[0].isdigit() and len(a[0])<4: n=int(a.pop(0))
for x in a: dump(x,n)
