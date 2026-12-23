# alike.py ovl listfile: for each function, the functions already in C whose instructions are most like it
import re,sys,difflib,glob
R='/home/claude/outbreak-decomp/'
ovl=sys.argv[1]; F=open(sys.argv[2]).read().split()
s=open(R+'asm/SLPM_654.28/%s/text.s'%ovl).read()
fn={}
for m in re.finditer(r'glabel (func_\w+)\n(.*?)endlabel',s,re.S):
    b=[]
    for l in m[2].splitlines():
        l=re.sub(r'/\*.*?\*/','',l).strip()
        if not l or l=='nop' or l.startswith('.L') or l.endswith(':'): continue
        o=l.split(None,1); a=o[1] if len(o)>1 else ''
        k=re.search(r'(-?0x[0-9A-F]+)\(\$[^sg]|(-?0x[0-9A-F]+)$|(func_\w+)|(-?0x[0-9A-F]+)\(\$s',a)
        b.append(o[0]+(' '+k[0] if k else ''))
    fn[m[1]]=b
where={}
for f in glob.glob(R+'src/SLPM_654.28/%s/*.c'%ovl):
    for m in re.finditer(r'^[\w ]+\**(func_[0-9A-F]{8})\([^;]*\) \{',open(f).read(),re.M): where[m[1]]=f.split('/')[-1]
from collections import Counter
cn={k:Counter(v) for k,v in fn.items()}
for f in F:
    f='func_'+f; a=fn[f]; c=[]
    if len(a)<12: continue
    for g in where:
        if g not in fn or g==f or not (0.5<len(fn[g])/len(a)<2): continue
        o=2*sum((cn[f]&cn[g]).values())/(len(a)+len(fn[g]))
        c.append((o,g))
    c.sort(reverse=True)
    r=sorted(((difflib.SequenceMatcher(None,a,fn[g],False).ratio(),g) for o,g in c[:12]),reverse=True)[:2]
    print(f,len(a),' '.join('%.2f %s %s(%d)'%(x,g,where[g],len(fn[g])) for x,g in r))
