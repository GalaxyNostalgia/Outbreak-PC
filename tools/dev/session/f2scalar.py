# f2scalar.py [-w]: drafts that use a table's address (`D_X` bare) where File 2's original loads the word there: the draft was tested with a declaration of its own ("extern s32 D_X"), the file has
# "extern T D_X[]". -w writes `*D_X`-like uses (D_X[0]).
import re,subprocess,sys,pathlib,shutil
from concurrent.futures import ThreadPoolExecutor
D=pathlib.Path('/home/claude/outbreak-decomp'); T=pathlib.Path('/tmp/w/f2bytes')
F='-m32 -fsyntax-only -msse2 -fno-builtin -w -DPLATFORM_PC -DNON_MATCHING -DVERSION_F2 -std=gnu11'.split()
mp={};asm={};rev={}
for t in('main','submain','demo','game','single'):
    for l in (D/f'config/SLPM_656.92/{t}.map.txt').read_text().splitlines()+(D/f'config/SLPM_656.92/{t}.shared.txt').read_text().splitlines():
        q=l.split()
        if len(q)>1 and q[0].startswith('func_') and q[1].startswith('func_'): mp[(t,q[0])]=q[1]
        if len(q)==3 and q[1]=='=' and q[0].startswith('D_'): rev[(t,q[0])]=int(q[2],16)
    for m in re.finditer(r'(?ms)^glabel (func_[0-9A-F]{8})\n(.*?)^endlabel',(D/f'asm/SLPM_656.92/{t}/text.s').read_text()): asm[(t,m[1])]=m[2]
def kinds(body):
    k={}
    for m in re.finditer(r'(\w+)\s+\$\w+,(?: \$\w+,)? %lo\(D_([0-9A-F]{6,8})\)(\()?',body):
        k.setdefault(int(m[2],16),set()).add(m[1])
    for m in re.finditer(r'(\w+)\s+\$\w+, \(0x([0-9A-F]+) & 0xFFFF\)\(',body): k.setdefault(int(m[2],16),set()).add(m[1])
    return k
shutil.rmtree(T,ignore_errors=True); T.mkdir()
shutil.copytree(D/'src/SLPM_654.28',T/'dec/src/SLPM_654.28'); [ (T/'dec'/x).symlink_to(D/x) for x in ('include','config','tools','asm','orig') ]
todo=[]
for c in sorted((D/'src/SLPM_654.28').glob('*/*.c')):
    s=c.read_text(); marks=[]; t=c.parent.name
    if t not in ('main','submain','demo','game','single'): continue
    if c.name.startswith('f2'): bl=[(m.start(),m[0],m[1]) for m in re.finditer(r'(?ms)^(?!extern)[A-Za-z][^;=\n]*?\b((?:F2_)?func_[0-9A-F]{8})\([^;{}]*\) \{\n.*?^\}',s)]
    else: bl=[(b.start()+m.start(),m[0],m[1]) for b in re.finditer(r'(?ms)^#else       /\* \(File 2: a first draft.*?^#endif',s) for m in re.finditer(r'(?ms)^(?!extern)[A-Za-z][^;=\n]*?\b((?:F2_)?func_[0-9A-F]{8})\([^;{}]*\) \{\n.*?^\}',b[0])]
    for p,b,fn in bl:
        g=fn[3:] if fn.startswith('F2_') else mp.get((t,fn)); k=asm.get((t,g))
        if not k: continue
        k=kinds(k)
        for m in re.finditer(r'(?<![\w&*])(?<!FIELD\()((?:F2_)?D_[0-9A-F]{8})\b(?!\[|;|\.|->| [+-] )',b):
            n=m[1]; a=int(n[5:],16) if n.startswith('F2_') else rev.get((t,n)) or rev.get(('main',n)) or rev.get(('submain',n))
            if a is None or a not in k: continue
            if k[a]<={'lw','sw','lh','lhu','lb','lbu','sh','sb','lwc1','swc1','ld','sd'}: marks.append((p+m.start(),n,fn,sorted(k[a])))
    if marks:
        out=[];at=0
        for i,(p,n,_,_) in enumerate(marks): out+=[s[at:p],f'BYTES_({n}, {i})']; at=p+len(n)
        (T/'dec/src/SLPM_654.28'/t/c.name).write_text(''.join(out)+s[at:]); todo.append((c,s,marks))
subprocess.run([sys.executable,'-I',str(D.parent/'outbreak-pc/tools/gen_f2src.py'),'--decomp',str(T/'dec'),'--out',str(T/'gen')],check=True,stdout=subprocess.DEVNULL)
(T/'m.h').write_text('#define BYTES_(x, k) (*(__extension__ ({ _Static_assert(__builtin_types_compatible_p(__typeof__(x), __typeof__(({ (x); }))), "bytes" #k); &(x); })))\n')
def comp(r):
    c,s,marks=r; t=c.parent.name
    e=subprocess.run(['gcc',*F,'-include',str(T/'m.h'),f'-I{T}/gen/include/{t}',str(T/'gen/src'/t/c.name)],capture_output=True,text=True).stderr
    return r,{int(x) for x in re.findall(r'static assertion failed: "bytes(\d+)"',e)},[l for l in e.splitlines() if 'error' in l and 'bytes' not in l]
n=0; print(sum(len(x[2]) for x in todo),'uses looked at')
with ThreadPoolExecutor(4) as ex:
    for (c,s,marks),bad,o in ex.map(comp,todo):
        if o: print('ERR',c.name,o[0][-140:])
        for i in sorted(bad): n+=1; print(c.name,marks[i][2],marks[i][1],*marks[i][3],s[s.rfind('\n',0,marks[i][0])+1:s.find('\n',marks[i][0])].strip()[:110])
        if '-w' in sys.argv and bad:
            out=[];at=0
            for i,(p,nm,_,_) in enumerate(marks): out+=[s[at:p],nm+'[0]' if i in bad else nm]; at=p+len(nm)
            c.write_text(''.join(out)+s[at:])
print(n)
