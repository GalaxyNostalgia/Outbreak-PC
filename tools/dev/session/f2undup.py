# drafts (f2[ghi]*.c) of functions that a macro in File 1's files makes, and that are right for File 2 as they are: out
import re,sys,pathlib
P=sys.argv[1]
sys.path.insert(0,'/home/claude/outbreak-pc/tools'); sys.path.insert(0,'/home/claude/outbreak-decomp/tools')
import gen_f2src as G
D=pathlib.Path('/home/claude/outbreak-decomp')
right=set()
for f in ('shared','use','written'):
    p=D/f'config/SLPM_656.92/{P}.{f}.txt'
    if p.exists(): right|={l.split()[0] for l in p.read_text().splitlines() if re.match(r'func_\w+(?: func_\w+)?$',l)}
for l in (D/f'config/SLPM_656.92/{P}.map.txt').read_text().splitlines():
    q=l.split()
    if len(q)>2 and q[0].startswith('func_') and q[2]=='same': right.add(q[0])
macros="\n"+"\n".join(h.read_text() for h in sorted((D/'include').glob('*.h')))
made={}
for c in (D/'src/SLPM_654.28'/P).glob('*.c'):
    if c.name.startswith('f2'): continue
    t=c.read_text()
    G.uses(t,lambda m:(made.update({x:c.name for x in G.makes(t+macros,m[0])}),m[0])[1])
print(len(made),'made by macros,',len([m for m in made if m in right]),'right')
n=0
for c in sorted((D/'src/SLPM_654.28'/P).glob('f2[ghijs]*.c')):
    t=c.read_text()
    for f in set(re.findall(r'(?m)^[A-Za-z][\w \*]*?\b(func_[0-9A-F]{8})\([^;{}]*\) \{',t)):
        if f in made and f in right:
            t2=re.sub(rf'(?ms)^(?!extern)[A-Za-z][\w \*]*?\b{f}\([^;{{}}]*\) \{{\n.*?^\}}\n\n?','',t,count=1)
            if t2!=t: t=t2; n+=1; print(c.name,f,made[f])
    if '-w' in sys.argv: c.write_text(t)
print(n)
