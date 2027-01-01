# a helper for playing a scenario through: keeps our health up (so that it is the road that is tested, not the player)
if not hasattr(g,'_run0'):
    g._run0=g.run
    def _r(n=1,*b,**k):
        r=g._run0(n,*b,**k)
        try:
            if P.state()[0]==2 and 0<P.hp()<g.rd(P.me+0x542,'h'): g.w(P.me+0x540,'h',g.rd(P.me+0x542,'h'))
        except Exception: pass
        return r
    g.run=_r
def Z(k,id): return [z for z in P.zones() if z['kind']==k and z['p'][0]==id][0]
def st(t=''): print(t,g.vb,'room',P.room(),[round(v) for v in P.pos()],'hp',P.hp(),P.slots(),'msg',P.msg(),'busy',P.busy())
def dr(room):
    r=trap(P.door,room); st('door %s %s'%(room,str(r)[:120])); return r
def useat(z,item,turn=True):        # an item used at a zone: as near as we get, facing it
    import math
    f=trap(P.reach,z)
    if isinstance(f,tuple): trap(P.go,f[0],f[1],20)
    else:
        n=P.near(z['x'],z['y'][0],z['z'],160)
        if n: trap(P.go,n[0][0],n[0][-1] if len(n[0])<4 else n[0][1],20)
    P.turn(s16(math.atan2(z['x']-P.pos()[0],z['z']-P.pos()[2])*32768/math.pi))
    r=trap(P.use,item); g.run(60); st('use %s: %s'%(item,r)); return r
def to(*rooms):                     # room after room
    for r in rooms:
        if P.room()==r: continue
        x=dr(r)
        if P.room()!=r:
            for z in [z for z in P.zones() if z['kind'] in (0,1) and z['p'][1]==r]:
                x=trap(P.door,r,z); st('again door %s %s'%(r,str(x)[:100]))
                if P.room()==r: break
        if P.room()!=r: print('NOT INTO',r); return False
    return True
def drop(id):
    pass
def lift(up=True):
    z=[z for z in P.zones() if z['kind']==6 and z['on'] and z['y'][0]-60<=P.pos()[1]<=z['y'][1]]; z=z and z[0] 
    n=P.near(z['x'],P.pos()[1],z['z'],120); trap(P.go,n[0][0],n[0][1],16) if n else None
    P.face(z['x'],z['z']); P.press('CIRCLE'); g.run(120); st('lift'); P.wait(1500); st('lift')
def ladder(b='UP'):                 # the ladder of this floor (kind 6), to its other end
    y=P.pos()[1]; zs=[z for z in P.zones() if z['kind']==6 and z['on'] and z['y'][0]-60<=y<=z['y'][1]]
    for z in zs:
        h=z['p'][2]; n=sorted(P.near(z['x'],y,z['z'],150),key=lambda a:math.hypot(a[0]-z['x'],a[1]-z['z']))
        if not n: continue
        trap(P.go,n[0][0],n[0][1],20); P.turn(s16(h)); P.press('CIRCLE'); g.run(60)
        if P.act()[:2]==(1,52) or P.act()[1] in (51,15,52) or P.busy():
            r=trap(P.climb,b); st('ladder %s'%r); return True
    st('no ladder'); return False
import math
def s16(a): return (int(a)+0x8000&0xFFFF)-0x8000
_v=P.me+0xBC4
if not hasattr(g,'_run1'): g._run1=g.run
def _r1(n=1,*b,**k):
    r=g._run1(n,*b,**k)
    try:
        if P.state()[0]==2: g.w(_v,'I',0)
    except Exception: pass
    return r
g.run=_r1
VIR=[]
def to1(r):                         # one door, without looking for ways by climbing
    w=P.way; P.way=lambda *a,**k: None
    try: return to(r)
    finally: P.way=w
def dz(room,id,k=0):
    w=P.way; P.way=lambda *a,**kk: None
    try: r=trap(P.door,room,Z(k,id))
    finally: P.way=w
    st('door %s/%s %s'%(room,id,str(r)[:110])); return P.room()==room
def up(x,zz,h,y,b='UP'):           # a ladder: from (x, zz), heading h, until we stand at about height y
    for t in range(8):
        trap(P.go,x,zz,20); P.turn(s16(h)); P.press('CIRCLE'); g.run(50)
        if not P.busy(): g.run(100); continue
        for i in range(150):
            g.run(10,b)
            if not P.busy(): break
        g.run(20)
        if abs(P.pos()[1]-y)<40: return True
    return False
