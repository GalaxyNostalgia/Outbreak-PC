# f2fieldptr.py [-w]: drafts with FIELD((p + bytes), T, off) or (T *)(p + bytes) where p points at something bigger than a byte: -w puts the (u8 *) in
import re,subprocess,sys,pathlib,shutil
from concurrent.futures import ThreadPoolExecutor
D=pathlib.Path('/home/claude/outbreak-decomp'); T=pathlib.Path('/tmp/w/f2bytes')
F='-m32 -fsyntax-only -msse2 -fno-builtin -w -DPLATFORM_PC -DNON_MATCHING -DVERSION_F2 -std=gnu11'.split()
def close(s,i):
    d=0
    for k in range(i,len(s)):
        if s[k]=='(' or s[k]=='[': d+=1
        elif s[k] in ')]':
            d-=1
            if d==0: return k
def plus(s,a,b):        # the first + or - at the top of (a..b)
    d=0
    for k in range(a+1,b):
        if s[k] in '([': d+=1
        elif s[k] in ')]': d-=1
        elif d==0 and s[k] in '+-' and s[k-1]==' ' and s[k+1]==' ': return k
shutil.rmtree(T,ignore_errors=True); T.mkdir(); shutil.copytree(D/'src/SLPM_654.28',T/'dec/src/SLPM_654.28'); [ (T/'dec'/x).symlink_to(D/x) for x in ('include','config','tools','asm','orig') ]
todo=[]
for c in sorted((D/'src/SLPM_654.28').glob('*/*.c')):
    s=c.read_text(); bl=[(0,len(s))] if c.name.startswith('f2') else [m.span() for m in re.finditer(r'(?ms)^#else       /\* \(File 2: a first draft.*?^#endif',s)]
    marks=[]
    for a,b in bl:
        for m in re.finditer(r'FIELD\(\(|\((?:const )?(?:u8|s8|u16|s16|s32|u32|f32|void|u64|s64|Mat44|MotRef|char) \*+\)\(',s[a:b]):
            o=a+m.end()-1; e=close(s,o)
            if e is None or e>b: continue
            k=plus(s,o,e)
            if k is None: continue
            lhs=s[o+1:k].rstrip()
            if re.match(r'\((?:u8|s8|s32|u32|char) ?\*?\)',lhs) and plus('('+lhs+')',0,len(lhs)+1) is None or re.fullmatch(r'-?(0x)?[0-9A-Fa-f]+',lhs) or lhs in('frame',): continue
            marks.append((o+1,k,lhs))
    if marks:
        ins={}
        for i,(p,k,l) in enumerate(marks): ins.setdefault(p,[]).append(f'BYTES_({i}, '); ins.setdefault(p+len(l),[]).insert(0,')')
        out=[];at=0
        for p in sorted(ins): out+=[s[at:p],''.join(ins[p])]; at=p
        (T/'dec/src/SLPM_654.28'/c.parent.name/c.name).write_text(''.join(out)+s[at:]); todo.append((c,s,marks))
subprocess.run([sys.executable,'-I',str(D.parent/'outbreak-pc/tools/gen_f2src.py'),'--decomp',str(T/'dec'),'--out',str(T/'gen')],check=True,stdout=subprocess.DEVNULL)
(T/'m.h').write_text('#define BYTES_(k, x) (__extension__ ({ _Static_assert(__builtin_classify_type(x) != 5 || sizeof(*__builtin_choose_expr(__builtin_classify_type(x) == 5, (x), (char *)0)) == 1, "bytes" #k); (x); }))\n')
def comp(r):
    c,s,marks=r; t=c.parent.name
    e=subprocess.run(['gcc',*F,'-include',str(T/'m.h'),f'-I{T}/gen/include/{t}',str(T/'gen/src'/t/c.name)],capture_output=True,text=True).stderr
    return r,{int(x) for x in re.findall(r'static assertion failed: "bytes(\d+)"',e)},[l for l in e.splitlines() if 'error' in l and 'bytes' not in l]
n=0; print(sum(len(x[2]) for x in todo),'places looked at')
with ThreadPoolExecutor(4) as ex:
    for (c,s,marks),bad,o in ex.map(comp,todo):
        if o: print('ERR',c.name,len(o),o[0][-150:])
        for i in sorted(bad): n+=1; p=marks[i][0]; print(c.name,s.count('\n',0,p)+1,marks[i][2],'|',s[s.rfind('\n',0,p)+1:s.find('\n',p)].strip()[:120])
        if '-w' in sys.argv and bad:
            out=[];at=0
            for i,(p,k,l) in enumerate(marks):
                if i in bad: out+=[s[at:p],'(u8 *)'+(l if not ' ' in re.sub(r'\([^()]*\)','',l) else '('+l+')')]; at=p+len(l)
            c.write_text(''.join(out)+s[at:])
print(n)
