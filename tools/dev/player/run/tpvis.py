# tpvis.py: third person: how much of our character is seen, in random places of every room: vis(k, n) (server from save_c5).
# Four pictures of the same moment: with him, without; the same without the room. Kept: the places where less than a third of him shows.
exec(open('/tmp/w/captour2.py').read(),globals()); exec(open('/tmp/w/tp.py').read(),globals())
import numpy as np, random
from PIL import Image
LIMIT=100000; g.limit=0
def ppm():
    p='/tmp/w/vis/%s.ppm'%NAME; g.cmd('shot '+p); return np.asarray(Image.open(p).convert('RGB')).astype(np.int16)
def seen(base):                 # (seen, of): pixels that he changes
    r=[]
    for room in (1,0):
        q=[]
        for me in (0xffffffff,0x00ffffff):
            g.back(base)
            for i in range(3):
                g.w(P.me+0xCE8,'I',me)
                if not room: g.w(g.addr('D_00470090')+1,'B',0)
                g.run(2)
            q.append(ppm())
        r.append(int((np.abs(q[0]-q[1]).sum(2)>12).sum()))
    return r
def rooms(k):
    if 't0' in g.snaps: g.back('t0')
    else: boot2(k); third(1); g.snap('t0')
    P.menu() and g.tap('CROSS',4,40); todo={}; done=set(); first=True
    while True:
        if not first:
            r=next((q for q in sorted(todo) if q not in done),None)
            if r is None: return
            g.back('t0'); kd,i2=todo[r]; done.add(r); G=g.addr('D_0048BF60'); O=g.addr('D_00306590')
            g.w(G+0x35,'B',i2&0xff); g.w(G+0x37,'B',{0:1,1:2,6:4}[kd]); g.w(O+0x20,'2H',g.rd(O+0x1a,'H'),r); g.w(O+0x18,'B',1)
            try:
                for i in range(80):
                    g.run(10)
                    if P.room()==r and P.state()[0]==2: break
                g.run(60)
            except Crash as e: print('room',r,'bad',str(e)[:100],flush=True); continue
            if P.room()!=r: continue
        else: done.add(P.room())
        first=False
        for z in P.zones():
            p=z['p']
            if z['kind'] in (0,1): todo.setdefault(p[1],(z['kind'],p[2]))
            elif z['kind']==6 and p[3] in (4,5): todo.setdefault(p[6],(6,p[7]|(0x80 if p[3]==4 else 0)))
        for q in list(todo):
            if not 0<q<256: del todo[q]
        yield P.room()
def vis(k,n=10,seed=1,only=None):
    rnd=random.Random(seed); T=[]; bad=0
    for r in rooms(k):
        if only and r not in only: continue
        try:
            rnd=random.Random(seed*1000+r); P.fine.clear(); N=P.flood()
            for i in range(20):
                if P.state()[0]==2 and not P.busy(): break
                g.run(30)
            g.snap('room'); L=[]
            for i in range(n):
                q=rnd.choice(N); yaw=rnd.uniform(-math.pi,math.pi); g.back('room')
                g.w(P.me+0x38,'3f',q[0],q[1],q[2]); g.w(P.me+0x92,'h',s16(int(yaw*32768/math.pi))); g.run(4); look3(yaw); g.draw(1); g.run(14)
                if P.state()[0]!=2 or not g.rd(P.me+1,'b') or g.rd('pc_vblank_count','I')-g.rd(C3,'I')>6: continue
                g.snap('spot'); a,b=seen('spot')
                if b<800: continue
                L.append(a/b); T.append((a/b,r,q[:3],yaw,g.rd(C3+52,'f')))
                if a/b<.33:
                    bad+=1; g.back('spot'); g.run(2); g.shot('/tmp/w/vis/%s_%d_%02d_%d.png'%(NAME,k,r,i),(480,360))
                g.back('spot'); g.draw(0)
            print('room',r,'spots',len(L),'least %.2f'%min(L,default=0),'under a third',sum(x<.33 for x in L),flush=True)
        except (Stuck,Crash,IndexError) as e: print('room',r,repr(e)[:120],flush=True)
    print('scenario',k,'spots',len(T),'hidden',bad,'under half',sum(t[0]<.5 for t in T),'mean way back %.2f'%(sum(t[4] for t in T)/len(T)),'under 0.3: %d'%sum(t[4]<.3 for t in T)); return T
