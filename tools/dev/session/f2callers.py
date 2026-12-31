# callers.py part callee reg...: what File 2's callers put in the registers before the call
import re,sys
p,f,regs=sys.argv[1],sys.argv[2],sys.argv[3:]
for part in p.split(','):
  L=open(f'/home/claude/outbreak-decomp/asm/SLPM_656.92/{part}/text.s').read().split('\n'); cur=''
  mp={}
  for l in open(f'/home/claude/outbreak-decomp/config/SLPM_656.92/{part}.map.txt'):
    q=l.split()
    if len(q)>1 and q[1].startswith('func_'): mp[q[1]]=q[0]
  for i,l in enumerate(L):
    if l.startswith('glabel '): cur=l.split()[1]; st=i
    if re.search(rf'(jal|j)\s+(func_)?0*{f.lstrip("0")}\b',l) or re.search(rf'(jal|j)\s+func_0*{f.lstrip("0")}$',l):
        r=[]
        for reg in regs:
            for k in [i+1]+list(range(i-1,st,-1)):
                m=re.search(r'\*/\s+(.*)',L[k]); 
                if not m: 
                    if 'L00' in L[k] and k!=i+1: r.append(reg+':<branch>'); break
                    continue
                t=m[1]
                if k!=i+1 and re.match(r'jalr?\s',t): r.append(reg+':<after call>'); break
                if re.match(rf'(?!s[whdbq]|swc1|b|mtc1)\S+\s+\${reg},',t) or re.match(rf'mtc1\s+\S+ \${reg}$',t): r.append(re.sub(r'\s+',' ',t)); break
            else: r.append(reg+':<arg of the caller>')
        print(cur[5:],mp.get(cur,'-')[5:],' | '.join(r))
