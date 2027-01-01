# drafts beside a function of File 1's that is matching C and in the shared list (its bytes are File 2's): not needed, out again
import subprocess,re,pathlib,sys
D=pathlib.Path('/home/claude/outbreak-decomp'); w='-w' in sys.argv
sys.path.insert(0,str(D/'tools'))
for t in ('main','submain','demo','game','single'):
    sh=set(re.findall(r'(?m)^(func_[0-9A-F]{8}) func_',(D/f'config/SLPM_656.92/{t}.shared.txt').read_text()))
    mp={q[0]:l for l in (D/f'config/SLPM_656.92/{t}.map.txt').read_text().splitlines() for q in [l.split()] if len(q)>2 and q[0].startswith('func_')}
    for c in sorted((D/'src/SLPM_654.28'/t).glob('*.c')):
        if c.name.startswith('f2'): continue
        s=c.read_text(); n=0
        old=subprocess.run(['git','-C',str(D),'show',f'HEAD:src/SLPM_654.28/{t}/{c.name}'],capture_output=True,text=True).stdout
        had={x for b in re.findall(r'(?ms)^#else       /\* \(File 2: a first draft.*?^#endif',old) for x in re.findall(r'(?m)^[A-Za-z][^;=\n]*?\b(func_[0-9A-F]{8})\([^;{}]*\)\s*\{',b)}
        def f(m):
            global n
            names=set(re.findall(r'(?m)^[A-Za-z][^;=\n]*?\b(func_[0-9A-F]{8})\([^;{}]*\)\s*\{',m[1]))
            pre=s[max(0,m.start()-400):m.start()]
            nm=bool(re.search(r'#ifdef NON_MATCHING[^\n]*\n(?:(?!#endif)[^\n]*\n)*\Z',pre))
            if len(names)==1 and not nm:
                x=names.pop(); l=mp.get(x,'')
                if x in sh and x not in had:
                    print(t,c.name,l); return m[1]
            return m[0]
        s2=re.sub(r'(?ms)^#ifndef VERSION_F2\n((?:(?!^#ifndef VERSION_F2).)*?)^#else       /\* \(File 2: a first draft[^\n]*\n.*?^#endif\n',f,s)
        if w and s2!=s: c.write_text(s2)
