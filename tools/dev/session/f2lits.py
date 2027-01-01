"""f2lits.py: numbers that File 2 changed in a function (config/SLPM_656.92/<part>.map.txt, "numbers A>B") and that File 2's
generated C still has as File 1's literal: an offset written by hand, (u8 *)t + 0xBF8, that nothing translates. Also the fields
of the headers against those changes: a field that the header puts somewhere else than the originals say."""
import re,glob,collections
D='/home/claude/outbreak-decomp/config/SLPM_656.92/'; G='/home/claude/outbreak-pc/build/f2/gen/src/'
src=open('/home/claude/outbreak-pc/tools/dev/session/f2reach.py').read(); ns={}
exec(src[src.index('def active(t)'):src.index("TY=dict")],{'re':re},ns); active=ns['active']
n=0; votes=collections.defaultdict(collections.Counter)
for p in('main','submain','demo','game','single'):
    ch={}
    for l in open(D+p+'.map.txt'):
        m=re.match(r'(func_\w+) (func_\w+) (.*)',l)
        if m:
            c=re.findall(r'\b([0-9A-F]+)>([0-9A-F]+)',m[3])
            if c: ch[m[2]]=(m[1],c)
            for a,b in c: votes[a][b]+=1
    for f in sorted(glob.glob(G+p+'/*.c')):
        t=active(open(f).read())
        for m in re.finditer(r'(?m)^[A-Za-z_][\w \*]*?\b(func_[0-9A-F]{8})\([^;{}]*\)\s*\{\n(.*?)^\}',t,re.S):
            if m[1] not in ch: continue
            b=re.sub(r'/\*.*?\*/','',m[2],flags=re.S)
            for x,y in ch[m[1]][1]:
                v=int(x,16)
                if v<0x20: continue
                h=[z for z in re.findall(r'[^\n]*\b(?:0[xX]0*%s|%d)\b[^\n]*'%(x,v),b,re.I)]
                tr=re.search(r'\b(?:0[xX]0*%s|%d)\b'%(y,int(y,16)),b,re.I)
                if h and 'GAME(' not in h[0]: print('%s/%s %s (%s): %s>%s%s : %s'%(p,f.split('/')[-1],m[1],ch[m[1]][0],x,y,' (has both)' if tr else '',h[0].strip()[:110])); n+=1
print(n)
