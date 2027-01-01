"""f2grew.py [least]: functions that both games have, whose original in File 2 is longer or shorter than File 1's
by at least so many instructions (default 4), while the C has nothing about File 2 in it: the likely places where
a change of File 2's was missed. Prints the difference, the names and the file."""
import re,sys,glob,collections
D='/home/claude/outbreak-decomp/'; least=int(sys.argv[1]) if len(sys.argv)>1 else 4
def sizes(ver):
    n={}
    for f in glob.glob(D+'asm/'+ver+'/**/*.s',recursive=True):
        if '/en/' in f or '/data/' in f: continue
        cur=None
        for l in open(f,errors='replace'):
            m=re.match(r'\s*glabel (\w+)',l)
            if m: cur=m[1]; n.setdefault(cur,0); part=f; continue
            if l.startswith('endlabel'): cur=None
            elif cur and re.match(r'\s*/\* ',l) and not re.search(r'\bnop\b',l): n[cur]+=1
    return n
A,B=sizes('SLPM_654.28'),sizes('SLPM_656.92')
body={}
for f in glob.glob(D+'src/SLPM_654.28/**/*.c',recursive=True):
    t=open(f).read(); L=t.split('\n')
    for i,l in enumerate(L):
        m=re.match(r'^(?:static )?[\w \*]+?\b(\w*func_\w+|\w+)\(.*\) \{$',l)
        if m and l[0] not in ' #/':
            j=i
            while j<len(L) and L[j]!='}': j+=1
            body.setdefault(m[1],[]).append(('\n'.join(L[max(0,i-3):j]),f[len(D)+20:]))
out=[]
for part in ('main','submain','demo','game','single','demo'):
    try: M=dict((x.split()[0],x.split()) for x in open(D+'config/SLPM_656.92/%s.map.txt'%part) if x.startswith('func_'))
    except FileNotFoundError: continue
    for a,x in M.items():
        if len(x)<3 or x[2]!='changed' or a not in A or x[1] not in B or a not in body: continue
        d=B[x[1]]-A[a]
        if abs(d)<least: continue
        if any(re.search(r'VERSION_F2|GAME\(|F2_|F1_ONLY|GAME_T',b) for b,_ in body[a]): continue
        out.append((abs(d),d,part,a,x[1],body[a][0][1],A[a]))
for o in sorted(out,reverse=True): print('%+4d of %4d %-7s %s %s %s'%(o[1],o[6],o[2],o[3],o[4],o[5]))
print(len(out))
