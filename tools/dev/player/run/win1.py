import math,time,types,random,struct
from play import Stuck
N=dict(globals()); N['g']=G[0]; N['P']=P[0]
src=open('/home/claude/outbreak-pc/tools/dev/player/s1.py').read()
exec(src,N)
def mark(n): print('*',n,'rooms',[p.room() for p in P],'vb',G[0].vb,'hp',[p.hp() for p in P],[p.state() for p in P],flush=True)
N['mark']=mark
old=m.both
def both3(*a,**k):
    old(*a,**k)
    for q,p in zip(G,P):
        if 0<q.rd(p.me+0x544,'h')<1500: q.w(p.me+0x544,'h',2300)
        q.w(p.me+0xBAC,'I',0)
m.both=both3; both=both3
STEPS='bar up hatch roof gap lift street alley tanker water sewer square bridge charge'.split()
def goon(names,secs=270):
    t=time.time()
    for f in names:
        for k in range(3):
            try: N[f](); break
            except Stuck as e: print('  stuck in',f,str(e)[:100],P[0].room(),P[0].pos(),P[0].act(),flush=True)
        if time.time()-t>secs or P[0].state()[0]!=2: print('next after',f,P[0].state()); return
exec(src.replace("P.take(10150); g.run(60); ","").replace("    P.door(5); ","    P.room()==5 or P.door(5); "),N); N['mark']=mark
def gap():
    p=P[0]; p.g.w(p.me+0x38,'3f',10330.,1800.,13550.); both(120); mark('put across'); print(p.pos(),p.act())
N['gap']=gap
def goon(names,secs=270):
    t=time.time()
    for f in names:
        for k in range(5):
            try: N[f](); break
            except (Stuck,StopIteration,ValueError) as e: print('  stuck in',f,repr(e)[:100],P[0].room(),P[0].pos(),P[0].act(),flush=True); both(100)
        else: print('gave up',f); return
        if time.time()-t>secs or P[0].state()[0]!=2: print('next after',f,P[0].state()); return
