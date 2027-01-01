"""f2offs.py [build dir]: the places in records that File 2's originals read or write through a pointer they were given or loaded
(lw v1,0xC00(s0); not through an address of their own data) and that the C built for File 2 (-O0, see f2nums.py) never names in that
function or in its static helpers: a field that lies elsewhere in File 2, an offset written by hand, a missing piece."""
import re,sys,glob,subprocess
D='/home/claude/outbreak-decomp/'; B=sys.argv[1] if len(sys.argv)>1 else '/tmp/w/win/bc'
PARTS=('main','submain','demo','game','single'); nm=lambda s:re.sub(r'^.*func_0*','',s); asm={}
ACC=set('lb lbu lh lhu lw lwu ld lq sb sh sw sd sq lwc1 swc1 lqc2 sqc2'.split())
def scan(L):
    out=[]; glob_={}; off={}                      # registers: from the program's own data; pointer + number
    for a,op,x in L:
        if op in ACC:
            m=re.match(r'(-?0x[0-9A-Fa-f]+|-?\d+)\((\$\w+)\)',x[-1])
            if m and m[2] not in('$sp','$gp','$at','$zero') and not glob_.get(m[2]):
                v=int(m[1],0)+off.get(m[2],0)
                if 0x20<=v<0x4000: out.append((op,v,a,int(m[1],0)))
            if op[0]=='l' and op not in('lwc1','lqc2'): glob_[x[0]]=False; off.pop(x[0],None)
            continue
        if op=='lui': glob_[x[0]]=True; continue
        if op in('jal','jalr'): 
            for r in('$v0','$v1','$a0','$a1','$a2','$a3','$t0','$t1','$t2','$t3','$t4','$t5','$t6','$t7','$t8','$t9'): glob_.pop(r,None); off.pop(r,None)
            continue
        if op in('addiu','daddiu') and len(x)==3:
            g=glob_.get(x[1],False); 
            try: v=int(x[2],0)
            except ValueError: v=None
            glob_[x[0]]=g or v is None or x[1]=='$sp'
            if x[1]=='$zero' or v is None: off.pop(x[0],None)
            else: off[x[0]]=off.get(x[1],0)+v
        elif op in('addu','daddu','subu') and len(x)==3:
            glob_[x[0]]=bool(glob_.get(x[1]) or glob_.get(x[2])); o=off.get(x[1],0)+off.get(x[2],0)
            if o: off[x[0]]=o
            else: off.pop(x[0],None)
        elif x and x[0][:1]=='$' and op[0] not in 'b' and not op.startswith(('c.','mt','j')): glob_[x[0]]=False; off.pop(x[0],None)
    return out
for p in PARTS:
    for f in glob.glob(D+'asm/SLPM_656.92/%s/**/*.s'%p,recursive=True):
        if '/en/' in f or '/data/' in f: continue
        cur=None
        for l in open(f,errors='replace'):
            m=re.match(r'\s*glabel (func_\w+)',l)
            if m: cur=[]; asm[p,nm(m[1])]=cur; continue
            if l.startswith('endlabel'): cur=None
            elif cur is not None:
                m=re.match(r'\s*/\* *\w+ (\w+) \w+ \*/ +(\S+) *([^/#\n]*)',l)
                if m: cur.append((m[1],m[2],[y.strip() for y in m[3].split(',')]))
C={}; where={}
for p in PARTS:
    for o in glob.glob(B+'/CMakeFiles/game.dir/**/gen/src/%s/*.o'%p,recursive=True):
        t=subprocess.run(['objdump','-dr','--no-show-raw-insn',o],capture_output=True,text=True).stdout; f=o.split('/')[-1][:-4]; cur=None
        for l in t.split('\n'):
            m=re.match(r'^[0-9a-f]+ <([^>]+)>:',l)
            if m: n=nm(m[1]) if 'func_' in m[1] else f+':'+m[1]; cur=C.setdefault((p,n),(set(),set())); where[p,n]=f; continue
            if cur is None: continue
            l2=l.split('<')[0]
            for z in re.findall(r'(-?0x[0-9a-f]+)',l2.split('\t',1)[-1]): cur[0].add(int(z,16)&0xFFFFFFFF)
            m=re.search(r'R_386_(?:PC32|PLT32)\s+(\S+)',l)
            if m: s=re.sub(r'^\.text\.','',m[1]); cur[1].add(nm(s) if 'func_' in s else f+':'+s)
            m=re.search(r'call\s+\w+ <([^>+]+)>',l)
            if m: cur[1].add(nm(m[1]) if 'func_' in m[1] else f+':'+m[1])
out=[]
for k,L in asm.items():
    if k not in C: continue
    have=set(C[k][0]); st=list(C[k][1]); seen=set()
    while st:
        x=st.pop()
        if x in seen: continue
        seen.add(x); q=(k[0],x)
        if q in C and where[q]==where[k] and not re.match(r'^[0-9A-F]{5,8}$',x): have|=C[q][0]; st+=[y for y in C[q][1] if y not in seen]
    ok=lambda v: v in have or any(v-d in have for d in(1,2,3,4,8,12)) and v<0x100
    no=[]
    for op,v,a,raw in scan(L):
        if v in have or raw in have: continue
        if op in('lw','sw','lwc1','swc1','lqc2','sqc2','ld','sd') and any((v-h) in(4,8,12,-4) for h in have if h>=0x20): continue        # (the rest of a vector)
        if any(h>=(0x20 if v<0x200 else 0x100) and (v-h) in have for h in have if 0<v-h<0x200) or v%4==0 and v//4 in have or v%2==0 and v//2 in have: continue      # (a record inside the record, an array)
        no.append('%s %#x@%s'%(op,v,a[-6:]))
    if no: out.append((k,no))
for k,no in sorted(out): print(k[0],k[1],where[k],*sorted(set(no),key=lambda z:z.split('@')[1])[:8],'...%d'%len(no) if len(no)>8 else '')
print(len(out))
