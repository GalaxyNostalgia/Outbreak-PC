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
FLOORS = (30, 25, 6, 22, 9, 34)             # the lift's stops: B2F B1F 1F 2F 3F and the pier's
def lift(room):                             # calls the lift, walks in while its doors are open, picks the floor
    here = P.room()
    for k in range(8):
        if P.held(): P.shake()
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
    if has(id) and has(250):
        try: load(250, id)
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
