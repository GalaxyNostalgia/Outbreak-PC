"""f2hunks.py [-l least] [-a] [func_X ...]: what File 2 changed inside functions both games have. Lines up the two originals
(registers, addresses and struct offsets left out; calls by name, constants as they are) and prints only what differs.
Without names: a list of all 'changed' functions that File 2's build takes from File 1's C with nothing about File 2 in
it, the most changed first (-a: also those that have something; -s: short, without moves and sums)."""
import re,sys,glob,difflib,subprocess
D='/home/claude/outbreak-decomp/'
PARTS=('main','submain','demo','game','single')        # (the others lie at the same addresses)
def load(ver):
    R={}
    for f in glob.glob(D+'asm/'+ver+'/**/*.s',recursive=True):
        if '/en/' in f or '/data/' in f or not any('/%s/'%p in f for p in PARTS): continue
        cur=None
        for l in open(f,errors='replace'):
            m=re.match(r'\s*glabel (\w+)',l)
            if m: cur=[]; R[m[1]]=cur; continue
            if l.startswith('endlabel'): cur=None
            elif cur is not None:
                m=re.match(r'\s*/\* *\w+ (\w+) \w+ \*/ +(\S+) *([^/]*)',l)
                if m and m[2]!='nop': cur.append((m[1],m[2],m[3].strip()))
    return R
A,B=load('SLPM_654.28'),load('SLPM_656.92')
name={}; kind={}
for f in [D+'config/SLPM_656.92/%s.map.txt'%p for p in PARTS]:
    for l in open(f):
        x=l.split()
        if len(x)>2 and x[0][0]!='#' and x[0] not in name: name[x[0]]=x[1]; kind[x[0]]=x[2]
nm=lambda s:re.sub(r'^func_0*','',s)
back={nm(b):a for a,b in name.items()}
to={nm(a):nm(b) for a,b in name.items()}
def norm(op,a,f2):
    if op=='jal' or op=='j':
        return op+' '+(nm(a) if f2 else to.get(nm(a),nm(a)))
    x=[y.strip() for y in a.split(',')]
    if op in('addiu','ori','daddiu') and len(x)==3 and x[1]=='$zero': return 'li '+x[2]
    if op in('slti','sltiu','andi','ori','xori') and '%' not in a: return op+' '+x[-1]
    if op=='lui' and not '%' in a and '>>' not in a: return op+' '+x[-1]
    if op in('sll','sra','srl','dsll32','dsra32','dsrl32'): return op+' '+x[-1]
    if op=='daddu' and x[-1]=='$zero': return 'move'
    return op
QUIET=re.compile(r'(sll|addu|subu|move|lui|addiu|sq|sd|lq|ld|lw|b|daddu|sra|srl|dsll32|dsra32|addiu|lwc1|mtc1|mov\.s)( |$)')
def dull(X,Y):
    '''only index sums, saved registers and loads moved about?'''
    f=lambda Z:sorted(z for z in Z if not QUIET.match(z))
    return f(X)==f(Y)
def hunks(a,b):
    P=[norm(o,r,0) for _,o,r in A[a]]; Q=[norm(o,r,1) for _,o,r in B[b]]
    s=difflib.SequenceMatcher(None,P,Q,autojunk=False)
    H=[]
    for h in s.get_opcodes():
        if h[0]=='equal' and h[2]-h[1]>3: H.append(None)
        elif h[0]!='equal':
            if H and H[-1]: H[-1]=('x',H[-1][1],h[2],H[-1][3],h[4])        # (close together: one)
            else: H.append(h)
    return [h for h in H if h and not dull(P[h[1]:h[2]],Q[h[3]:h[4]])],len(P)
def weight(a,b):
    H,n=hunks(a,b); w=0
    for t,i,j,k,l in H:
        X=[norm(o,r,0) for _,o,r in A[a][i:j]]; Y=[norm(o,r,1) for _,o,r in B[b][k:l]]
        w+=sum(1 for z in set(X)^set(Y) if re.match(r'jal|li |slti|andi|b|c\.|s[bhw]|swc1',z))
    return w,n
args=sys.argv[1:]; short='-s' in args; args=[x for x in args if x!='-s']; allf='-a' in args; args=[x for x in args if x!='-a']; least=2
if '-l' in args: i=args.index('-l'); least=int(args[i+1]); del args[i:i+2]
if args:
    for q in args:
        q=q if q.startswith('func_') else 'func_'+q
        a=back.get(nm(q),q) if q not in name or '-2' in sys.argv else q; b=name[a]
        print('=====',a,'->',b,len(A[a]),len(B[b]))
        for t,i,j,k,l in hunks(a,b)[0]:
            print('--- at',A[a][max(0,min(i,len(A[a])-1))][0][-6:],B[b][max(0,min(k,len(B[b])-1))][0][-6:])
            if short:
                for w,Z,f in((1,A[a][i:j],0),(2,B[b][k:l],1)):
                    T=[]
                    for x in Z:
                        z=norm(x[1],x[2],f)
                        m=re.search(r'(-?0x\w+)\((\$\w+)\)',x[2])
                        if re.match(r'l[bhw]|s[bhw]|[ls]wc1',z): z+=' '+(m[1] if m else x[2].split(',')[-1].strip())
                        elif QUIET.match(z) and not z.startswith('addiu'): continue
                        elif z=='addiu': z='addiu '+x[2].split(',')[-1].strip()
                        T.append(z.replace('$zero','0').replace(' & 0xFFFF)($at)',')'))
                    if T: print('  %d'%w,'; '.join(T))
                continue
            for x in A[a][i:j]: print('  1 ',x[1],x[2])
            for x in B[b][k:l]: print('  2 ',x[1],x[2])
    sys.exit()
taken={}
for f in [D+'config/SLPM_656.92/%s.use.txt'%p for p in PARTS]:
    for l in open(f):
        if l[0]!='#' and l.strip(): taken[l.split()[0]]='use'
for f in [D+'config/SLPM_656.92/%s.tested.txt'%p for p in PARTS]:
    for l in open(f):
        x=l.split()
        if len(x)>4 and x[0] in taken: taken[x[0]]=x[-1]
src={}
for f in glob.glob(D+'src/SLPM_654.28/**/*.c',recursive=True):
    L=open(f).read().split('\n')
    for i,l in enumerate(L):
        m=re.match(r'^[A-Za-z][\w \*]*?\b(func_\w+)\(.*\) \{$',l)
        if m:
            j=i
            while j<len(L) and L[j]!='}': j+=1
            src.setdefault(m[1],['',f.split('/')[-1]]); src[m[1]][0]+='\n'.join(L[max(0,i-3):j])
out=[]
for a in taken:
    if kind.get(a)!='changed' or a not in A or name[a] not in B or a not in src: continue
    if not allf and re.search(r'VERSION_F2|GAME\(|F2_|F1_ONLY|GAME_T',src[a][0]): continue
    w,n=weight(a,name[a])
    if w>=least: out.append((w,n,len(B[name[a]]),a,name[a],taken[a],src[a][1]))
for o in sorted(out,reverse=True): print('%4d  %4d->%4d %s %s covered %s %s'%o)
print(len(out))
