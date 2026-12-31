# f2bytes.py [-w]: in the drafts, `D_X + bytes` where the file declares D_X as something bigger than a byte (the draft was tested with a declaration of its own): -w puts the (u8 *) in
import re,subprocess,sys,pathlib
from concurrent.futures import ThreadPoolExecutor
D=pathlib.Path('/home/claude/outbreak-decomp'); G=pathlib.Path('/home/claude/outbreak-pc/build/f2/gen')
F='-m32 -fsyntax-only -msse2 -fno-builtin -w -DPLATFORM_PC -DNON_MATCHING -DVERSION_F2 -std=gnu11'.split()
W=re.compile(r'(?<![\w&.*)])(?<!\* )((?:F2_)?D_[0-9A-F]{8}) (?=[+-] )')
def blocks(s,own):
    return [(0,len(s))] if own else [m.span() for m in re.finditer(r'(?ms)^#else       /\* \(File 2: a first draft.*?^#endif',s)]
def one(c):
    t=c.parent.name; s=c.read_text(); own=c.name.startswith('f2')
    marks=[]
    for a,b in blocks(s,own): marks+=[(a+m.start(),m) for m in W.finditer(s[a:b])]
    if not marks: return []
    # the same text with a mark at each place, through the generator's names
    out=[];at=0
    for k,(p,m) in enumerate(marks): out+=[s[at:p],f'BYTES_({m[1]}, {k}) ']; at=p+len(m[0])
    s2=''.join(out)+s[at:]
    tmp=c.with_name('_'+c.name); return (c,s,marks,s2)
import tempfile,shutil
sys.path.insert(0,str(D.parent/'outbreak-pc/tools'))
todo=[r for c in sorted((D/'src/SLPM_654.28').glob('*/*.c')) for r in [one(c)] if r]
T=pathlib.Path('/tmp/w/f2bytes'); shutil.rmtree(T,ignore_errors=True); (T/'src').mkdir(parents=True)
shutil.copytree(D/'src/SLPM_654.28',T/'dec/src/SLPM_654.28'); [ (T/'dec'/x).symlink_to(D/x) for x in ('include','config','tools','asm','orig') ]
for c,s,marks,s2 in todo: (T/'dec/src/SLPM_654.28'/c.parent.name/c.name).write_text(s2)
subprocess.run([sys.executable,'-I',str(D.parent/'outbreak-pc/tools/gen_f2src.py'),'--decomp',str(T/'dec'),'--out',str(T/'gen')],check=True,stdout=subprocess.DEVNULL)
(T/'m.h').write_text('#define BYTES_(x, k) (__extension__ ({ _Static_assert(sizeof(*(x)) == 1, "bytes" #k); (x); }))\n')
def comp(r):
    c,s,marks,s2=r; t=c.parent.name
    e=subprocess.run(['gcc',*F,'-include',str(T/'m.h'),f'-I{T}/gen/include/{t}',str(T/'gen/src'/t/c.name)],capture_output=True,text=True).stderr
    other=[l for l in e.splitlines() if 'error' in l and 'bytes' not in l]
    return r,{int(x) for x in re.findall(r'static assertion failed: "bytes(\d+)"',e)},other
n=0
with ThreadPoolExecutor(4) as ex:
    for (c,s,marks,s2),bad,other in ex.map(comp,todo):
        if other: print('ERR',c.name,other[0][-150:])
        if not bad: continue
        n+=len(bad); print(c.parent.name,c.name,len(bad),' '.join(sorted({marks[k][1][1] for k in bad})))
        if '-w' in sys.argv:
            out=[];at=0
            for k,(p,m) in enumerate(marks): out+=[s[at:p],f'(u8 *){m[1]} ' if k in bad else m[0]]; at=p+len(m[0])
            c.write_text(''.join(out)+s[at:])
print(n,'places')
