# f2protos.py [-w]: `s32 F();` in the drafts (a float would go as a double, in the wrong place, on the PC) becomes the prototype of the function's definition
import re,sys,pathlib,json,collections
D=pathlib.Path('/home/claude/outbreak-decomp'); S=D/'src/SLPM_654.28'; w='-w' in sys.argv
over={k:v for k,v in json.load(open('/home/claude/outbreak-pc/config/f2.json'))['names'].items()}
mp={}
for t in('main','submain','demo','game','single','netaq'):
    m={}
    for l in [*(D/f'config/SLPM_656.92/{t}.map.txt').read_text().splitlines(),*((D/f'config/SLPM_656.92/{t}.shared.txt').read_text().splitlines())]:
        q=l.split()
        if len(q)>1 and q[0].startswith('func_') and q[1].startswith('func_'): m[q[0]]=int(q[1][5:],16)
        elif len(q)==3 and q[1]=='=' and '_' in q[0]: m['func_'+q[0].split('_')[1]]=int(q[2],16)
    mp[t]=m
def addr(t,n):
    if n.startswith('F2_'): return int(n[8:],16)
    if n in over: return int(over[n],16)
    k='func_'+n[5:].rjust(8,'0')
    for x in (t,'main','submain','demo','game','single','demo'):
        if k in mp[x]: return mp[x][k]
    return None
def ex(s): return re.sub(r' ?F2_ARG\(([^()]*)\)',r', \1',re.sub(r'GAME_T\(([^,()]*), ([^,()]*)\)',r'\2',s))
DEF=re.compile(r'(?m)^(?!extern|typedef|#)((?:[A-Za-z_][\w \*]*?|GAME_T\([^()]*\)) ?\*?)\b((?:F2_)?func_[0-9A-F]{6,8})\(((?:[^;{}()]|\([^()]*\))*)\)\s*\{')
defs={}
def add(t,txt,own,name):
    for m in DEF.finditer(txt):
        a=addr(t,m[2])
        if a is None: continue
        ps=ex(m[3]); r=ex(m[1]).replace('static ','').replace('inline ','').strip()
        old=defs.get((t,a))
        if old is None or own: defs[(t,a)]=(r,ps,name)
for c in sorted(S.glob('*/*.c')):
    t=c.parent.name; s=c.read_text()
    if c.name.startswith('f2'): add(t,s,True,c.name); continue
    dr=''.join(re.findall(r'(?ms)^#else       /\* \(File 2: a first draft.*?^#endif\n',s)); add(t,re.sub(r'(?ms)^#ifndef VERSION_F2\n((?:(?!^#ifndef|^#endif).)*?)^#else       /\*[^\n]*\n.*?^#endif\n','',s),False,c.name); add(t,dr,True,c.name)
BASE={'u8','s8','u16','s16','s32','u32','f32','char','void','u64','s64','int'}
def ptype(p):
    p=p.strip()
    if p in('','void'): return 'void'
    if '(' in p: return 'void *'
    ptr='*' in p or '[' in p; ty=re.sub(r'\bconst\b','',p.split('*')[0].split('[')[0]).strip().split()
    if ptr: return 'void *'
    return ty[0] if ty[0] in BASE|{'ret_s8'} else p
n=0; miss=collections.Counter()
for c in sorted(S.glob('*/*.c')):
    t=c.parent.name; s=c.read_text(); own=c.name.startswith('f2')
    def fix(b):
        def one(m):
            global n
            a=addr(t,m[2]); d=None
            for x in ((t,) if t in('main','submain') else (t,'main','submain'))+(('game',) if t in('single','netaq') else ('single',)): d=d or defs.get((x,a))
            if d is None: miss[m[2]]+=1; return m[0]
            r,ps,fn=d; n+=1
            if fn==c.name: return f'{r} {m[2]}({ps});'.replace('* ','*',1) if 0 else f'{r} {m[2]}({ps});'
            a=[ptype(x) for x in re.split(r',(?![^()]*\))',ps)]
            rr=r if r.replace('*','').strip() in BASE else ('void *' if '*' in r else r)
            return f"{rr} {m[2]}({', '.join(a)});"
        return re.sub(r'(?m)^(?:extern )?(\w[\w \*]*?)\b((?:F2_)?func_[0-9A-F]{8})\(\);',one,b)
    s2=fix(s) if own else re.sub(r'(?ms)^#else       /\* \(File 2: a first draft.*?^#endif\n',lambda m:fix(m[0]),s)
    if s2!=s and w: c.write_text(s2)
print(n,'made; without a definition:',dict(miss.most_common(30)))
