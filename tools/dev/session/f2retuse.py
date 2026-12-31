# retuse.py part callee...: how File 2's callers use what comes back (v0 / f0)
import re,sys
p=sys.argv[1]
L=open(f'/home/claude/outbreak-decomp/asm/SLPM_656.92/{p}/text.s').read().split('\n')
for f in sys.argv[2:]:
    u=0;n=0;ex=[]; cur=''
    for i,l in enumerate(L):
        if l.startswith('glabel '): cur=l.split()[1][5:]
        if re.search(rf'jal\s+func_(00)?{f.lstrip("0")}$',l):
            n+=1
            for k in range(i+2,i+14):
                m=re.search(r'\*/\s+(.*)',L[k])
                if not m: continue
                t=m[1]; a=t.split(None,1)
                if re.match(r'(jal|b|j)\b',t): break
                ops=a[1] if len(a)>1 else ''
                parts=[x.strip() for x in ops.split(',')]
                store=a[0][0]=='s' and a[0] in('sw','sh','sb','sd','sq','swc1') or a[0] in('beqz','bnez','beq','bne','mtc1','c.lt.s','c.le.s','blez','bgtz','bltz','bgez')
                src=ops if store else ','.join(parts[1:])
                if re.search(r'\$(v0|f0)\b',src): u+=1; ex.append(cur+': '+re.sub(r'\s+',' ',t)); break
                if parts and parts[0] in('$v0','$f0'): break
    s=next(i for i,l in enumerate(L) if l=='glabel func_00'+f.lstrip('0')); e=next(i for i in range(s,len(L)) if L[i].startswith('endlabel'))
    w=[re.sub(r'\s+',' ',re.search(r'\*/\s+(.*)',x)[1]) for x in L[s:e] if re.search(r'\$(v0|f0),',x) and '*/' in x][-2:]
    print(f,f'{u}/{n} read it',ex[:3],'| last set:',w)
