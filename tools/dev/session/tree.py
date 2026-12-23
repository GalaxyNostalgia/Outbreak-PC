# tree.py [ovl] func...: the functions not in C that each one leads to (through calls and the tables it loads), with sizes
import re,sys,subprocess
R='/home/claude/outbreak-decomp/'; ov=sys.argv[1]
fx=lambda x:"func_"+x[5:].zfill(8)
out=subprocess.run(['python3','/tmp/claude-0/smiss.py',ov],capture_output=True,text=True).stdout.split('\n')[1:]
sz={l.split()[0]:int(l.split()[1]) for l in out if l}
calls={};cur=None
for l in open(R+f'asm/SLPM_654.28/{ov}/text.s'):
    if l.startswith("glabel "): cur=fx(l.split()[1]); calls[cur]=set()
    elif cur: calls[cur]|={fx(x) for x in re.findall(r"func_\w+",l)}|set(re.findall(r"D_\w+|jtbl_\w+",l))
import glob
tab={}
for f in glob.glob(R+f'asm/SLPM_654.28/{ov}/data/*.s'):
    c=None
    for l in open(f):
        m=re.match(r"\s*[dj]label (\w+)",l)
        if m: c=m[1]
        for x in re.findall(r"\.word (func_\w+)",l): tab.setdefault(c,set()).add(fx(x))
done=set()
for r in sys.argv[2:]:
    st=[r]; got=[]; seen=set()
    while st:
        x=st.pop()
        if x in seen: continue
        seen.add(x)
        if x in sz and x not in done: got.append(x); done.add(x)
        if x not in sz and x!=r: continue
        for y in calls.get(x,()):
            if y.startswith('func_'): st.append(y)
            elif y in tab: st+=list(tab[y])
    print(r,'functions',len(got),'instructions',sum(sz[x] for x in got)); print('  ',' '.join(f'{x[5:]}:{sz[x]}' for x in sorted(got)))
