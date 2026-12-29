# need.py: what netaq and the game's online states call that isn't in C yet: roots -> closure, over main/submain/game/single/netaq
import re,glob,collections,sys
R='/home/claude/outbreak-decomp/'
have=set()
for ov in ('main','submain','game','netaq'):
    src="\n".join(open(f).read() for f in glob.glob(R+f"src/SLPM_654.28/{ov}/*.c"))
    have|={'func_'+x[5:].zfill(8) for x in re.findall(r"(?m)^[A-Za-z_][^\n;{}#=]*?\b(func_\w+)\s*\([^;{]*\)\s*\{",src)}
    have|=set(re.findall(r"(?m)^[A-Z_0-9]+\((func_\w{8})",src))
calls=collections.defaultdict(set); sz={}; where={}
fx=lambda x:'func_'+x[5:].zfill(8) if x.startswith('func_') else x
for ov in ('main','submain','game','netaq'):
    cur=None
    for l in open(R+f'asm/SLPM_654.28/{ov}/text.s'):
        if l.startswith('glabel '): cur=fx(l.split()[1]); sz[cur]=0; where[cur]=ov
        elif cur and '*/' in l:
            sz[cur]+=1
            for x in re.findall(r'\bfunc_[0-9A-F]+\b',l): calls[cur].add(fx(x))
            m=re.search(r'\b(?:jal|j)\s+(\w+)',l)
            if m: calls[cur].add(fx(m[1]))
def closure(roots):
    seen=set(); st=list(roots)
    while st:
        f=st.pop()
        if f in seen or f not in sz: continue
        seen.add(f)
        if f in have: continue
        st+=calls[f]
    return seen
if __name__=='__main__':
    na=[f for f in sz if where[f]=='netaq']
    on=[f for f in sz if where[f]=='game' and re.match(r'func_00[0-9A-F]{6}$',f) and 0x5CE820<=int(f[5:],16)<0x5D2390]
    for n,roots in (('netaq',na),('states',on),('both',na+on)):
        c=closure(roots); m=[f for f in c if f not in have]
        print(n,len(roots),'reach',len(c),'missing',len(m),sum(sz[f] for f in m)); by=collections.Counter(); bs=collections.Counter()
        for f in m: by[where[f]]+=1; bs[where[f]]+=sz[f]
        print('  ',dict(by),dict(bs))
    c=closure(na+on)
    print('main 1C+ missing:',sum(sz[f] for f in c if f not in have and where[f]=='main' and f>='func_001C'))
    print('main missing:',' '.join(f'{f[7:] if f.startswith("func") else f}:{sz[f]}' for f in sorted(c) if f not in have and where[f]=='main'))
    print('other missing:',' '.join(f'{f[5:]}:{sz[f]}' for f in sorted(c) if f not in have and where[f] in ('submain','game','single')))
