"""f2calls.py [build dir]: the functions that each function of File 2's built program calls, beside those its original calls. Prints
the ones the C doesn't call at all (a part that was missed) and the ones only it calls (File 1's left in). The build must be one
without inlining (-O0; STATUS.md); what the original inlined is allowed for."""
import re,sys,glob,subprocess,collections
D='/home/claude/outbreak-decomp/'; B=sys.argv[1] if len(sys.argv)>1 else '/tmp/w/win/bc'
nm=lambda s:re.sub(r'^.*func_0*','',s)
PARTS=('main','submain','demo','game','single')
asm={}
for p in PARTS:
    for f in glob.glob(D+'asm/SLPM_656.92/%s/**/*.s'%p,recursive=True):
        if '/en/' in f or '/data/' in f: continue
        cur=None
        for l in open(f,errors='replace'):
            m=re.match(r'\s*glabel (func_\w+)',l)
            if m: cur=collections.Counter(); asm[p,nm(m[1])]=cur; continue
            if l.startswith('endlabel'): cur=None
            elif cur is not None:
                m=re.search(r'\*/ +(jal|j) +(func_\w+)',l)
                if m: cur[nm(m[2])]+=1
C={}; where={}
for p in PARTS:
    for o in glob.glob(B+'/CMakeFiles/game.dir/**/gen/src/%s/*.o'%p,recursive=True):
        t=subprocess.run(['objdump','-dr','--no-show-raw-insn',o],capture_output=True,text=True).stdout
        cur=None
        for l in t.split('\n'):
            m=re.match(r'^[0-9a-f]+ <([^>]+)>:',l)
            if m:
                n=re.sub(r'\.(part|constprop|isra|cold)\.?\d*','',m[1])
                n=re.sub(r'\.(part|constprop|isra|cold)\.?\d*','',n)
                n=nm(n) if 'func_' in n else o.split('/')[-1][:-4]+':'+n; cur=C.setdefault((p,n),collections.Counter()); where[(p,n)]=o.split('/')[-1][:-4]; continue
            if cur is None: continue
            m=re.search(r'R_386_(?:PC32|PLT32)\s+(\S+)',l)
            if m:
                s=re.sub(r'^\.text\.','',m[1]); cur[nm(s) if 'func_' in s else o.split('/')[-1][:-4]+':'+s]+=1
            m=re.search(r'(call|jmp)\s+\w+ <([^>+]+)>',l)
            if m: s=re.sub(r'\.(part|constprop|isra|cold)\.?\d*','',m[2]); cur[nm(s) if 'func_' in s else o.split('/')[-1][:-4]+':'+s]+=1
LIBC={'107C70','107AB8','10A4D8','10AE00','10AC68','111560','111A58','1119F0','112118','10A5A0'}
def look(p,a): return next(((q,a) for q in (p,)+PARTS if (q,a) in asm),None)
def under(k,src,depth,seen):
    """what k calls, and what those call, so many levels down"""
    r=collections.Counter()
    for a in src.get(k,()):
        r[a]+=1
        q=look(k[0],a)
        if q and depth and q not in seen: r.update(under(q,src,depth-1,seen|{q}))
    return r
def same_file(k,q): return where.get(k)==where.get(q)
bad=[]
for k,c in asm.items():
    if k not in C: continue
    A,X=set(c)-LIBC,set(C[k])
    deepX=set(under(k,C,3,{k})); deepA=set(under(k,asm,2,{k}))
    # static helpers of ours that aren't functions of the original
    st=[x for x in X if not re.match(r'^[0-9A-F]{5,8}$',x) and (k[0],x) in C and same_file(k,(k[0],x))]
    while st:
        x=st.pop()
        for y in C[(k[0],x)]:
            if y not in X:
                X.add(y)
                if not re.match(r'^[0-9A-F]{5,8}$',y) and (k[0],y) in C: st.append(y)
    lost={a for a in A-X if look(k[0],a) and a not in deepX}
    extra={a for a in X-A if re.match(r'^[0-9A-F]{5,8}$',a) and look(k[0],a) and a not in deepA}
    # theirs inlined it: everything it calls is called there
    extra={a for a in extra if not set(asm[look(k[0],a)])-LIBC<=A|{a} or not asm[look(k[0],a)]}
    leaf={a for a in extra if not set(asm[look(k[0],a)])-LIBC}
    if lost or extra-leaf: bad.append((k,lost,extra-leaf))
for k,l,e in sorted(bad): print(k[0],k[1],where[k],'| not called:',*sorted(l),'| only ours:' if e else '',*sorted(e))
print(len(bad),'of',len([k for k in asm if k in C]))
