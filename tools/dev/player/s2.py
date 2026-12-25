# Scenario 2 ("below freezing point") from its start to its end, by the pad; needs s1.py's helpers (exec both).
def begin():
    until(lambda: 'e32' in P.flags(), 200, 20); P.wait(); P.door(2); g.run(60); mark('r2')
def monica():                               # onto the crates (the scene with Monica), down again, up the stairs and into the air duct
    P.hop(4680, 9000, 0x8000); P.go(4400, 8780, near=60); g.run(60); P.wait(); mark('r2c')
    hop(4020, 7260, 0x8000)
    P.go(3900, 7125, near=16); P.turn(-0x4000, 0x60); until(lambda: P.pos()[0] <= 3857, 60, 3, 'UP'); P.turn(-0x8000, 0x60); until(lambda: P.room() == 17, 200, 10, 'UP'); g.run(60); P.wait(); mark('r17')
    P.go(3850, 5100, near=30); until(lambda: P.pos()[2] < 4990, 60, 5, 'UP'); P.turn(-0x4000, 0x60); g.run(20, 'UP'); P.press(); until(lambda: P.room() != 17, 200, 10, 'UP'); g.run(120); P.wait(); mark('vent')
def shaft(way, x=2640, z=2050, h=0x4000, to=300):  # through the door of the ladders' shaft (the grid sees no way there) to the ladder, then UP or DOWN
    r = P.room(); P.go(x, z, near=14); P.turn(h, 0x100); a = P.pos()
    until(lambda: math.hypot(P.pos()[0] - a[0], P.pos()[2] - a[2]) > to, 45, 10, 'UP')
    for i in range(12):
        P.press(); g.run(40)
        if P.act()[1] in (0x33, 0x34): break
        g.run(8, 'UP')
    until(lambda: P.room() != r and not P.busy(), 200, 10, way); g.run(60)
def touch(z, near=70):                      # stands before a zone and presses CIRCLE
    q = P.reach(z, near) or P.front(z); P.go(*q, near=16); P.face(z['x'], z['z']); g.run(20, 'UP'); P.press(); g.run(50)
def dial(n):                                # the number into a lock with four digits
    for i, d in enumerate(n):
        for k in range(d): g.tap('UP', 3, 8)
        if i < 3: g.tap('RIGHT', 3, 8)
    g.tap('CIRCLE', 4, 30)
def clear(r=700, most=10, n=40):            # shoots who is on their feet (over one that lies or is getting up a shot goes to waste)
    P.equip()
    for i in range(n):
        if P.held(): P.shake()
        f = P.foes(r)
        if not f or most <= 0 or P.rounds() <= 0: break
        up = [t for t in f if t['act'][0] in (1, 2, 3) and t['act'][1] not in (35, 36)]
        if not up:
            if all(t['act'][0] == 1 and t['act'][1] == 35 for t in f): break
            g.run(30); continue
        k = P.rounds(); P.shoot(up[0], n=1, r=r); most -= k - P.rounds()
    return not P.foes(r)
def memo(z, pages=6):                       # reads what lies there
    touch(z); g.tap('LEFT', 4, 14); g.tap('CIRCLE', 4, 100)
    for i in range(pages): g.tap('RIGHT', 4, 60)
def mate(k): return P.me + k * 0x10E0       # partner k's character
def owns(k, id):                            # his slot with item id
    ix = g.rd(mate(k) + 0xc84, '4B'); b = g.addr('D_003967D0')
    return next((n for n, i in enumerate(ix) if i and g.rd(b + i * 60 + 6, 'H') == id), None)
def ask(id, tries=6):                       # asks the partner who has item id for it, and takes it from him
    for t in range(tries):
        k = next((k for k in (1, 2, 3) if g.rd(mate(k), 'b') and owns(k, id) is not None), None)
        if k is None: raise Stuck('no one has %d' % id)
        for i in range(12):
            p = g.rd(mate(k) + 0x38, '3f')
            if math.hypot(p[0] - P.pos()[0], p[2] - P.pos()[2]) < 130: break
            try: P.go(p[0], p[2], near=95)
            except Stuck: g.run(60)
        here = [j for j in (1, 2, 3) if g.rd(mate(j), 'b') and g.rd(mate(j) + 0x1e2, 'H') == P.room()]; n = owns(k, id)
        while not P.menu(): P.wait(200); g.tap('START', 4, 50)
        for i in range(len(here) - here.index(k)): g.tap('LEFT', 4, 20); i and g.tap('LEFT', 4, 20)      # (to the last partner's page first)
        g.shot('/tmp/w/ask.png') if g.drawing else None
        if n & 1: g.tap('RIGHT', 4, 20)
        if n & 2: g.tap('DOWN', 4, 20)
        g.tap('CIRCLE', 4, 20); g.tap('CIRCLE', 4, 20)
        for i in range(30):
            g.run(20); p = g.rd(mate(k) + 0x38, '3f'); d = math.hypot(p[0] - P.pos()[0], p[2] - P.pos()[2])
            if i < 6 or d > 120: continue
            P.face(p[0], p[2], 0x600); g.tap('CIRCLE', 4, 40)
            if P.menu(): g.tap('CIRCLE', 4, 60)
            if has(id): P.wait(); return
        for i in range(4): P.menu() and g.tap('CROSS', 4, 30)
    raise Stuck('he keeps %d' % id)
def mix(a, b):                              # puts two items together
    P.use(a, 1, next(k for k, t in enumerate(P.slots()) if t and t[1] == b))
def climb(x, z, h, way='UP', far=300):      # a ladder within the room
    y = P.pos()[1]
    for k in range(6):
        P.go(x, z, near=16, tries=3); P.turn(h, 0x100); g.run(20, 'UP'); P.press(); g.run(60)
        if P.busy(): break
        g.run(60)
    until(lambda: abs(P.pos()[1] - y) > far and (not P.busy() or P.act()[1] == 0x34), 300, 10, way)
    if P.act()[1] == 0x34: P.press()        # (off at the top)
    P.wait(); g.run(30)
def wrench():                               # room 10's frozen wrench, thawed at the sink of room 15; the two panels of room 9, the handle, the lift's valve
    fetch(13504); P.door(9); P.door(13); P.door(15); P.take(309); useat(13504); fetch(301); mark('wrench')
    P.door(13); P.door(9); useat(13503, place(13503, 3300, 2110)); useat(13503, place(13503, 2950, 2498)); g.run(120); P.wait(); fetch(13507)
    useat(13507); g.run(120); P.wait()
    for id in (309, 301):
        if has(id): P.use(id)
    mark('valve1')
def store():                                # down the shaft: the number on room 3's desk, the chemical in room 8's locker
    shaft('DOWN'); P.go(2830, 2050, near=16); P.turn(-0x4000, 0x100); g.run(20, 'UP'); P.press(); g.run(180); until(lambda: P.pos()[0] < 2640, 40, 10, 'UP')
    g.run(300); P.go(2560, 2050, near=30); g.run(200); clear(900)
    memo(next(z for z in P.zones() if z['kind'] == 5 and z['p'][0] == 5)); P.menu() and g.tap('CROSS', 4, 60); P.wait(); mark('memo')
    w = g.rd(g.addr('D_0048AC10'), 'I'); num = g.bytes(g.addr('D_006D6570') + 4 * (2 if w >> 30 & 1 else w >> 29 & 1), 4)     # (what the memo says)
    P.door(6); P.door(8); clear(700)
    for k in range(5):
        touch(next(z for z in P.zones() if z['kind'] == 3 and z['p'][0] == 0)); g.run(60); g.tap('LEFT', 4, 14); g.tap('CIRCLE', 4, 60); dial(num); g.run(360); P.wait()
        if 'e16' in P.flags(): break
        clear(500)
    P.fine[8] = 15; P.take(13501, at=(4445, 3965)); mark('vp017')
def vjolt():                                # Alyssa has the other one (or it lies in room 5's inner part)
    P.door(6); P.door(3)
    for id in (309, 300):
        try: fetch(id, 1); P.use(id)
        except Stuck: pass
    P.door(4); P.door(5)
    P.go(3300, 4020, near=30); P.turn(0, 0x100); g.run(20, 'UP'); P.press(); g.run(60); g.run(30, 'UP'); P.wait(); g.run(120)
    if any(t['id'] == 13500 for t in P.items()): fetch(13500)
    P.go(3300, 4180, near=20); P.turn(-0x8000, 0x100); g.run(20, 'UP'); P.press(); g.run(60); g.run(40, 'UP'); P.wait()
    if not has(13500): ask(13500)
    mix(13501, 13500); mark('vjolt')
def hall():                                 # the plant's roots; up the three ladders
    P.door(4); P.door(26); g.run(100); P.go(1850, 4760, near=50); P.face(1899, 4927); P.use(13502); g.run(500)
    climb(1860, 4800, -0x4000); useat(13507); g.run(300); P.wait(); z = next(z for z in P.zones() if z['kind'] == 3 and z['p'][0] == 5); touch(z); g.run(20); g.tap('LEFT', 4, 14); g.tap('CIRCLE', 4, 60); P.wait(); g.run(200)
    climb(1860, 4599, -0x4000); P.door(22); fetch(300); P.use(300); P.door(26); climb(1860, 4800, -0x4000); mark('l12')
def go2(start=0):
    for f in (begin, monica, wrench, store, vjolt, hall)[start:]: print(f.__name__); f()
