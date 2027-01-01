exec(open('/tmp/w/fstart.py').read(),globals())
def menu():
    g.draw(0)
    for at,b in [(1100,'START'),(1300,'START'),(1400,'START'),(1500,'CIRCLE'),(1650,'CIRCLE'),(1900,None)]:
        g.run(max(at-g.vb,1)); b and g.run(6,b)
    g.snap('menu')
def scen(n,ch=0,k=0):
    g.back('menu')
    for i in range(n): g.run(6,'RIGHT'); g.run(50)
    g.run(6,'CIRCLE'); g.run(240)
    for i in range(ch): g.run(6,'RIGHT'); g.run(30)
    for i in range(3): g.run(6,'CIRCLE'); g.run(240)
    last=None
    for i in range(500):
        g.run(20); s=P.state()
        if s!=last or i%25==0:
            print(g.vb,s,P.room() if s[0]==2 else '',P.busy()); last=s
            if k<12: g.draw(1); g.run(2); shot(k); g.draw(0); k+=1
        if s[0]==2 and not P.busy(): break
        if i%6==5: g.run(3,'CIRCLE')
    g.snap('s%d'%n); print('playing',g.vb,P.room(),P.pos(),k)
def trap(f,*a,**k):
    try: return f(*a,**k)
    except BaseException as e:
        if 'Crash' in type(e).__name__: raise
        return 'FAIL '+repr(e)[:160]
def get(i,tries=4):          # an item by its number in the list, over ledges if need be
    t=[t for t in P.items() if t['i']==i][0]; x,y,z=t['pos']
    if not P.near(x,y,z): print(' over',trap(P.way,lambda: bool(P.near(x,y,z)),3))
    return trap(P.take,i=i,tries=tries)
def keys():                  # what in this room wants an item, and which
    return [(z['p'][2],z['x'],z['z'],z['on'],z['p'][:10]) for z in P.zones() if z['kind']==4]

def shut_(id): return g.rd(g.addr('D_00490210')+12*P.room(),'H')>>id&1
def bash(z,most=120):        # breaks a locked door (kinds 0, 2) with what he has in hand or his fists
    import math
    zs=[y for y in P.zones() if y['kind']==z['kind'] and y['p'][0]==z['p'][0]]; f=None
    for y in zs:
        try: f=P.front(y); z=y; break
        except BaseException as e: continue
    if not f: return 'nowhere to stand'
    P.go(*f,near=16); P.at(z); room=P.room()
    for k in range(most):
        if not shut_(z['p'][0]) or P.room()!=room: return k
        if P.held(): P.shake()
        if P.busy(): P.wait(300)
        P.hit(int(math.atan2(z['x']-P.pos()[0],z['z']-P.pos()[2])*32768/math.pi))
        if k%10==9: P.go(*f,near=16); P.at(z)
    return 'still shut'
