# Scenario 1 from its start to its end, by the pad (run in a server of play.py: exec(open(...).read()); then the parts in order, or go_all()).
def boot(first=True, right=0):              # through the title to play; first: a save without anything unlocked; right: scenarios to the right
    g.draw(0)
    seq = [(1300, 'START')] + [(x, 'CIRCLE') for x in (1700, 1900, 2100, 2300, 2500, 2700)] + [(x, 'START') for x in (2900, 3000, 3100)] if first else \
          [(1950, 'START')] + [(x, 'CIRCLE') for x in (2150, 2350, 2550, 2750, 2950)] + [(x, 'START') for x in (3150, 3200, 3250, 3300)]
    for at, b in seq:
        if right and at == 2550: g.run(2540 - g.vb); [g.tap('RIGHT', 4, 50) for i in range(right)]
        g.run(max(at - g.vb, 1)); g.run(6, b)
    g.run(150)
def mark(n): g.snap(n); print('*', n, 'room', P.room(), 'vb', g.vb, 'hp', P.hp(), '%d,%d,%d' % P.pos())
def useat(item, z=None, **kw):              # uses an item at its place (a zone of kind 4)
    z = z or next(z for z in P.zones() if z['kind'] == 4 and z['p'][2] == item)
    q = P.reach(z, 70) or P.front(z); P.go(*q, near=16); P.face(z['x'], z['z']); g.run(20, 'UP'); g.run(4); f = P.flags(); P.use(item, **kw); g.run(20)
    print('used', item, 'vb', g.vb, 'new', sorted(P.flags() - f))
def place(item, x, z):                       # the zone where item is used, by its middle (several take the same one)
    return min((q for q in P.zones() if q['kind'] == 4 and q['p'][2] == item), key=lambda q: abs(q['x'] - x) + abs(q['z'] - z))
def has(id): return any(t and t[1] == id for t in P.slots())
def fetch(id, tries=4):                     # picks up item id, whatever gets in between
    for k in range(tries):
        if has(id): return
        try: P.take(id)
        except (Stuck, StopIteration) as e: print('  ', id, repr(e)[:80])
        if not has(id): g.run(60)
    if not has(id): raise Stuck('no item %d' % id)
def until(f, n=600, step=10, *b):           # runs until f() (n steps at the most)
    for i in range(n):
        if f(): return True
        g.run(step, *b)
    return False
def bar():
    P.take(10100); P.unlock(2, 10100); P.door(2); mark('r2')
def up():
    P.door(5); P.take(10150); g.run(60); P.take(10102); P.inner(3, 10102); mark('r5b')
    P.door(11); P.door(12); P.take(10103); P.door(11); useat(10103); P.wait(); mark('lift')
    for i in range(4):
        P.press(); g.run(40)
        if any(j[0] == 2 for j in P.jobs()): break
        z = next(z for z in P.zones() if z['kind'] == 4 and z['p'][0] == 10); P.go(*P.reach(z, 70), near=16); P.at(z)
    P.yes(20); P.wait(); g.run(300); print('e8' in P.flags()); mark('lifted')
def hatch():
    P.go(8085, 13576, near=20); P.turn(0x4000); g.run(20, 'UP'); P.press(); g.run(100); P.climb(); P.go(8980, 13380, near=40); P.turn(0x8000); g.run(20)
    until(lambda: P.room() == 13, 60, 20, 'UP'); P.wait(); g.run(40); mark('r13')
def ledge(x, z, h, y):                      # climbs what is ahead
    for k in range(5):
        P.go(x, z, near=16); P.turn(h, 0x200); g.run(16, 'UP'); P.press(); g.run(60); P.wait(900, skip=False)
        if P.pos()[1] > y: return
    raise Stuck('did not get up at %d,%d' % (x, z))
def roof():                                 # the fence beaten down, the announcement, the sign's ledge
    P.door(14); g.run(60); mark('r14'); P.equip(); P.fight(700, 8); P.unequip()
    for k in range(8):
        if 'e37' in P.flags(): break
        P.go(7840, 13390, near=24); P.hit(0, 2)
    print('fence', 'e37' in P.flags()); until(lambda: P.state()[0] != 2, 100); until(lambda: P.state()[0] == 2 and not P.busy(), 600); mark('count')
    ledge(7850, 13390, 0, 1550); ledge(8090, 13540, 0x4000, 1650); mark('ledge')
def gap():                                  # across to the next roof: with the others gone, a run-up and CIRCLE at the edge
    P.go(9900, 13550, near=30)
    for k in range(6):
        until(lambda: all(o[0] > 10260 or o[2] < 13400 for o in P.others()), 80, 20)
        P.go(10015, 13545, near=14, tries=2); P.turn(0x4000, 0x200); g.run(20, 'UP')
        for i in range(4):
            P.press(); g.run(30)
            if P.act()[1] > 11: break
        if P.act()[1] < 12: continue
        until(lambda: P.pos()[0] < 9965, 100, 2); until(lambda: P.pos()[0] > 10015, 100, 2); g.run(4, 'CIRCLE')
        until(lambda: P.act()[1] == 200 or not P.busy(), 60)
        for i in range(60):
            if not P.busy(): break
            g.run(3, 'CIRCLE', 'UP'); g.run(3, 'UP')
        if P.act()[1] in (200, 198): P.wait(900, skip=False)
        if P.pos()[0] > 10100: break
    mark('across')
def lift():
    P.door(16); g.run(30)
    for k in range(5):
        P.go(10820, 12650, near=20, tries=3); P.turn(0x4000, 0x300); P.press(); g.run(30)
        if not any(j[0] == 1 for j in P.jobs()): g.run(100); continue
        P.yes(); g.run(20)
        if until(lambda: P.room() == 17, 30, 20, 'UP'): break
    P.wait(); g.run(100); mark('r17')
def push(h, flag, n=60):                    # pushes what is ahead until the flag is set
    P.turn(h, 0x200); return until(lambda: flag in P.flags(), n, 60, 'UP')
def street():
    P.door(18); until(lambda: P.pos()[2] > 14040, 60, 10, 'UP'); g.run(100); mark('street')
    P.go(8920, 14340, near=25); print(push(0xC000, 'e82')); mark('car1')
    P.go(11100, 14060, near=60); P.go(11290, 14390, near=25); print(push(0xC000, 'e83')); until(lambda: P.room() == 19 and P.state()[0] == 2, 400); mark('r19')
def alley():                                # holds out in the alley until the officer has the gate open: with the pipe, the gun kept for later
    for i in (45, 43):
        try: P.take(i=i)
        except Stuck as e: print(e)
    gun = not has(103); P.equip(None if gun else 103)   # (a partner may be quicker)
    for i in range(200):
        if P.room() != 19: break
        if P.held(): P.shake()
        left = [j[2][1] for j in P.jobs() if j[0] == 16]
        if not gun and (not left or left[0] <= 1500 and not P.foes(400)): P.equip(); gun = 1
        if P.hp() < 900 and any(t and t[1] == 309 for t in P.slots()) and not P.foes(300): P.use(309)
        if P.foes(330):
            if gun: P.fight(330, 1) if P.rounds() > 4 else P.club(330, 1)
            else: P.club(330, 3)
        else: g.run(20)
    P.wait(); mark('r20')
def tanker():                               # the valve first, then round the zombies for the lighter, back, and light it; into the water
    z = P.zone(kind=3, id=14)
    for k in range(8):
        if 'e25' in P.flags(): break
        if P.held(): P.shake()
        P.go(11512, 8370, near=25, fear=100); P.at(z); P.press(); g.run(12)
        if any(j[0] == 2 for j in P.jobs()): P.yes(18); g.run(30)
        elif P.foes(300): P.fight(300, 1)
    P.wait(900, skip=False); mark('valve'); fetch(450)
    for k in range(6):
        if 'e26' in P.flags(): break
        if P.hp() < 700 and has(309): P.use(309)
        P.go(11880, 8360, near=60, fear=100); P.turn(0, 0x800)
        if has(450): P.use(450)
    print('lit', 'e26' in P.flags()); mark('fire')
def swim(x, z, near=25, n=300):
    r = P.room()
    for i in range(n):
        p = P.pos()
        if math.hypot(x - p[0], z - p[2]) < near or P.room() != r: return True
        P.face(x, z, 0x400); g.run(10, 'UP')
    return False
def water():
    for k in range(5):
        P.go(11955, 8280, near=20, fear=0); P.turn(0x4000, 0x300); g.run(20, 'UP'); P.press(); g.run(40)
        if P.act()[1] == 88: break
    until(lambda: P.act()[1] == 74, 60, 10); swim(12200, 8365); P.turn(0x4000, 0x200); g.run(200, 'UP'); P.press(); g.run(300, 'UP')
    P.wait(900, skip=False); until(lambda: P.room() != 20, 40, 10, 'UP'); P.wait(900, skip=False); g.run(60); mark('r21')
def hop(x, z, h, far=60):                   # up or down the step ahead
    y = P.pos()[1]
    for k in range(6):
        P.go(x, z, near=20); P.turn(h, 0x200); g.run(30, 'UP'); P.press(); g.run(80); P.wait(900, skip=False)
        if abs(P.pos()[1] - y) > far: return True
    raise Stuck('the step at %d,%d stays' % (x, z))
def ladder(x, z, h):                        # a ladder that leads to another room
    r = P.room()
    for k in range(5):
        P.go(x, z, near=14, tries=3); P.turn(h, 0x200); g.run(20, 'UP'); P.press(); g.run(40)
        if P.busy(): break
    until(lambda: P.room() != r and not P.busy(), 160, 10, 'UP'); g.run(60)
def sewer():                                # to the ladder; the way out opens once the fire above has burnt down
    hop(12600, 6990, -0x8000); P.go(10849, 6810, near=20); until(lambda: 'e80' in P.flags(), 60, 100); g.run(60); ladder(10849, 6800, 0); mark('r22')
def square():                               # past the officer to Apple Inn
    P.go(9500, 7300, near=60); P.go(9150, 7300, near=60); until(lambda: 'e81' in P.flags(), 60, 20)
    P.go(8500, 7420, near=60); until(lambda: P.zone(kind=3, id=29)['on'], 60, 20)
    for k in range(10):
        z = P.zone(kind=3, id=29); P.go(8500, 7420, near=60); P.face(z['x'], z['z']); g.run(20, 'UP'); P.press(); g.run(30)
        if 'e29' in P.flags(): break
        g.run(100)
    until(lambda: P.state()[0] == 2 and not P.busy(), 600); g.run(30); mark('after22')
def bridge():                               # up the steps beside the truck, over the footbridge, down to the main street
    P.door(24); g.run(60); mark('r24'); P.go(13600, 1600, near=40); P.turn(0x4000); until(lambda: P.state()[0] != 2, 200, 5, 'UP')
    until(lambda: P.state()[0] == 2 and not P.busy(), 600); P.door(25); g.run(60); mark('r25')
def charge():                               # the detonator's two parts, joined and used at the charge
    P.fine.add(25); fetch(10107); fetch(10106); P.go(13700, 2100, near=80)
    for k in range(4):
        if has(10108): break
        P.use(10106, 1, next(i for i, t in enumerate(P.slots()) if t and t[1] == 10107)); g.run(60)
    print('joined', P.slots()); mark('deton'); z = next(z for z in P.zones() if z['kind'] == 4)
    for k in range(4):
        q = P.reach(z, 220) or (13980, 3530); P.go(*q, near=40); P.face(z['x'], z['z']); g.run(20, 'UP'); P.use(10108, wait=10); g.run(30)
        if 'e32' in P.flags() or not has(10108): break
    mark('blast')
def go_all(start=0):
    for f in (bar, up, hatch, roof, gap, lift, street, alley, tanker, water, sewer, square, bridge, charge)[start:]: f()
