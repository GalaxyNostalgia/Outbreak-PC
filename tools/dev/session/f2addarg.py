# addarg.py func(File 1's name) param default : a parameter File 2's version of func has more
import re,sys,pathlib
fn,par,dflt=sys.argv[1:4]; D=pathlib.Path('/home/claude/outbreak-decomp')
own=set(re.findall(r'(?m)^(?!extern)[A-Za-z][^;=\n]*?\b(func_[0-9A-F]{8})\([^;{}]*\) \{',''.join(c.read_text() for c in (D/'src/SLPM_654.28').glob('*/f2*.c'))))
fs=[*(D/'src/SLPM_654.28').glob('*/*.c'),*(D/'include').glob('*.h')]
for f in fs:
    s=f.read_text()
    if fn not in s or f.name.startswith('f2'): continue
    parts=re.split(r'(?ms)(^#else       /\* \(File 2: a first draft.*?^#endif\n)',s); n=0
    for k in range(0,len(parts),2):
        t=parts[k]; out=[]; at=0
        for m in re.finditer(rf'\b{fn}\(',t):
            d=1;i=m.end()
            while d: d+={'(':1,')':-1}.get(t[i],0); i+=1
            args=t[m.end():i-1]
            if 'F2_ARG' in args: continue
            h=[x for x in re.finditer(r'(?m)^(?!extern|static inline|typedef|#)[A-Za-z][^;=\n]*?\b(func_[0-9A-F]{8})\([^;{}]*\)\s*\{',t[:m.start()+200]) if x.start()<=m.start()]
            e=t.find('\n}',h[-1].start()) if h else -1
            line=t[t.rfind('\n',0,m.start())+1:m.start()]
            decl=bool(re.match(r'^(extern |static )?[A-Za-z_][\w \*,()]*[ \*]$',line)) and not line.startswith((' ','\t'))
            if decl and args.strip() in ('','void'): print('unprototyped',f.name); continue
            out+=[t[at:i-1],' F2_ARG('+(par if decl else dflt)+')']; at=i-1; n+=1
        parts[k]=''.join(out)+t[at:]
    if n: f.write_text(''.join(parts)); print(fn,f.name,n)
