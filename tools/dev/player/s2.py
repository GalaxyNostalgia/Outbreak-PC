# Scenario 2 ("below freezing point") from its start to its end, by the pad; needs s1.py's helpers (exec both).
def begin():
    until(lambda: 'e32' in P.flags(), 200, 20); P.wait(); P.door(2); g.run(60); mark('r2')
def monica():                               # onto the crates (the scene with Monica), down again, up the stairs and into the air duct
    for k in range(6):                      # (a partner in the way: it may take him back through the opening)
        if P.room() == 1: P.door(2)
        g.run(240)
        try:
            if P.hop(4680, 9000, 0x8000, 1) and P.room() == 2: break
        except Stuck: pass
    P.go(4400, 8780, near=60); g.run(60); P.wait(); mark('r2c')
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
        up = [t for t in f if t['act'][0] in (1, 2, 3) and t['act'][1] not in (35, 36) and P.clear(P.pos(), t['pos'])]
        if not up:
            if all(t['act'][0] == 1 and t['act'][1] == 35 for t in f): break
            g.run(30); continue
        k = P.rounds(); P.shoot(up[0], n=1, r=r); most -= k - P.rounds()
    return not P.foes(r)
def memo(z, pages=6):                       # reads what lies there, once nobody disturbs
    for k in range(8):
        calm(500); touch(z)
        if P.held(): P.shake(); continue
        g.tap('LEFT', 4, 14); g.tap('CIRCLE', 4, 100)
        for i in range(pages):
            if P.held(): break
            g.tap('RIGHT', 4, 60)
        else: return
        P.shake(); P.wait()
def heal(below=1500):                       # with what we have, else with what lies in the room
    for id in (309, 301, 300, 302):
        if P.hp() >= below: return
        if not has(id):
            if not any(t['id'] == id and t['owner'] == 0 and t['flags'] & 1 and abs(t['pos'][1] - P.pos()[1]) < 200 for t in P.items()) or all(P.slots()) and P.slots()[0][1] != 13503: continue     # (with full pockets it takes the wrench's place)
            try: fetch(id, 1)
            except Stuck: continue
        P.use(id)
def arm():                                  # takes a loaded gun in hand; how many rounds it has
    b = g.addr('D_003967D0')
    if P.rounds(P.gun()) > 0: P.equip(); return P.rounds()
    for t in P.slots():
        if t and t[1] in (0, 1, 2, 3, 4) and P.rounds(t[0]) > 0: P.equip(t[1]); return P.rounds()
    return 0
def calm(r=500, n=40):                      # until nobody on his feet is near: shoots, or keeps away while the partners do it
    for i in range(n):
        if P.held(): P.shake()
        up = [t for t in P.foes(r) if not (t['act'][0] == 1 and t['act'][1] in (35, 36))]
        if not up: return True
        if arm() > 0: fend(r, 3, 6)
        else: away(); g.run(60)
def mate(k): return P.me + k * 0x10E0       # partner k's character
def owns(k, id):                            # his slot with item id
    ix = g.rd(mate(k) + 0xc84, '9B'); ix = ix[:4] + ix[5:]     # (the fifth is his own item; then the backpack's)
    b = g.addr('D_003967D0')
    return next((n for n, i in enumerate(ix) if i and g.rd(b + i * 60 + 6, 'H') == id), None)
def ask(id, tries=6, give=None):            # asks the partner who has item id for it, and takes it from him (full pockets: for our item give)
    for t in range(tries):
        k = next((k for k in (1, 2, 3) if g.rd(mate(k), 'b') and owns(k, id) is not None), None)
        if k is None: raise Stuck('no one has %d' % id)
        for i in range(12):
            p = g.rd(mate(k) + 0x38, '3f')
            if math.hypot(p[0] - P.pos()[0], p[2] - P.pos()[2]) < 130: break
            try: P.go(p[0], p[2], near=95)
            except Stuck: g.run(60)
        here = [j for j in (1, 2, 3) if g.rd(mate(j), 'b') and g.rd(mate(j) + 0x1e2, 'H') == P.room()]; n = owns(k, id)
        if k not in here: g.run(120); continue
        while not P.menu(): P.wait(200); g.tap('START', 4, 50)
        for i in range(len(here) - here.index(k)): g.tap('LEFT', 4, 20); i and g.tap('LEFT', 4, 20)      # (to the last partner's page first)
        g.shot('/tmp/w/ask.png') if g.drawing else None
        if n & 1: g.tap('RIGHT', 4, 20)
        for i in range(n >> 1): g.tap('DOWN', 4, 20)
        g.tap('CIRCLE', 4, 20); g.tap('CIRCLE', 4, 20)
        for i in range(30):
            g.run(20); p = g.rd(mate(k) + 0x38, '3f'); d = math.hypot(p[0] - P.pos()[0], p[2] - P.pos()[2])
            if i < 6 or d > 120: continue
            P.face(p[0], p[2], 0x600); g.tap('CIRCLE', 4, 40)
            if P.menu():
                s = next((n for n, t in enumerate(P.slots()) if t and t[1] == give), 0)
                if s & 1: g.tap('RIGHT', 4, 14)
                if s & 2: g.tap('DOWN', 4, 14)
                g.tap('CIRCLE', 4, 60)
            if has(id): P.wait(); return
        for i in range(4): P.menu() and g.tap('CROSS', 4, 30)
    raise Stuck('he keeps %d' % id)
def mix(a, b):                              # puts two items together
    for k in range(4):
        P.use(a, 1, next(k for k, t in enumerate(P.slots()) if t and t[1] == b))
        if not (has(a) and has(b)): return
        calm(400)
    raise Stuck('they do not mix')
def load(a, b):                             # rounds a into gun b, both in our slots (a's list begins with putting together)
    n = [P.rounds(t[0]) for t in P.slots() if t]
    P.use(a, 0, next(k for k, t in enumerate(P.slots()) if t and t[1] == b))
    if n == [P.rounds(t[0]) for t in P.slots() if t]: raise Stuck('it does not load')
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
def panels():
    P.door(13); P.door(9); fend(800); useat(13503, place(13503, 3300, 2110)); fend(500); useat(13503, place(13503, 2950, 2498)); g.run(120); P.wait(); fetch(13507); fend(500)
    useat(13507); g.run(120); P.wait()
    calm(700); heal()
    mark('valve1')
def store():                                # down the shaft: the number on room 3's desk, the chemical in room 8's locker
    calm(1200); heal(); shaft('DOWN')
    for k in range(20):                     # out by the door at the bottom, which a partner may have opened
        if P.pos()[0] < 2650: break
        P.turn(-0x4000, 0x100); g.run(30, 'UP')
        if 'e33' not in P.flags(): P.press(); g.run(150)
    mark('r3o'); heal(); calm(700)
    memo(next(z for z in P.zones() if z['kind'] == 5 and z['p'][0] == 5)); P.menu() and g.tap('CROSS', 4, 60); P.wait(); mark('memo')
    w = g.rd(g.addr('D_0048AC10'), 'I'); num = g.bytes(g.addr('D_006D6570') + 4 * (2 if w >> 30 & 1 else w >> 29 & 1), 4)     # (what the memo says)
    heal(1900); P.door(6); P.door(8); fend(900, 3)
    if any(t['id'] == 1 and t['owner'] == 0 for t in P.items()): fetch(1, 2)
    calm(900)
    for k in range(5):
        touch(next(z for z in P.zones() if z['kind'] == 3 and z['p'][0] == 0)); g.run(60); g.tap('LEFT', 4, 14); g.tap('CIRCLE', 4, 60); dial(num); g.run(360); P.wait()
        if 'e16' in P.flags(): break
        calm(500)
    P.fine[8] = 15; P.take(13501, at=(4445, 3965)); mark('vp017')
def vjolt():                                # Alyssa has the other one (or it lies in room 5's inner part)
    calm(500); P.door(6); P.door(3); mark('r3v'); calm(700); heal(2200); P.door(4); P.door(5); calm(700)
    P.go(3300, 4020, near=30); P.turn(0, 0x100); g.run(20, 'UP'); P.press(); g.run(60); g.run(30, 'UP'); P.wait(); g.run(120)
    if any(t['id'] == 13500 and t['owner'] == 0 for t in P.items()): fetch(13500)
    P.go(3300, 4180, near=20); P.turn(-0x8000, 0x100); g.run(20, 'UP'); P.press(); g.run(60); g.run(40, 'UP'); P.wait()
    if not has(13500): ask(13500)
    mix(13501, 13500); mark('vjolt')
def hall():                                 # the plant's roots; up the three ladders
    P.door(4); P.door(26); g.run(100); P.go(1850, 4760, near=50); P.face(1899, 4927); P.use(13502); g.run(500)
    climb(1860, 4800, -0x4000); useat(13507); g.run(300); P.wait(); z = next(z for z in P.zones() if z['kind'] == 3 and z['p'][0] == 5); touch(z); g.run(20); g.tap('LEFT', 4, 14); g.tap('CIRCLE', 4, 60); P.wait(); g.run(200)
    climb(1860, 4599, -0x4000); P.door(22); fetch(300); P.use(300); P.door(26); climb(1860, 4800, -0x4000); mark('l12')
def parts(fs, tries=6, least=900):          # one part after another; one that fails, or ends with little health, is tried again from where it began, a little later
    for f in fs:
        print(f.__name__); n = 'at_' + f.__name__; g.snap(n); best = None; low = min(least, P.hp() - 1)
        for k in range(tries):
            try:
                f(); h = P.hp()
                if best is None or h > best: best = h; g.snap('best')
                if h >= low: break
                print('  ', f.__name__, 'try', k, 'health', h)
            except Exception as e:
                if type(e).__name__ not in ('Stuck', 'Dead', 'StopIteration', 'ValueError'): raise
                print('  ', f.__name__, 'try', k, repr(e)[:120])
            if k < tries - 1: g.back(n); g.run(23 * (k + 1))
        else:
            if best is None: raise Stuck('%s: no way through' % f.__name__)
            g.back('best')
def go2(start=0, end=None): parts((begin, monica, wrench, panels, store, vjolt, hall, card, register, cocoon, burner, thaw, turn, ride, train)[start:end])
def away(far=450):                          # to the reachable place furthest from who is near
    F = [t['pos'] for t in P.foes(900)]
    if not F: return
    N = P.flood(); p = P.pos(); near = lambda q: min(math.hypot(q[0] - f[0], q[2] - f[2]) for f in F)
    C = sorted((n for n in N if math.hypot(n[0] - p[0], n[2] - p[2]) < 900), key=lambda n: -min(near(n), far) + .15 * math.hypot(n[0] - p[0], n[2] - p[2]))
    for q in C[:3]:
        try: P.go(q[0], q[2], near=50, tries=2); return
        except Stuck: continue
def fend(r=700, most=20, n=60):             # shoots from a distance, backing off
    arm()
    for i in range(n):
        if P.held(): P.shake()
        f = P.foes(r)
        if not f or most <= 0 or P.rounds() <= 0 and arm() <= 0: break
        up = [t for t in f if not (t['act'][0] == 1 and t['act'][1] in (35, 36)) and P.clear(P.pos(), t['pos'])]     # (not at one behind a wall or a window)
        if not up: break
        p = P.pos(); d = math.hypot(up[0]['pos'][0] - p[0], up[0]['pos'][2] - p[2])
        if d < 190 and i % 4 != 3: away(); continue
        if up[0]['act'][0] not in (1, 2, 3): g.run(15); continue
        k = P.rounds(); P.shoot(up[0], n=1, r=r); most -= k - P.rounds()
    return not P.foes(r)
def give(id, n=20):                         # holds it out until a partner takes it
    k = next((k for k in (1, 2, 3) if g.rd(mate(k), 'b') and g.rd(mate(k) + 0x1e2, 'H') == P.room() and not all(g.rd(mate(k) + 0xc84, '4B'))), None)
    if k is None: return False
    p = g.rd(mate(k) + 0x38, '3f')
    try: P.go(p[0], p[2], near=100, tries=2)
    except Stuck: return False
    s = next(i for i, t in enumerate(P.slots()) if t and t[1] == id)
    for i in range(6):
        if P.menu(): break
        P.wait(200); g.tap('START', 4, 50)
    if s & 1: g.tap('RIGHT', 4, 14)
    if s & 2: g.tap('DOWN', 4, 14)
    g.tap('CIRCLE', 4, 20); g.tap('DOWN', 4, 14); g.tap('DOWN', 4, 14); g.tap('CIRCLE', 4, 30)
    for i in range(n):
        if not has(id) or P.held(): break
        g.run(40)
    for i in range(6): P.menu() and g.tap('CROSS', 4, 24)
    P.wait(); return not has(id)
def moth(room, n=60):                       # room 24's moth fills the passage at times: waits, on the far side of the tank, until it leaves the way to a door free
    for i in range(n):
        try: P.front(P.zone(room=room)); return
        except Stuck: g.run(30)
def ammo():                                 # the handgun (a partner may have it) and rounds for it, as far as there are any
    if not has(1) and not all(P.slots()):
        try: ask(1, 1)
        except Stuck as e: print('  ', e)
    if not has(250) and any(t['id'] == 250 and t['owner'] == 0 for t in P.items()) and not all(P.slots()):
        try: fetch(250, 2)
        except Stuck: pass
    if has(1) and has(250):
        try: load(250, 1); P.equip(1)
        except Stuck: pass
def card():                                 # past the two tanks to the turntable: the card and its key
    P.door(25); ammo(); P.door(24); moth(23); P.door(23); fend(900, 12)
    for id in (13505, 13506):
        if all(P.slots()): give(next((t[1] for t in P.slots() if t and t[1] in (13507, 301, 300)), 250)) if not (P.slots()[0][1] == 13507) else None
        fetch(id)
    if not (has(13505) and has(13506)): fetch(13505); fetch(13506)
    fend(700, 10); ammo()
def back26():
    for r in (24, 25, 26): P.door(r)
def crawl(room):                            # through a hole in the wall into the room behind it
    z = P.zone(room=room); w = struct.unpack('<3f', struct.pack('<3I', *[v & 0xFFFFFFFF for v in z['p'][3:6]])); h = z['p'][6] + 0x8000; r = P.room()
    for k in range(10):
        if P.held(): P.shake()
        try: P.go(w[0], w[2], near=24, tries=2)
        except Stuck: pass
        P.turn(h, 0x200); g.run(20, 'UP'); P.press(); g.run(40)
        if P.act()[1] == 66: until(lambda: P.room() != r, 100, 20, 'UP'); P.wait(); g.run(60)
        if P.room() == room: return
        P.wait(200); g.run(60 * k)          # (a partner may be on the way through)
    raise Stuck('no way through the hole to %d' % room)
def read(flag, **kw):                       # a note on the floor, by its number
    touch(next(z for z in P.zones() if z['kind'] == 5 and z['p'][4] >> 16 & 0xffff == flag)); g.tap('LEFT', 4, 14); g.tap('CIRCLE', 4, 120)
    until(lambda: not P.menu(), 10, 60, *[]); [P.menu() and g.tap('START', 4, 60) for i in range(3)]; P.wait()
    if not g.rd(g.addr('D_0048AE10') + flag // 8, 'B') >> flag % 8 & 1: raise Stuck('the note %d is not read' % flag)
def register():                             # down a level, past room 22's zombie and through the holes of 21 (the note: GUEST) and 19 to the terminal of room 20
    back26(); climb(1840, 4800, -0x4000, 'DOWN'); arm(); P.door(22); fend(900, 30)
    if P.rounds() < 8: ammo()
    crawl(21); P.go(700, 4000, near=120); fend(1200, 20); P.fine.clear(); P.go(505, 3850, near=60, fear=0); fend(900, 20); read(2)
    if all(P.slots()):
        ammo(); all(P.slots()) and give(next(t[1] for t in P.slots() if t[1] not in (1, 13505, 13506)))
    crawl(19); fetch(301); P.use(301); z = next(z for z in P.zones() if z['kind'] == 3 and z['p'][0] == 2); touch(z); P.yes()
    until(lambda: min(n[2] for n in P.flood()) < 2400, 60, 20); P.fine.clear(); useat(13505); P.wait(); P.door(20)
    fetch(300); P.use(300); ammo(); touch(next(z for z in P.zones() if z['kind'] == 3 and z['p'][0] == 9)); P.yes(); P.wait(); g.run(60)
def swap(id, back):                         # with full pockets: takes a herb in the place of what is in the first one, uses it, and takes that back
    fetch(id); P.use(id); P.wait()
    if not has(back): fetch(back)
def free():                                 # out of the cocoon
    for i in range(500):
        if P.act()[1] not in (215, 216, 217): break
        g.run(2, ('CIRCLE', 'CROSS', 'SQUARE', 'LEFT', 'RIGHT')[i % 5]); g.run(2)
    P.wait()
def up():                                   # from the nest back to the tanks
    P.door(19); crawl(21); crawl(22); P.door(26); climb(1860, 4800, -0x4000); P.door(25); P.door(24)
def cocoon():                               # on the way back the moth catches him: in its nest again, he struggles free
    up()
    if P.room() == 20: free(); print('free', g.vb, P.hp()); swap(301, 13506) if P.hp() < 1500 else None; up()
def burner():                               # the card opens the inner gate; the panel beside the store room takes the finger now; first aid, and the burner in the card's place
    moth(27); P.door(27); useat(13505); until(lambda: max(n[2] for n in P.flood()) > 4300, 40, 30); P.fine.clear()
    touch(next(q for q in P.zones() if q['kind'] == 3 and q['p'][0] == 22)); P.yes(); g.run(60); P.wait(); g.run(60); P.door(30)
    arm(); fend(700, 13, 20)
    if P.slots()[0] and P.slots()[0][1] == 1: swap(309, 1)
    elif P.hp() < 1500: swap(309, P.slots()[0][1])
    fetch(13508)
def thaw():                                 # the frozen controls of room 28; a minute later everything is thawed
    P.door(27); P.door(28); useat(13508); P.wait()
    for id in (13508, 13505): all(P.slots()) and has(id) and give(id)
    if not all(P.slots()): fetch(309)
    elif P.slots()[0][1] == 13506 and P.hp() < 1500: swap(309, 13506)
    if P.hp() < 1500 and has(309): P.use(309)
    ammo()
def turn():                                 # the turntable's key, once event 19 has come
    P.door(27); P.door(24); moth(23); P.door(23); ammo(); arm(); fend(1100, 20, 30)
    until(lambda: 'e19' in P.flags() or P.held() or P.foes(350), 300, 20)
    for i in range(20):
        if 'e19' in P.flags(): break
        fend(700, 6, 8) if arm() > 0 else away(); g.run(60)
    useat(13506)
    if 'e20' not in P.flags(): raise Stuck('the turntable does not turn')
def ride():                                 # three minutes until it is up, with a hunter about
    for i in range(900):
        if P.room() == 18: break
        if P.state()[0] != 2: g.run(30); continue
        if P.held(): P.shake(); continue
        if P.hp() < 1000 and has(309): P.use(309)
        f = P.foes(500)
        if f and arm() > 0: fend(500, 4, 5)
        elif f: away(700); g.run(10)
        else: g.run(20)
    until(lambda: P.room() == 32 and P.state()[0] == 2 and boss(), 400, 30); g.run(60); P.wait()
def boss(kind=0x1d): return next((t for t in P.things() if t['kind'] == kind and t['hp'] > 0), None)
def pull():
    P.go(3668, 1188, near=24, tries=3, limit=1500, fear=200); P.face(3724, 1159); P.press(); g.run(40); P.yes()
def dodge(b):                               # past him to the yard's other end, on the side where there is more room (he is slow, his arm long)
    p = P.pos(); q = b['pos']; z = 640 if q[2] > 800 else 960
    way = [(q[0], z), (2850, z), (2850, 800)] if p[0] < q[0] else [(q[0], z), (1500, z)]
    for x, zz in ([(2850, 960 if z > 800 else 700)] if p[0] > 2950 else []) + way:
        if P.held(): P.shake()
        try: P.go(x, zz, near=70, tries=1, limit=260, fear=0)
        except Stuck: pass
def train(n=9):                             # room 32: one pull of the lever sends the locomotive (2000 of Birkin's 4800), the next brings it back; then it rests two minutes
    out = False
    for i in range(3000):
        b = boss()
        if b is None or P.state()[0] != 2: print('over', g.vb, P.state(), P.hp()); break
        if P.held(): P.shake(); continue
        p = P.pos(); d = math.hypot(b['pos'][0] - p[0], b['pos'][2] - p[2]); on = 1300 < b['pos'][0] < 2450 and abs(b['pos'][2] - 880) < 110
        ready = any(z['kind'] == 3 and z['p'][0] == 112 and z['on'] for z in P.zones())
        if P.hp() < 1000 and has(309) and d > 300: P.use(309); continue
        if ready and d > 500 and (out or on and b['act'][0] in (1, 2, 5)) and math.hypot(b['pos'][0] - 3668, b['pos'][2] - 1188) > 600:
            try: pull()
            except Stuck: continue
            if any(z['kind'] == 3 and z['p'][0] == 112 and z['on'] for z in P.zones()): continue
            out = not out; print('pull', g.vb, P.hp(), 'out' if out else 'back', b['hp'], [int(v) for v in b['pos']]); g.run(200); continue
        it = next((t for t in P.items() if t['owner'] == 0 and t['id'] == 309 and math.hypot(t['pos'][0] - b['pos'][0], t['pos'][2] - b['pos'][2]) > 450), None)
        if it and not all(P.slots()) and d > 500:
            try: P.take(i=it['i'], tries=1); continue
            except Stuck: pass
        if P.hp() < 1000 and has(309) and d > 250: P.use(309); continue
        if d < 480 or p[0] > 2950 and b['pos'][0] > 2250 and not (ready and out): dodge(b)
        elif ready and (out or p[0] > b['pos'][0]):
            try: P.go(3635, 1196, near=60, tries=1, limit=300, fear=400)
            except Stuck: g.run(10)
        else: g.run(10)
    until(lambda: P.state()[0] == 13, 100, 60)
