# takes out of f2*.c what the linker found twice (the one beside File 1's stays)
import re,pathlib
log=open('/tmp/w/win/bl.log').read(); D=pathlib.Path('/home/claude/outbreak-decomp/src/SLPM_654.28')
for m in re.finditer(r"gen/src/(\w+)/(\w+\.c):(\d+): multiple definition of `(\w+?)__(func_\w+)'[^\n]*?gen/src/\w+/(\w+\.c):\d+: first",log):
    t,c1,_,ov,f,c2=m.groups(); fs=[c for c in (c1,c2) if c.startswith('f2')]
    if not fs: print('both of File 1:',f,c1,c2); continue
    p=D/t/fs[0]; s=p.read_text()
    # by its name in File 1 when it has one
    names=[f,'F2_'+f]
    for l in open(f'/home/claude/outbreak-decomp/config/SLPM_656.92/{t}.map.txt'):
        q=l.split()
        if len(q)>1 and q[1]==f: names.append(q[0])
    for n in names:
        s2=re.sub(rf'(?ms)^(?!extern)[A-Za-z][\w \*(),]*?\b{n}\([^;{{}}]*\) \{{\n.*?^\}}\n\n?','',s,count=1)
        if s2!=s: p.write_text(s2); print(f,n,'out of',fs[0]); break
    else: print('not found',f,fs)
