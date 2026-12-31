"""f2args9.py: calls and definitions with more than eight whole-number arguments in File 2's own C (drafts): the ninth and later ones
lie on the stack, 8 bytes each, which m2c takes for 4 (a ninth and an eleventh, with nothing between). To be compared with the asm."""
import re,glob,sys
src=open('/home/claude/outbreak-pc/tools/dev/session/f2reach.py').read(); ns={}; exec(src[src.index('def active(t)'):src.index("TY=dict")],{'re':re},ns)
S='/home/claude/outbreak-decomp/src/SLPM_654.28/'
def split(b,i):
    d=1; a=['']
    while d and i<len(b):
        x=b[i]; i+=1
        if x in '([{': d+=1
        if x in ')]}': d-=1
        if not d: break
        if x==',' and d==1: a.append(''); continue
        a[-1]+=x
    return [z.strip() for z in a]
for f in sorted(glob.glob(S+'*/*.c')):
    L=open(f).read().split('\n'); st=[]; own=[]
    for l in L:
        m=re.match(r'\s*#\s*(ifdef|ifndef|if|else|endif)\s*(\w*)',l)
        if m:
            k,w=m[1],m[2]
            if k=='ifdef': st.append(1 if w=='VERSION_F2' else 0)
            elif k=='ifndef': st.append(-1 if w=='VERSION_F2' else 0)
            elif k=='if': st.append(0)
            elif k=='else' and st: st[-1]=-st[-1]
            elif k=='endif' and st: st.pop()
        own.append(l if '/f2' in f or 1 in st else '')
    t='\n'.join(own); cur=None
    for m in re.finditer(r'\b((?:F2_)?func_[0-9A-F]{8})\(',t):
        a=split(t,m.end())
        n=len([x for x in a if not re.match(r'(const )?f32\b[^*]*$',x) and not re.fullmatch(r'-?[\d.]+f',x)])
        if n>8:
            s=t.rfind('\n',0,m.start())+1; kind='def' if re.match(r'[a-z]',t[s:s+1]) else 'call'
            if kind=='def' and t[m.end():].split(')',1)[1:2] and ';' in t[m.end():t.find('\n',m.end())+200].split('{')[0]: kind='proto'
            h=re.findall(r'(?m)^[A-Za-z][^;=\n]*?(\w*func_[0-9A-F]{8})\([^;]*?\{$',t[:m.start()])
            if kind!='proto': print(f[len(S):],t[:m.start()].count('\n')+1,kind,'in '+h[-1] if kind=='call' and h else '',m[1],len(a),' | '.join(a[7:])[:150])
