# s3.py: scenario 3 (the hive) played from its start to its end, as a player would (after s1.py and s2.py: their helpers)
def zone3(n): return next(z for z in P.zones() if z['kind'] == 3 and z['p'][0] == n)
def look7(n):                               # opens or searches cupboard, drawer n
    touch(next(z for z in P.zones() if z['kind'] == 7 and z['p'][0] == n)); g.run(60); P.wait(); g.run(20)
def ward():                                 # out of the room (somebody comes in first); in the next one the locker with the handgun: and the leech man comes out of the vent
    P.menu() and g.tap('START', 4, 60); P.wait(); P.go(6605, 2525, near=30); until(lambda: 'e3' in P.flags() and P.state()[0] == 2, 300, 20); P.wait(); P.door(9); P.door(10)
    look7(2); P.take(i=57); look7(1); P.take(i=2); until(lambda: 's25' in P.flags(), 60, 10)
    for k in range(5):
        if P.held(): P.shake()
        try: P.go(6700, 2951, near=60, fear=0, tries=3, limit=600); P.door(9); break
        except Stuck: g.run(20)
def doctor():                               # room 11: event 7, the lift has power
    P.door(11); P.go(5830, 2030, near=40); P.turn(0); until(lambda: 'e7' in P.flags(), 30, 10, 'UP'); g.run(60); until(lambda: P.state()[0] == 2, 400, 20); P.wait()
FLOORS = (30, 25, 6, 22, 9, 34)             # the lift's stops: B2F B1F 1F 2F 3F and the roof
def lift(room):                             # calls the lift, walks in while its doors are open, picks the floor
    here = P.room()
    for k in range(8):
        if P.held(): P.shake()
        if any(t['kind'] == 1 for t in P.foes(900)): hold(600, 60, 14)
        z = zone3(50); P.fine.clear()
        try: P.go(*(P.reach(z, 70) or P.front(z)), near=16)
        except Stuck: g.run(60); continue
        if not any(j[0] == 5 and j[1] == 2 for j in P.jobs()):
            P.face(z['x'], z['z']); g.run(20, 'UP'); P.press()
        until(lambda: any(j[0] == 5 and j[1] == 2 for j in P.jobs()) or P.held() or P.act()[0] == 3 or not any(j[0] in (1, 5) for j in P.jobs()), 400, 4); y = next(q for q in P.zones() if q['kind'] == 1 and q['p'][0] == 0); P.face(y['x'], y['z'], 0x200, 60)
        until(lambda: any(j[0] == 6 for j in P.jobs()), 20, 6, 'UP')
        if not any(j[0] == 6 for j in P.jobs()): P.wait(200); continue
        until(lambda: any(j[0] == 6 and j[1] == 3 for j in P.jobs()), 60, 4); w = g.rd(g.addr('D_0048AC10'), 'I')
        l = [r for i, r in enumerate(FLOORS) if w >> 16 + i & 1 and r != here]
        for i in range(l.index(room)): g.tap('RIGHT', 4, 12)
        g.tap('CIRCLE', 4, 60); until(lambda: P.room() == room and P.state()[0] == 2 and not P.busy(), 200, 10)
        if P.room() == room: g.run(60); P.wait(); return
    raise Stuck('the lift does not go to %d' % room)
def guns(id=0):                             # rounds into the handgun, if both are there
    if has(id) and has(250) and P.rounds(next(t[0] for t in P.slots() if t and t[1] == id)) < 15:
        try: P.equip(id); load(250, id)
        except Stuck: pass
def hold(r=520, n=80, most=40):             # stays where we are and shoots who comes, as they come
    for i in range(n):
        if P.held(): P.shake()
        f = [t for t in P.foes(1100) if t['kind'] != 0x1b]
        if not f or arm() <= 0: break
        near = [t for t in f if math.hypot(t['pos'][0] - P.pos()[0], t['pos'][2] - P.pos()[2]) < r and P.clear(P.pos(), t['pos']) and t['act'][0] in (1, 2, 3)]
        if near: k = P.rounds(); P.shoot(near[0], n=1, r=r); most -= k - P.rounds()
        else: g.run(20)
        if most <= 0: break
    return not [t for t in P.foes(700) if t['kind'] != 0x1b]
def step(ok, tries=6):                      # over the edge for which ok(hop) holds
    for k in range(tries):
        P.fine.clear(); k and P.fine.add(P.room()); y = P.pos()[1]
        h = [h for h in P.hops() if ok(h)]; P.fine.clear()
        if h and P.hop(*h[0][1:4]) and abs(P.pos()[1] - y) > 30: return
        g.run(20)
    raise Stuck('no such edge')
def pit(back=False):                        # room 29: between the stairs' foot and the place below the platform, through the water
    a, b = (5800, 5040) if not back else (5040, 5850)
    if not back: P.go(7060, 5700, near=40)
    else: P.go(7225, 5100, near=40, fear=0)
    step(lambda h: h[3] == 0x4000); P.go(7400, b, near=50, fear=0); step(lambda h: h[3] == 0xC000 and abs(h[2] - b) < 200)
def key1():                                 # from the lift down the stairs to the first floor: the level 1 card key
    P.room() == 11 and P.door(9); lift(22); P.door(2); P.door(14); P.door(12); clear(900, 7); fetch(12805); P.door(14); P.door(2); P.door(22); g.run(60)
def bag():                                  # sets a bag of blood down where we stand
    for i in range(5):
        P.use(12801); g.run(30); P.wait()
        if not has(12801): return
        g.run(30)
    raise Stuck('the bag stays')
def blood():                                # room 16: a loaded handgun, a bag of blood
    P.door(16); look7(2)
    if not has(0): fetch(0)
    fetch(12801); P.door(22)
def down(): lift(25); P.door(26)
def leeches(num):                           # room 26: they leave the panel for the blood; then the number for the lift
    P.room() == 22 and down(); P.go(6990, 1890, near=60); bag(); P.go(6860, 1720, near=40, fear=0); until(lambda: 'e54' in P.flags(), 200, 20)
    lock(num)
def lock(num):
    for k in range(5):
        touch(next(z for z in P.zones() if z['kind'] == 3 and z['p'][0] == 22)); g.run(60); g.tap('LEFT', 4, 14); g.tap('CIRCLE', 4, 60); dial(num); g.run(200); P.wait()
        if 'e49' in P.flags(): return
    raise Stuck('the lock stays shut')
def codes(): return [tuple(g.bytes(g.addr('D_006D4F40') + 4 * i, 4)) for i in ((2 if g.rd(g.addr('D_0048AC10'), 'I') >> 30 & 1 else g.rd(g.addr('D_0048AC10'), 'I') >> 29 & 1), 3)]   # (what the notes say)
def chain():                                # B1F: the card opens room 28; behind it, down in the water, the key to the chain
    fetch(309); P.door(25); clear(1200, 4); useat(12805); g.run(30); P.wait(); clear(900, 9); P.door(28); hold(520, 80); P.door(29); arm(); pit(); hold(500, 30, 8)
    if all(P.slots()) and P.slots()[0][1] != 112: P.use(309) if P.hp() < 1500 else None
    fetch(12807)
def chain2(): pit(True); P.door(28); arm(); hold(500, 40); P.door(25)
def lure():                                 # B2F: room 31's bag of blood into the lab of room 32; out again, and high for the temperature once he is in there
    P.door(31); clear(700, 5); look7(0)
    if all(P.slots()) and has(309): P.use(309)
    fetch(12801); P.door(32); P.inner(1); P.go(5800, 2800, near=70); bag(); P.inner(1)
    up = lambda: (g.rd(g.addr('D_0048AC10') + 4, 'I') >> 6 & 3) == 1       # (he is inside, nobody else)
    until(up, 400, 20); print('in', g.vb, up())
    for k in range(6):
        touch(next(z for z in P.zones() if z['kind'] == 3 and z['p'][0] == 23)); g.run(60); g.tap('LEFT', 4, 14); g.tap('LEFT', 4, 14); g.tap('CIRCLE', 4, 60); P.wait()
        if 'e8' in P.flags(): return
        g.run(100)
    raise Stuck('it does not get hot')
def key2():                                 # a minute later it is cool again: the card at the dead doctor's feet
    until(lambda: 'e32' in P.flags(), 400, 20); g.run(60); P.inner(1); fetch(12806); P.inner(1)
def key3(): P.door(31); P.door(30); clear(900, 6); useat(12806); g.run(30); P.wait(); P.door(33)
def boat():                                 # the chain off the boat; rounds for the handgun; and away
    useat(12807); P.wait()
    for id, out in ((309, 12805), (250, 12805), (300, 12806)):
        try: trade(id, out) if all(P.slots()) else fetch(id)
        except (Stuck, StopIteration) as e: print('  ', id, repr(e)[:60])
        id == 250 and guns(0)
    for k in range(6):
        touch(next(z for z in P.zones() if z['kind'] == 3 and z['p'][0] == 26)); g.run(60); g.tap('LEFT', 4, 14); g.tap('CIRCLE', 4, 60)
        if until(lambda: 'e11' in P.flags(), 10, 20): break
        g.shot('/tmp/w/boat.png') if g.drawing else None; P.wait(); g.run(60)
    until(lambda: P.state()[0] == 2 and P.pos()[2] > 10000, 400, 20); g.run(30)
def leech(): return next((t for t in P.things() if t['kind'] == 0x13), None)
def follow(to, most=300):                   # keeps ahead of the leech until it is at to
    for i in range(most):
        t = leech()
        if not t or t['pos'][2] <= to or t['hp'] <= 0: return
        p = P.pos()
        if P.held(): P.shake(); continue
        if P.hp() < 900: P.use(309) if has(309) else P.use(300) if has(300) else None
        if t['pos'][2] - p[2] < 620:
            try: P.go(5800, max(t['pos'][2] - 950, 3900), near=60, fear=0, limit=240, tries=1)
            except Stuck: pass
        else: g.run(10)
def crossed(z):                             # the same in third person: the crosshair on it
    hang = lambda: next((t for t in P.things() if t['kind'] == 0x3a and abs(t['pos'][2] - z) < 9 and t['act'][0] == 1), None)
    for k in range(6):
        t = hang()
        if not t: return True
        n = g.rd(t['a'] + 0x1e0, 'B'); q = g.rd(g.rd(t['a'] + 0x1dc, 'I'), '3f') if n else t['pos']
        def on(m, *b):
            for i in range(m):
                c = g.rd(g.addr('camera3_state') + 64, '3f'); d = [q[j] - c[j] for j in range(3)]
                P.look3(math.atan2(d[0], d[2]), math.atan2(d[1], math.hypot(d[0], d[2]))); g.run(2, 'R1', *b)
        P.face(5797, z, 0x200); on(24); on(2, 'CIRCLE'); on(13)
        if P.held(): P.shake()
    return not hang()
def upshot(z, b='UP'):                      # aims up at what hangs at z, and fires
    if P.third: return crossed(z)
    for k in range(4):
        P.face(5797, z, 0x200)
        for i in range(20):
            g.run(4, 'R1')
            if P.act()[:2] == (2, 1): break
        g.run(24, 'R1', b); g.run(4, 'R1', b, 'CIRCLE'); g.run(26, 'R1', b)
        if not any(t['kind'] == 0x3a and abs(t['pos'][2] - z) < 9 and t['act'][0] == 1 for t in P.things()): return True
        if P.held(): P.shake()
def bosshp(): t = leech(); return max(t['hp'], 0) if t else 0
def best(f, tries=12, enough=lambda: False):     # the best of some tries at f: our health against its
    g.snap('b0'); top = None
    for k in range(tries):
        try: f(); v = P.hp() + 300 * (has(309) + has(300)) - bosshp() * 1.2 if P.hp() > 0 and P.state()[0] == 2 else -9e9
        except Exception as e:
            if type(e).__name__ not in ('Stuck', 'Dead', 'StopIteration', 'ValueError'): raise
            v = -9e9
        if top is None or v > top: top = v; g.snap('b1')
        if bosshp() == 0 and v > -9e9: break
        if k < tries - 1: g.back('b0'); g.run(17 * (k + 1))
    g.back('b1'); print('  best', g.vb, 'health', P.hp(), 'boss', bosshp(), 'rounds', P.rounds(), 'at', int(P.pos()[2]), P.slots())
def pipe(z, b='UP'):                        # it comes below the pipe: we break it
    follow(z + 45); until(lambda: not leech() or -120 < leech()['pos'][2] - z < 45 or P.held(), 40, 5)
    if P.held(): P.shake()
    if b:
        if abs(z - P.pos()[2] - 600) > 45: P.go(5800, z - 600, near=30, fear=0, limit=300, tries=2)     # (from further away the shot goes too low)
        upshot(z, b)
    elif P.third: crossed(z)
    else: P.shoot(next(t for t in P.things() if t['set'] == 59), n=3, r=2000)
    g.run(40)
def rest():                                 # the last of it with the handgun
    for i in range(150):
        t = leech()
        if not t or t['hp'] <= 0 or P.hp() <= 0: break
        if P.held(): P.shake()
        if P.hp() < 900: P.use(309) if has(309) else P.use(300) if has(300) else None
        if P.rounds() <= 0 and has(250): guns(0)
        d = t['pos'][2] - P.pos()[2]
        if d < 520 and P.pos()[2] > 4300: follow(0, 1)
        elif d > 850 and P.rounds() > 0:    # (a bullet goes 1000 far)
            try: P.go(5800, t['pos'][2] - 700, near=60, fear=0, limit=240, tries=1)
            except Stuck: g.run(10)
        elif P.rounds() > 0 and t['act'][1] not in (4, 5) and t['act'][0] in (1, 2): P.shoot(t, n=1, r=2000)
        else: g.run(10)
def boss3():                                # the steam pipes and the tank do most of it
    P.equip(0); best(lambda: follow(9500))
    for z, b in ((8961, 'UP'), (8358, 'UP'), (6778, None), (4850, 'UP')):
        best(lambda: pipe(z, b))
        if bosshp() == 0: return
    best(rest)
def trade(id, out):                         # with full pockets: takes id, giving up the item out
    t = next(t for t in P.items() if t['owner'] == 0 and t['id'] == id); x, y, z = t['pos']; P.fine.clear()
    for q in P.near(x, y, z)[:6]:
        try: P.go(*q, near=20, y=P.level)
        except Stuck: continue
        P.face(x, z); P.press()
        if not until(lambda: P.menu(), 20, 6): continue
        g.run(20); s = next(k for k, v in enumerate(P.slots()) if v and v[1] == out)
        if s & 1: g.tap('RIGHT', 4, 14)
        if s & 2: g.tap('DOWN', 4, 14)
        g.tap('CIRCLE', 4, 40); P.wait()
        if has(id): return True
    raise Stuck('%d not traded for %d' % (id, out))
def heat(): lure()
def go3(start=0, end=None):                 # all of it, from the start of play (boot(False, 2) with a save that has it) to the leech's end
    def leave(): leeches(codes()[0])
    def spray():                            # (a partner may have taken it)
        clear(700, 4)
        if any(t['owner'] == 0 and t['id'] == 309 for t in P.items()): fetch(309); P.use(309)
    def b2(): lift(30); P.door(31); P.door(32)
    parts((ward, doctor, key1, spray, blood, down, leave, chain, chain2, b2, heat, key2, key3, boat, boss3)[start:end])
def out(): P.go(5800, 12200, near=60, fear=0, limit=9000); until(lambda: P.state()[0] != 2, 100, 10, 'UP', 'CROSS')
