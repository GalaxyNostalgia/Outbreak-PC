def boot(k=0,ch=0):
    g.draw(0)
    for at,b in [(1100,'START'),(1300,'START'),(1400,'START'),(1500,'CIRCLE'),(1650,'CIRCLE'),(1900,'CIRCLE'),(2150,'CIRCLE'),(2400,'CIRCLE'),(2650,'CIRCLE')]:
        g.run(max(at-g.vb,1)); g.run(6,b)
    for i in range(100):
        if P.state()[0]==2 and not P.busy(): break
        g.run(20)
    g.snap('start')
def shot(k): g.shot('/tmp/w/p%d.png'%k)
def readf(z,k=None):
    x,zz=P.reach(z)[:2]; P.go(x,zz,near=30); P.face(z['x'],z['z']); g.run(10); P.press(); g.run(40)
    g.tap('LEFT',4,16); g.tap('CIRCLE',4,60)
    if k is not None: shot(k)
    for i in range(12):
        if not P.menu() and not P.busy() and P.act()[1]<12: break
        g.tap('CROSS',4,40)
    P.wait(1500); g.run(30)
def walkin(x,z,n=100):
    P.go(x,z,near=60); P.face(x,z)
    for i in range(n):
        g.run(6,'UP')
        if P.busy(): return True
def readmsg(k=None,n=20):
    for i in range(n):
        if not P.busy() and not P.menu(): break
        if k is not None and i==1: shot(k)
        g.tap('CROSS' if P.menu() else 'CIRCLE',4,40)
    P.wait(600)
def wait2(self,n=600,skip=True):
    self.scene()
    for i in range(n//10):
        if self.menu():
            self.g.run(30); shotlog(); self.g.run(3,'CROSS'); self.g.run(20); continue
        if not self.busy(): return True
        if skip and i%4==3: self.g.run(3,'CIRCLE'); self.g.run(7)
        else: self.g.run(10)
    return False
LOGK=[0]; LOGON=False
def shotlog():
    if LOGON and LOGK[0]<12: shot(LOGK[0]); LOGK[0]+=1
import types
P.wait=types.MethodType(wait2,P)
def wait3(self,n=600,skip=True):
    self.scene(); was=False
    for i in range(n//10):
        if self.menu():
            self.g.run(30); shotlog(); self.g.run(3,'CROSS'); self.g.run(20); continue
        if not self.busy(): return True
        b=self.g.rd(self.g.addr('D_0048FE70')+0x298,'B')
        if b and not was: self.g.run(40); shotlog(); was=True
        if skip and i%4==3: self.g.run(3,'CIRCLE'); self.g.run(7); was=False
        else: self.g.run(10)
    return False
P.wait=types.MethodType(wait3,P)
def trig(id):
    z=P.zone(kind=3,id=id)
    if not z or not z['on']: print('zone',id,'off'); return
    try: P.go(z['x'],z['z'],near=60)
    except Stuck as e: print('STUCK',e)
    P.face(z['x'],z['z'])
    for i in range(80):
        if not P.zone(kind=3,id=id)['on']: break
        g.run(6,'UP')
    P.wait(3000); print('did',id,g.vb,'on now:',[(z['kind'],z['p'][0]) for z in P.zones() if z['on']])
def to(room,x,z):
    try: P.go(x,z,near=60)
    except Stuck as e: print('STUCK',e)
    P.face(x,z)
    for i in range(60):
        if P.room()==room: break
        g.run(6,'UP')
    P.wait(2000); print('room',P.room(),g.vb)
