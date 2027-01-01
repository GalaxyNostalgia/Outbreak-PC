"""f2reach.py: calls in File 2's C that pass a local smaller than what the original callee touches through that
pointer (a struct on the stack that the draft split into two locals: `Vec3 v` and `frame + 0xAC`).
The reach of each parameter comes from the callee's asm (straight-line; what it passes on counts too)."""
import re,glob,collections,sys
D='/home/claude/outbreak-decomp/asm/SLPM_656.92/'; G='/home/claude/outbreak-pc/build/f2/gen/src/'
PARTS=('main','submain','demo','game','single'); SZ=dict(lb=1,lbu=1,sb=1,lh=2,lhu=2,sh=2,lw=4,lwu=4,sw=4,lwc1=4,swc1=4,ld=8,sd=8,lq=16,sq=16,lqc2=12,sqc2=12)
nm=lambda s:re.sub(r'^.*func_0*','',s); ARG=['$a0','$a1','$a2','$a3','$t0','$t1','$t2','$t3']
reach=collections.defaultdict(int); edge=collections.defaultdict(set); where={}
for p in PARTS:
    cur=None
    for f in glob.glob(D+p+'/**/*.s',recursive=True):
        L=[]
        def do(name,L):
            k=(p,nm(name)); where.setdefault(k[1],[]).append(p); r={a:(i,0) for i,a in enumerate(ARG)}
            i=0
            def step(x):
                op,_,a=x.partition(' '); a=[z.strip() for z in a.split(',')]
                m=re.match(r'(-?0x[0-9A-Fa-f]+|-?\d+)\((\$\w+)\)',a[-1]) if op in SZ else None
                if m:
                    if m[2] in r:
                        n,o=r[m[2]]; e=o+int(m[1],16)+SZ[op]
                        if 0<e<0x400: reach[k+(n,)]=max(reach[k+(n,)],e)
                    if op[0]=='l': r.pop(a[0],None)
                    return
                if op in('daddu','addu') and len(a)==3 and a[2]=='$zero': 
                    if a[1] in r: r[a[0]]=r[a[1]]
                    else: r.pop(a[0],None)
                    return
                if op=='addiu' and a[1] in r and re.fullmatch(r'-?0x[0-9A-Fa-f]+',a[2]):
                    n,o=r[a[1]]; r[a[0]]=(n,o+int(a[2],16)); return
                if op[0] in 'sb' and op not in('sll','sra','srl','subu','slt','sltu','slti','sltiu','sub.s') or op in('jr','j','nop','mult','div'): return
                r.pop(a[0],None)
            while i<len(L):
                x=L[i]; m=re.match(r'jal +func_(\w+)',x)
                if m and i+1<len(L):
                    step(L[i+1]); i+=2
                    for j,a in enumerate(ARG):
                        if a in r: edge[k+(r[a][0],)].add((nm('func_'+m[1]),j,r[a][1]))
                    for a in [q for q in r if q[1] in 'atv']: r.pop(a)
                    continue
                step(x); i+=1
        for l in open(f):
            m=re.match(r'glabel (func_\w+)',l)
            if m: cur=m[1]; L=[]; continue
            if l.startswith('endlabel') and cur: do(cur,L); cur=None; continue
            m=re.match(r'\s*/\* \w+ \w+ \w+ \*/ +(.*)',l)
            if m and cur: L.append(re.sub(r'/\*.*|#.*','',m[1]).strip())
def res(c,p):
    w=where.get(c,[]); return p if p in w else (w[0] if w else None)
ch=True
while ch:
    ch=False
    for k,es in edge.items():
        for c,j,o in es:
            q=res(c,k[0])
            if q and reach.get((q,c,j)):
                e=reach[q,c,j]+o
                if e<0x400 and e>reach[k]: reach[k]=e; ch=True
def active(t):
    out=[]; st=[]
    for l in t.split('\n'):
        m=re.match(r'\s*#\s*(ifdef|ifndef|if|else|endif|elif)\s*(\w*)',l); ON=('VERSION_F2','NON_MATCHING','PLATFORM_PC')
        if m:
            k=m[1]
            if k=='ifdef': st.append(m[2] in ON)
            elif k=='ifndef': st.append(m[2] not in ON)
            elif k=='if': st.append(True)
            elif k=='else' and st: st[-1]=not st[-1]
            elif k=='endif' and st: st.pop()
            out.append(''); continue
        out.append(l if all(st) else '')
    return '\n'.join(out)
TY=dict(Vec3=12,f32=4,s32=4,u32=4,s16=2,u16=2,s8=1,u8=1,u128=16,s64=8,u64=8,Vec4=16)
def num(s):
    try: return eval(s,{})
    except Exception: return None
n=0
for p in PARTS:
    for f in sorted(glob.glob(G+p+'/*.c')):
        t=active(open(f).read())
        for m in re.finditer(r'(?m)^[A-Za-z_][\w \*]*?\b(\w*func_[0-9A-F]{8}|\w+)\([^;{}]*\)\s*\{\n(.*?)^\}',t,re.S):
            fn,b=m[1],m[2]; loc={}
            for d in re.finditer(r'(?m)^\s+(\w+) ([^;=()]+);',b):
                if d[1] not in TY: continue
                for v in d[2].split(','):
                    q=re.fullmatch(r'\s*(\w+)((?:\[[^\]]+\])*)\s*',v)
                    if q:
                        z=TY[d[1]]
                        for x in re.findall(r'\[([^\]]+)\]',q[2]): z=z*num(x) if num(x) and z else 0
                        if z: loc[q[1]]=(z,TY[d[1]])
            if not loc: continue
            for c in re.finditer(r'\b(?:\w+__)?((?:F2_)?func_(?:00)?([0-9A-F]{6}))\(',b):
                i=c.end(); d=1; a=['']
                while d and i<len(b):
                    x=b[i]; i+=1
                    if x in '([{': d+=1
                    if x in ')]}': d-=1
                    if not d: break
                    if x==',' and d==1: a.append(''); continue
                    a[-1]+=x
                pr=re.search(r'\b'+c[1]+r'\(([^;{}]*)\)\s*[;{]',t); pt=[z.strip() for z in pr[1].split(',')] if pr else []
                j=0
                for z,x in enumerate(a):
                    ty=pt[z] if z<len(pt) else ''
                    if re.match(r'(const )?f32( \w+)?$',ty): continue
                    x=re.sub(r'^\((?:const )?\w+ ?\*+\) ?','',x.strip()); x=re.sub(r'^\((.*)\)$',r'\1',x); r=None
                    q=re.fullmatch(r'&?(\w+)(?:\.x|\.pos|\.f)?(?:\[([^\]]+)\])?(?: \+ (0x\w+|\d+))?',x)
                    if q and q[1] in loc and (x[0]=='&' or loc[q[1]][0]>8 or loc[q[1]][0]!=loc[q[1]][1]):
                        r=loc[q[1]][0]
                        if q[2]: r-=(num(q[2]) or 0)*loc[q[1]][1]
                        if q[3]: r-=num(q[3])*loc[q[1]][1]
                    pl=res(nm(c[1]),p); e=reach.get((pl,nm(c[1]),j),0)
                    s0=re.search(r'\bsp([0-9A-F]+)\b',x)
                    if s0 and e and c[1] not in('func_00107AB8',):
                        o=int(s0[1],16); w=[h for h in set(re.findall(r'\bsp([0-9A-F]+)\b',b)) if o<int(h,16)<o+e and not (r and int(h,16)<o+0)]
                        if w: print('%s/%s %s: %s argument %d (%s) also reaches sp%s'%(p,f.split('/')[-1],fn,c[1],z,x,' sp'.join(w))); n+=1
                    if r is not None and e>r: print('%s/%s %s: %s argument %d (%s) has %#x, needs %#x'%(p,f.split('/')[-1],fn,c[1],z,x,r,e)); n+=1
                    j+=1
print(n)
