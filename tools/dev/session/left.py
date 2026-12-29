# left.py [BUILD]: the functions nobody has decompiled yet that the linked program refers to: name, instructions in the original, who calls it.
import re,subprocess,sys,glob
b=sys.argv[1] if len(sys.argv)>1 else 'build/trace32'
st=set(re.findall(r'^int (\w+)\(void\) \{ pc_unimpl',open(b+'/gen/stubs.c').read(),re.M))
al=dict(re.findall(r'--defsym,(\w+)=(\w+)',open(b+'/gen/aliases.rsp').read()))
st={t for t in st if al.get(t,t) in st}
D='/home/claude/outbreak-decomp/asm/SLPM_654.28/'
n={}
for f in glob.glob(D+'*/text.s')+glob.glob(D+'*/nonmatchings/**/*.s',recursive=True):
    o=f[len(D):].split('/')[0]; fn=None
    for l in open(f,errors='ignore'):
        m=re.match(r'\s*glabel (\w+)',l)
        if m: fn=(o,m[1]); n[fn]=0
        elif fn and re.match(r'\s*/\*',l): n[fn]+=1
o=subprocess.run(['objdump','-dr','--no-show-raw-insn',b+'/outbreak-f1'],capture_output=True,text=True).stdout
who={}; fn=''; at={}
for l in subprocess.run(['nm',b+'/outbreak-f1'],capture_output=True,text=True).stdout.split('\n'):
    p=l.split()
    if len(p)==3 and p[2] in st: at[int(p[0],16)]=p[2]
for l in o.split('\n'):
    m=re.match(r'\w+ <(.*)>:',l)
    if m: fn=m[1]; continue
    for x in re.findall(r'<(\w+)>|\$0x(8[0-9a-f]{6})\b',l):
        t=x[0] or at.get(int(x[1],16))
        if t in st and t!=fn: who.setdefault(t,set()).add(fn)
for t in sorted(who):
    m=re.match(r'(?:(\w+?)__)?(func_\w+)',al.get(t,t)); ov=m[1] or 'main' if m else '?'
    c=n.get((ov,m[2] if m else t),'?')
    print(t,c,*sorted(who[t])[:4])
print('-- only from data (tables):')
d={}
for f in glob.glob(b+'/gen/data_*.s'):
    lab=''
    for l in open(f,errors='ignore'):
        m=re.match(r'(\w+):',l)
        if m: lab=m[1]
        for x in re.findall(r'\b(?:\w+__)?func_[0-9A-F]{8}\b',l):
            if x in st and x not in who: d.setdefault(x,set()).add(f.split('data_')[1][:-2]+':'+lab)
for t in sorted(d):
    if not re.match('netwk|nethttp|netdnas',t): print(t,n.get((re.match(r'(?:(\w+?)__)?',al.get(t,t))[1] or 'main','func_'+t.split('func_')[1]),'?'),*sorted(d[t])[:3])
