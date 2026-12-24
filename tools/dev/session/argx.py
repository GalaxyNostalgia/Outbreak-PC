# argx.py callee func...: for each call to callee, the last instructions that set a1, a2, a3, t0, f12, f13 (with what feeds a computed one)
import os,re,subprocess,sys
c=sys.argv[1].lstrip('0')
for f in sys.argv[2:]:
    t=[l.strip() for l in subprocess.run(['sh','/tmp/claude-0/ss.sh','game','func_'+f],capture_output=True,text=True).stdout.split('\n') if l.strip()!='nop']
    print('==',f)
    for i,l in enumerate(t):
        if re.match(r'jal\s+func_0*'+c,l):
            out=[]
            for r in (os.environ.get('R','a1,a2,a3,t0,t1,t2,f12,f13').split(',')):
                rng=[t[i+1]]+t[i-1:max(0,i-26):-1]; got=None
                chain=[];want=r
                for x in rng:
                    if re.match(r'jal|b |jr',x) and x is not rng[0]: 
                        if x.startswith('jal') and want in('v0','f0') : chain.append(x)
                        break
                    m=re.match(r'(\S+) (\w+), ?(.*)',x)
                    if not m: continue
                    if m[1]=='mtc1' and m[3]==want: chain.append(x); want=m[2]; continue
                    if m[2]==want and m[1][0]!='b' and not re.match(r's[bhwd]$|swc1|sq|mtc1',m[1]):
                        chain.append(x)
                        s=re.match(r'(\w+), (-?\w+)$',m[3]) 
                        q=re.findall(r'\b([avt]\d)\b',m[3])
                        if q and len(chain)<5 and not re.search(r'\(',m[3]): want=q[0]; continue
                        break
                if chain: out.append(r+': '+' < '.join(chain))
            print('  '+' | '.join(out))
