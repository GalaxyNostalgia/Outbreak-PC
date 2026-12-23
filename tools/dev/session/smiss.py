# undecompiled functions of an overlay, with sizes and who refers to them
import re,glob,sys,collections
ov=sys.argv[1]; R='/home/claude/outbreak-decomp/'
src="\n".join(open(f).read() for f in glob.glob(R+'src/SLPM_654.28/**/*.c',recursive=True))
have=set(re.findall(r"(?m)^[A-Za-z_][^\n;{}#=()]*\b(func_\w+)\s*\([^;{]*\)\s*\{",src))
fx=lambda x:"func_"+x[5:].zfill(8)
sz={};cur=None;ref=collections.defaultdict(set)
for l in open(R+f'asm/SLPM_654.28/{ov}/text.s'):
    if l.startswith("glabel "): cur=fx(l.split()[1]); sz[cur]=0
    elif cur and "*/" in l:
        sz[cur]+=1
        for x in re.findall(r"func_\w+",l): ref[fx(x)].add(cur)
d={}
for f in glob.glob(R+f'asm/SLPM_654.28/{ov}/data/*.s'):
    c=None
    for l in open(f):
        m=re.match(r"\s*[dj]label (\w+)",l)
        if m: c=m[1]
        for x in re.findall(r"\.word (func_\w+)",l): ref[fx(x)].add(c)
miss=[x for x in sz if x not in have]
print(len(miss),sum(sz[x] for x in miss))
for x in miss: print(x,sz[x],"<-"," ".join(sorted(y for y in ref[x])[:5]))
