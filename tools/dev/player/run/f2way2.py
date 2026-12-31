exec(open('/tmp/w/way1.py').read(),globals())
q=None
def ons(): return [(z['kind'],z['p'][0],int(z['x']),int(z['z'])) for z in P.zones() if z['on']]
def settle(n=12):
    for i in range(n):
        P.wait(3000); g.run(120)
        if not P.busy() and not P.menu():
            g.run(200)
            if not P.busy(): break
def partner(i=1): return g.addr('D_0047BD30')+i*0x1100
def pp(i=1): return tuple(g.rd(partner(i)+0x38,'3f'))
def nearp(r):
    for k in range(6):
        p=pp()
        try: P.go(p[0],p[2],near=r)
        except Stuck: g.run(40); continue
        break
    P.face(pp()[0],pp()[2],0x200)
def up2():
    way1(); P.door(2); settle(); trig(8); settle(); to(5,9825,12850); settle(); g.snap('room5')
def helpmark():
    trig(9); settle(); trig(10); settle()
    for t in range(4):
        nearp(95); g.run(4,'CIRCLE'); g.run(60)
        if P.act()[1]>12: break
    g.run(100); settle(); g.snap('help')
def spray():
    g.tap('START',4,60)
    for b in ('LEFT','RIGHT','CIRCLE','DOWN'): g.tap(b,4,40)
    g.tap('CIRCLE',4,40)
def ask():
    g.tap('START',4,60)
    for b in ('LEFT','RIGHT','CIRCLE'): g.tap(b,4,40)
    g.tap('CIRCLE',4,40)
def lessons():
    helpmark(); spray(); g.run(60); settle(); g.snap('sprayed'); ask(); g.run(20); q=partner()
    for t in range(6):
        nearp(80); g.tap('CIRCLE',4,30)
        if 0 in g.rd(q+0xc94,'2B'): break
    settle(); g.snap('pipe'); g.tap('START',4,60); g.tap('RIGHT',4,40); g.tap('CIRCLE',4,40); g.tap('DOWN',4,40); g.tap('DOWN',4,40); g.tap('CIRCLE',4,40)
    for i in range(24):
        g.run(30)
        if not g.rd(P.me+0xc95,'B'): break
    if P.menu(): g.tap('CROSS',4,40)
    settle(); g.snap('gave'); print('gave',g.vb,ons())
def kickdoor():
    trig(16); settle(); P.go(8650,12990,near=20)
    for i in range(16):
        P.hit(-0x8000,1)
        for k in range(20):
            if P.busy(): break
            g.run(5)
        if P.busy() and P.msg()!=(0,0) or P.pos()[2]<12950: break
    settle(); g.snap('broke'); print('broke',g.vb,P.pos())
def toroom11():
    if P.pos()[2]>12950:
        P.go(8650,12990,near=20); P.face(8650,12800,0x200)
        for i in range(8):
            g.tap('CIRCLE',4,60)
            if P.pos()[2]<12950: break
    settle(); P.door(11); settle(); g.snap('r11'); trig(18); settle(); g.snap('corpse'); print('r11',g.vb,ons())
def loot():
    g.tap('START',4,60)
    for b in ('LEFT','CIRCLE','CIRCLE','RIGHT','CIRCLE'): g.tap(b,4,40)
    for i in range(4):
        if not P.menu(): break
        g.tap('CROSS',4,60)
    settle(); g.snap('coin'); print('coin',g.vb,ons(),g.rd(P.me+0xc94,'4B'))
def close():
    for i in range(5):
        if not P.menu(): break
        g.tap('CROSS',4,60)
    if P.menu(): g.tap('START',4,60)
def reload():
    z=[z for z in P.zones() if z['kind']==128][0]; P.go(z['x'],z['z'],near=60); P.face(z['x'],z['z']); g.tap('CIRCLE',4,60)
    for i in range(6):
        if not P.menu() and not P.busy(): break
        g.tap('CIRCLE',4,40)
    g.run(90); g.tap('START',4,60)
    for b in('LEFT','CIRCLE','CIRCLE','RIGHT','DOWN','CIRCLE'): g.tap(b,4,40)
    g.tap('LEFT',4,40)
    for b in('CIRCLE','CIRCLE','RIGHT','DOWN'): g.tap(b,4,40)
    g.tap('CIRCLE',4,60)
def nextroom():
    z=[z for z in P.zones() if z['kind'] in(0,1) and z['on']][0]; r=P.room(); print(z['p'][:3])
    try: P.door(z['p'][1])
    except Stuck as e: print(e)
    if P.room()==r: to(z['p'][1],z['x'],z['z'])
    settle(); print('room',P.room(),g.vb,P.pos(),ons())
def crawl():
    trig(24); settle()
    try: P.go(8912,12770,near=60)
    except Exception as e: print(repr(e)[:100])
    P.face(8912,12750); g.tap('CIRCLE',4,60)
    for i in range(6):
        if not P.menu() and not P.busy(): break
        g.tap('CIRCLE',4,40)
    settle(); g.tap('START',4,60)
    for b in ('RIGHT','DOWN','CIRCLE','CIRCLE'): g.tap(b,4,40)
    g.run(60); close(); settle(); g.snap('up'); print('up',g.vb,ons())
def nextz(k=0):
    z=[z for z in P.zones() if z['kind']==k and z['on']][0]; print(z['p'][:6])
    try: P.door(z['p'][1])
    except Stuck as e: print(repr(e)[:200])
    settle(); print(g.vb,P.room(),P.pos(),ons(),[(t['kind'],t['pos'],t['hp']) for t in P.things()])
def allway():
    up2(); lessons(); kickdoor(); toroom11(); loot(); reload(); g.run(60); close(); settle(); g.snap('reloaded'); nextroom(); crawl()
def pick(i):
    z=[z for z in P.zones() if z['kind']==128 and z['p'][0]==i][0]; P.go(z['x'],z['z'],near=60); P.face(z['x'],z['z']); g.tap('CIRCLE',4,60)
    for i in range(6):
        if not P.menu() and not P.busy(): break
        g.tap('CIRCLE',4,40)
    g.run(60)
def roof():
    nextz(0); g.snap('r14'); trig(25); settle(); pick(5); settle(); g.tap('START',4,60)
    for b in('RIGHT','DOWN','CIRCLE','CIRCLE'): g.tap(b,4,40)
    close(); settle(); g.snap('armed'); print('armed',g.vb,g.rd(P.me+0xc94,'4B'),ons())
    trig(26); settle(); trig(27); settle(); g.snap('t27'); print('t27',g.vb,P.msg(),ons(),[(t['kind'],t['pos'],t['hp']) for t in P.things()])
def th(): return [(t['kind'],t['act'],[int(v) for v in t['pos']],t['hp']) for t in P.things()]
def fight(n=20,shots=2,wait=60):
    for i in range(n):
        ts=[t for t in P.things() if t['hp']>0 and t['vis']]
        print(g.vb,th(),P.busy(),P.msg(),P.act())
        if not ts: return True
        if P.busy() or ts[0]['act'][0]==4: g.run(wait); continue
        try: P.shoot(ts[0],shots)
        except Stuck as e: print('stuck',str(e)[:80])
