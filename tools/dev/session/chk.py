# chk.py file.c [func...]: every guarded function of a game file against the asm, by counts: loads and stores (width, offset),
# calls, constants, symbols, float compares and arithmetic. One line each, orig/ours. What is on one side only comes first (!).
import collections,os,re,subprocess,sys
R='/home/claude/outbreak-decomp/'; ov=os.environ.get('OVL','game'); f=sys.argv[1]; want=[x if x.startswith('func') else 'func_'+x for x in sys.argv[2:]]
def I(x):
    m=re.match(r'\((0x\w+) & 0xFFFF\)',x)
    return int(m[1],16)&0xFFFF if m else int(x,0)
H=lambda n: 'func_'+n[5:].zfill(8) if n.startswith('func_') else 'D_'+n[2:].zfill(8) if n.startswith('D_') else n
AT={}
def S(y,a):
    q=re.match(r'-?(0x)?[0-9a-fA-F]+(?=\(|$)',a) or re.search(r'(?<=\+ )0x\w+',a)
    return '%X'%(int(y[2:],16)+(int(q[0],0) if q else 0)) if y.startswith('D_') else y
def ins(cur,op,a,sym):
    a=[x.strip().replace('$','') for x in a.split(',')] if a else []
    if op=='sq' or op=='lq' or op=='sd' or op=='ld': 
        return
    m=re.match(r'(l[bhw]u?|s[bhw]|[ls]wc1)$',op)
    if m:
        if sym: cur['sym '+S(sym,a[1])]+=1; return
        n=re.match(r'(-?(?:0x)?[0-9A-Fa-f]+)\((\w+)\)',a[1])
        if n and n[2]=='gp': cur['sym %X'%(0x241C70+int(n[1],0))]+=1; return
        k=re.match(r'(.*)\((\w+)\)$',a[1])
        if k and k[2] in AT and AT[k[2]]: 
            q=re.match(r'\((0x\w+) & 0xFFFF\)',k[1]); cur['sym %X'%(int(q[1],16) if q else AT[k[2]]+int(k[1],0))]+=1; return
        if n and n[2] not in('sp','at','gp','29','1','28'): 
            o={'lbu':'lb','lhu':'lh','lwc1':'lw','swc1':'sw'}.get(op,op)
            cur['%s %X'%(o,int(n[1],0))]+=1
        elif n and n[2] in('at','gp','1','28'): cur['far']+=0
    elif op in('jal','j') and sym: cur['call '+sym]+=1
    elif op in('addiu','li') and sym: cur['sym '+S(sym,a[2])]+=1
    elif op=='addiu' and a[1] in('zero','0'): cur['# %d'%I(a[2])]+=1
    elif op in('slti','sltiu','andi','xori','ori') : cur['%s %d'%(op.replace('iu','i'),I(a[2]))]+=1
    elif op=='lui' and not sym:
        q=re.match(r'\((0x\w+) >> 16\)',a[1]); AT['at']=int(q[1],16)&~0xFFFF if q and a[0]=='at' else 0
        if a[0]=='at': return
        v=int(re.sub(r'^\((0x\w+) >> 16\)$',lambda m:hex(int(m[1],16)>>16),a[1]),0)
        if v>0x100 and v not in(0x3065,0xFFFF): cur['f %04X'%v]+=1
    elif op in('c.lt.s','c.le.s','c.eq.s','add.s','sub.s','mul.s','div.s','madd.s','div','divu','cvt.w.s','mult','multu'): cur[op]+=1
o={};cur=None
for l in open(R+f'asm/SLPM_654.28/{ov}/text.s'):
    m=re.match(r'glabel (\w+)',l)
    if m: cur=o.setdefault(H(m[1]),collections.Counter()); continue
    m=re.match(r'\s*/\* \w+ \w+ \w+ \*/\s+(\S+)\s*(.*)',l)
    if not m or cur is None: continue
    op,a=m[1],re.sub(r'/\*.*','',m[2]).strip()
    if op=='.word' : 
        if 'cvt.w.s' in l: cur['cvt.w.s']+=1
        continue
    s=re.search(r'\b((?:func|D|jtbl)_\w+|memset)',a); y=H(s[1].replace('jtbl_','D_')) if s else None
    if op=='lui' and y: AT['at']=0; continue
    k=re.search(r'\+ (0x\w+)\)',a)
    ins(cur,op,a,y)
t=os.path.join(R,'src/SLPM_654.28',ov,'_chk_tmp.c'); src=open(f).read()
open(t,'w').write('#define NON_MATCHING\n'+src)
e=subprocess.run(['python3','-I','tools/try.py','f1.'+ov,t],cwd=R,capture_output=True,text=True); os.remove(t)
if 'Error' in e.stdout+e.stderr: print((e.stdout+e.stderr)[:1500]); sys.exit(1)
res={m[1]:(m[0]) for m in re.finditer(r'XX (func_\w+): (.*)',e.stdout)}
d=subprocess.run(['mips-linux-gnu-objdump','-dr','--no-show-raw-insn','-M','no-aliases',R+'build/try.o'],capture_output=True,text=True).stdout
g={};cur=None;L=d.split('\n')
for i,l in enumerate(L):
    m=re.match(r'[0-9a-f]+ <(\w+)>:',l)
    if m: cur=g.setdefault(H(m[1]),collections.Counter()); continue
    m=re.match(r'\s*[0-9a-f]+:\t(\S+)\s*(.*)',l)
    if not m or 'R_MIPS' in l: continue
    r=re.search(r'R_MIPS_(\w+)\s+(\S+)',L[i+1]) if i+1<len(L) else None
    if r and r[1]=='HI16': continue
    ins(cur,m[1],re.sub(r'<.*','',m[2]).strip(),H(re.sub(r'[+-].*','',r[2])) if r else None)
names=want or [H(x) for x in re.findall(r'(?m)^[A-Za-z_][^\n;{}#=()]*\b(func_\w+)\s*\([^;{]*\)\s*\{',src)]
for n in names:
    if n not in o or n not in g: print(n,'?'); continue
    if n not in res: continue
    a,b=o[n],g[n]; A=[];B=[]
    for k in sorted(set(a)|set(b)):
        x,y=a[k],b[k]
        if x==y: continue
        if (x==0)!=(y==0): A.append('!%s %d/%d'%(k,x,y))
        elif k[0] in 'cs#' or k.startswith('f ') : B.append('%s %d/%d'%(k,x,y))
        elif abs(x-y)>max(1,x//4): B.append('%s %d/%d'%(k,x,y))
    print(n[5:],res[n].split(':')[-1].strip()[:40],'|',' '.join(A+B)[:int(os.environ.get('W','420'))])
