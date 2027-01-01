"""f2voids.py: functions that File 2's C defines without a result (void) though callers in the original read one (v0 or f0 right after
the call): the draft lost it. Also f32 ones whose callers read v0 and the other way round. (From build/f2/gen and the asm.)"""
import re,glob,collections
D='/home/claude/outbreak-decomp/asm/SLPM_656.92/'; G='/home/claude/outbreak-pc/build/f2/gen/src/'
PARTS=('main','submain','demo','game','single'); nm=lambda s:re.sub(r'^.*func_0*','',s)
kind={}
for p in PARTS:
    for f in glob.glob(G+p+'/*.c'):
        t=open(f).read()
        # what the preprocessor leaves (VERSION_F2, NON_MATCHING): crude, but the definitions stand at the start of a line
        out=[]; st=[]
        for l in t.split('\n'):
            s=l.strip()
            m=re.match(r'#\s*(ifdef|ifndef|if|else|endif|elif)\s*(\w*)',s)
            if m:
                k=m[1]
                if k=='ifdef': st.append(m[2] in('VERSION_F2','NON_MATCHING','PLATFORM_PC'))
                elif k=='ifndef': st.append(m[2] not in('VERSION_F2','NON_MATCHING','PLATFORM_PC'))
                elif k=='if': st.append(True)
                elif k=='else': st[-1]=not st[-1]
                elif k=='endif': st.pop()
                continue
            if all(st): out.append(l)
        for m in re.finditer(r'(?m)^([A-Za-z_][\w \*]*?)\s*\b(func_[0-9A-F]{8})\([^;{}]*\)\s*\{',"\n".join(out)): kind[p,nm(m[2])]=(m[1].replace('static ','').strip(),f.split('/')[-1])
use=collections.defaultdict(lambda:[0,0,0,[]])
for p in PARTS+('netaq',):
    for f in glob.glob(D+p+'/*.s'):
        L=[(m[1],m[2]) for l in open(f) for m in [re.match(r'\s*/\* \w+ (\w+) \w+ \*/ +(.*)',l)] if m]
        for i,(a,x) in enumerate(L):
            m=re.match(r'jal +func_(\w+)',x)
            if not m: continue
            c=nm('func_'+m[1]); u=use[p,c]; u[0]+=1
            v=f0=True
            for b,y in L[i+2:i+14]:
                y=re.sub(r'/\*.*','',y); op,_,r=y.partition(' '); r=[z.strip() for z in r.split(',')]
                if op in('jal','jalr','j','jr','b'): break
                st=op.startswith(('s','b')) and op in('sb','sh','sw','sd','sq','swc1','beq','bne','beqz','bnez','blez','bgtz','bltz','bgez') or op.startswith('c.') or op=='mtc1' or op in('mult','div','div.s') and False
                src=r if st else r[1:]; dst=None if st else r[0]
                if op=='mtc1': src,dst=r[:1],r[1]
                if v and any(re.search(r'\$v0\b',z) for z in src): u[1]+=1; u[3].append(b); break
                if f0 and any(re.search(r'\$f0\b',z) for z in src): u[2]+=1; u[3].append(b); break
                if dst=='$v0': v=False
                if dst=='$f0': f0=False
                if not v and not f0: break
n=0
for (p,c),u in sorted(use.items()):
    k=next(((q,c) for q in (p,)+PARTS if (q,c) in kind),None)
    if not k: continue
    t,f=kind[k]
    bad=t=='void' and (u[1] or u[2]) or t=='f32' and u[1] or t not in('void','f32') and u[2] and not u[1]
    if bad: print(t,k[0],c,f,'calls %d, v0 read %d, f0 read %d'%tuple(u[:3]),*u[3][:3]); n+=1
print(n)
