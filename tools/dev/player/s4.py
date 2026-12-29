# s4.py: scenario 4 (hellfire) played from its start to its end, as a player would (after s1.py, s2.py and s3.py: their helpers)
def start4():                               # through the hole beside the door to the boiler room: the fireman and his radio; what he had
    try: fetch(300)                         # (a partner may have taken it)
    except (Stuck, StopIteration): pass
    P.go(8549, 11040, near=24); P.turn(0, 0x100); until(lambda: P.room() == 28, 60, 10, 'UP'); g.run(60); P.wait(); fetch(103)
    touch(next(z for z in P.zones() if z['kind'] == 3 and z['p'][0] == 286)); until(lambda: 'e286' in P.flags(), 60, 10); until(lambda: P.state()[0] == 2, 600, 20); g.run(60); P.wait(); fetch(10206)
def tag():                                  # up the ladder for the other fireman's tag, and down again (once we have left the room it is broken)
    climb(7860, 11654, -0x4000); fetch(10207); climb(7680, 11654, 0x4000, 'DOWN')
def yard():                                 # the courtyard's other door: something with a long tongue comes down behind us
    P.go(8549, 11240, near=24); P.turn(-0x8000, 0x100); until(lambda: P.room() == 27, 60, 10, 'UP'); g.run(40); P.wait(); P.door(29); g.run(40)
def ext():                                  # the extinguisher, in the pipe's place
    P.use(300) if P.hp() < 1700 else None
    fetch(118) if not all(P.slots()) else trade(118, 103)
def by(n): P.door(z=next(z for z in P.zones() if z['kind'] == 0 and z['p'][0] == n)); g.run(40)         # through door n (two may lead to one room)
def down34(): P.fine[34] = 30; P.go(9500, 9600, near=60, y=300)       # down the stairs of the lobby
def under(n):                               # lobby: under the fallen beam from side 51 or 52
    for k in range(5):
        if P.held(): P.shake()
        touch(next(z for z in P.zones() if z['kind'] == 3 and z['p'][0] == n))
        if until(lambda: any(j[0] == 12 for j in P.jobs()), 10, 6):
            until(lambda: not any(j[0] == 12 for j in P.jobs()), 100, 10, 'UP'); P.wait(); return
    raise Stuck('no way under it')
def note(v, pics=(), pages=6):              # reads a note that lies about (v: its number)
    z = next(z for z in P.zones() if z['kind'] == 5 and z['p'][4] >> 16 & 0xffff == v)
    for k in range(4):
        calm(500, 6) if arm() > 0 else None
        touch(z); P.wait(100, False) if P.busy() else None
        g.shot(pics[0]) if pics else None
        g.tap('LEFT', 4, 14); g.tap('CIRCLE', 4, 100)
        if P.menu() or P.state()[0] != 2: break
    for i in range(1, pages):
        if i < len(pics): g.shot(pics[i])
        g.tap('RIGHT', 4, 60)
    for i in range(4): P.menu() and g.tap('START', 4, 60)
    P.wait()
def hand(n): return next(z for z in P.zones() if z['kind'] == 3 and z['p'][0] == n)
def picture(n, ev):                         # the switch at the picture's title plate (spot n; event ev is its place)
    was = 'e%d' % ev in P.flags()
    for k in range(5):
        if P.held(): P.shake()
        touch(hand(n)); g.run(60); g.tap('CIRCLE', 4, 40); g.tap('LEFT', 4, 14); g.tap('CIRCLE', 4, 60); P.wait(); g.run(60)
        if ('e%d' % ev in P.flags()) != was: return
    raise Stuck('the switch does not move')
def door29(n):                              # back to the corridor (room 29) and through its door n
    P.room() != 29 and P.door(29); by(n)
def window(back=False):                     # room 47: through the west window
    for z in (9780, 9800, 9760, 9820, 9850):
        P.go(7640, z, near=16, fear=0, tries=2); P.turn(-0x4000, 0x80); g.run(30, 'UP'); P.press(); g.run(40)
        if P.act()[1] > 11: P.wait(600, False); g.run(20); return
    raise Stuck('the window')
def escape():                               # from the sill down onto the fire escape
    g.run(60)
    for h in (-0x5000, -0x4000, -0x3000):
        P.turn(h, 0x100); g.run(30, 'UP'); P.press(); g.run(50)
        if P.pos()[1] < 1150 or P.act()[1] > 11: break
    P.wait(600, False)
def ledge(way='LEFT', n=1):                 # along the wall; who slips has to pull himself up
    touch(next(z for z in P.zones() if z['kind'] == 7 and z['p'][0] == n and z['p'][3] in (26, 27))); g.run(60)
    for i in range(1500):
        a = P.act()
        if P.hp() <= 0: raise Stuck('he fell')
        if a[0] == 3: g.run(6)
        elif 125 <= a[1] <= 140: g.run(6, 'UP'); g.run(4)
        elif 200 <= a[1] <= 215: g.run(10, way)
        elif a[1] < 12: g.run(20); return
        else: g.run(10)
    raise Stuck('still on the ledge')
def ladder47():                             # the fire escape's ladder, and in on the second floor
    for k in range(6):
        P.go(8350, 8925, near=20, fear=0); P.turn(-0x8000, 0x100); g.run(20, 'UP'); P.press(); g.run(60)
        if P.act()[1] > 11: break
        g.run(100)
    until(lambda: P.pos()[1] < 760 and not P.busy(), 200, 10, 'DOWN'); P.wait(); P.door(41); g.run(40)
def bath(side, id=1):                       # through the bathroom door of a bedroom: side 1 or -1, where we stand (x)
    z = next(z for z in P.zones() if z['kind'] == 2 and z['p'][0] == id); zs = [z['x'] for z in P.zones() if z['kind'] == 2 and z['p'][0] == id]; x = sum(zs) / len(zs)
    for k in range(6):
        P.go(x + side * 78, z['z'], near=26, fear=0); P.turn(-0x4000 * side, 0x200); g.run(14, 'UP'); P.press(); g.run(60); P.wait(200, False)
        if (P.pos()[0] - x) * side < 0: return
        g.run(60)
    raise Stuck('the inner door')
def force(x, z, h, n=14, ok=None):          # breaks a weak door: blows from x, z towards h
    for i in range(n):
        P.go(x, z, near=20, fear=0, tries=2); P.turn(h, 0x200); P.hit(h, 1)
        if ok and ok(): return True
def crate2():                               # over the crate, where the partners do it too (they get in the way)
    for k in range(12):
        pal = [q for q in P.others() if math.hypot(q[0] - 7735, q[2] - 9345) < 110]
        if pal:
            P.go(7980, 9250 if k % 2 else 9450, near=40, fear=0, tries=2); g.run(150); continue
        try: P.go(7735, 9335, near=14, fear=0, tries=2, limit=400)
        except Stuck: pass
        P.turn(0, 0x80); g.run(30, 'UP'); P.press(); g.run(40)
        if P.act()[1] in (59, 20, 60, 71, 19): break
    P.wait(900, False)
    if P.pos()[1] > 600: raise Stuck('not down')
    for k in range(3):
        if P.pos()[1] > 340: P.fine.clear(); step(lambda h: h[0] & 0xF == 8)
    P.door(31); g.run(20)
def crate():                                # room 32: the crate into the hole in the floor, then down over it
    for k in range(4):
        if 'e257' in P.flags(): break
        P.go(7773, 9140, near=20, fear=0, tries=2); P.turn(0, 0x100)
        for i in range(8):
            if 'e257' in P.flags(): break
            g.run(20, 'UP'); P.press(); g.run(20); g.run(60, 'UP'); P.wait(200, False)
    crate2()
def safe(code):                             # room 30: the dial with three numbers
    for k in range(5):
        touch(hand(97)); g.run(60); g.tap('LEFT', 4, 14); g.tap('CIRCLE', 4, 100); at = 0
        for n in code:
            while at != n: g.tap('RIGHT' if (n - at) % 10 <= 5 else 'LEFT', 4, 14); at = (at + (1 if (n - at) % 10 <= 5 else -1)) % 10
            g.tap('CIRCLE', 4, 100)
        g.run(150); P.wait(900, False)
        if 'e494' in P.flags(): return
    raise Stuck('the safe stays shut')
def search(id, ev):                         # a drawer, a locker or a safe searched (a zone of kind 7) until event ev
    for k in range(6):
        P.wait(900, False); z = [z for z in P.zones() if z['kind'] == 7 and z['p'][0] == id and z['on']][0]
        P.fine.clear(); P.flood(); at = P.reach(z)
        P.go(at[0], at[1], near=18, fear=0, tries=2) if at else P.go(z['x'], z['z'], near=60, fear=0, tries=2)
        P.face(z['x'], z['z'], 0x200); P.press(); g.run(60)
        for i in range(40):
            if ev in P.flags(): P.wait(900, False); return
            g.run(10)
    raise Stuck('nothing found in %d' % id)
def board():                                # room 33: sixteen lamps; each turns itself and its neighbours over: all of them lit
    touch(hand(77)); g.run(60); g.shot('/tmp/w/b0.png') if g.drawing else None; g.tap('LEFT', 4, 14); g.tap('CIRCLE', 4, 20)
    b = g.addr('D_00387670'); j = lambda: next((b + i * 0x110 for i in range(10) if g.rd(b + i * 0x110, '8b')[0] and g.rd(b + i * 0x110 + 2, 'B') == 0x11), 0)
    if not until(lambda: g.rd(j() + 4, 'B') == 5, 60): raise Stuck('no board')
    lit = lambda: g.rd(j() + 0xa2, 'H'); start = lit(); turns = [0x13, 0x27, 0x4E, 0x8C, 0x131, 0x272, 0x4E4, 0x8C8, 0x1310, 0x2720, 0x4E40, 0x8C80, 0x3100, 0x7200, 0xE400, 0xC800]
    best = None
    for m in range(65536):
        s = start
        for i in range(16):
            if m >> i & 1: s ^= turns[i]
        if s == 0xFFFF and (best is None or bin(m).count('1') < bin(best).count('1')): best = m
    print('  lamps %04x, to press %04x' % (start, best)); g.shot('/tmp/w/b1.png') if g.drawing else None
    for i in range(16):
        if not best >> i & 1: continue
        for k in range(12):
            x, y = g.rd(j() + 9, '2b')
            if x == i % 4 and y == i // 4: break
            g.tap('RIGHT' if x < i % 4 else 'LEFT' if x > i % 4 else 'DOWN' if y < i // 4 else 'UP', 4, 10)
        g.tap('CIRCLE', 4, 40)
    g.shot('/tmp/w/b2.png') if g.drawing else None
    if not until(lambda: 'e284' in P.flags(), 60): raise Stuck('the board stays dark: %04x' % lit())
def ladder29():                             # the east stairs to the half landing over the second floor, the ladder there to the third
    P.go(9375, 11650, near=40, y=900, fear=0); P.turn(0, 0x200); P.press(); P.climb(); g.run(60)
    if P.room() != 27: raise Stuck('no ladder')
def d51():
    if P.room() == 27:
        z = P.zone(room=51); P.locked(z) and P.unlock(51, 10209); P.door(51)
    g.run(20)
def down29():                               # room 51 or the third floor east down the ladder to the hall
    if P.room() == 51: P.door(27); g.run(20)
    if P.room() == 27:
        P.go(9270, 11680, near=40, y=900, fear=0); P.turn(0, 0x200); P.press(); g.run(60); P.climb('DOWN'); g.run(60)
    if P.room() != 29: raise Stuck('no way down')
def d31(): P.room() == 29 and P.door(31); g.run(20)
def d32(): P.room() == 31 and P.door(32); g.run(20)
def crate3():                               # from below over the crate to the second floor
    for k in range(8):
        P.wait(900, False)
        if P.room() == 41: return
        if P.pos()[1] > 650: P.door(41); g.run(20); continue
        P.fine.clear(); P.flood(); up = [h for h in P.hops() if h[0] & 0xFF in (4, 16)]
        if not up: raise Stuck('nothing to climb')
        P.hop(*up[k % len(up)][1:4])
def shelf():                                # the office: the bookcase pushed along the wall frees what is behind it and wakes the bust
    for k in range(6):
        if 'e258' in P.flags(): break
        try: P.go(9600, 9487, near=16, fear=0, tries=2)
        except Stuck: g.run(100); continue
        P.turn(0x8000, 0x100); g.run(100, 'UP'); g.run(4); P.turn(0x4000, 0x100); g.run(40, 'UP')
        for i in range(8):
            if 'e258' in P.flags(): break
            P.press(); g.run(20); g.run(80, 'UP'); P.wait(200, False)
    if 'e258' not in P.flags(): raise Stuck('the bookcase stays')
def hidden():                               # the ladder behind the bookcase, down to the lobby
    P.go(9750, 9340, near=40, fear=0, tries=3); P.turn(0x8000, 0x200); g.run(40, 'UP'); P.press(); g.run(200)
    if P.room() != 35: raise Stuck('no ladder down')
def boss4(z=9000, n=400):                   # the big one over the front door (kind 0x14, 2200): she shrugs shots off while her tongue is out (2, 3)
    B = lambda: next((t for t in P.things() if t['kind'] == 20), None)
    P.equip(0) if has(0) else P.equip()
    for i in range(80):
        if 'e288' in P.flags(): break
        if i % 20 == 0: P.go(10445, 8560, near=40, fear=0); P.turn(0x8000, 0x200)
        g.run(4, 'UP')
    last = None
    for i in range(n):
        if P.held(): P.shake()
        if P.hp() <= 0: raise Stuck('dead')
        if 'e128' in P.flags(): return True
        b = B(); p = P.pos()
        if P.hp() < 700:
            for id in (309, 300):
                if has(id): P.use(id); break
        if P.rounds() <= 0:
            if has(250) and has(0):
                try: load(250, 0)
                except Stuck: g.run(20)
            elif P.hand() != 71 and P.rounds(71): P.equip()
            else: return False
        near = [t for t in P.foes(420) if t['kind'] == 0 and P.clear(p, t['pos'])]
        if near and math.dist(near[0]['pos'], p) < 260: P.shoot(near[0], 2); continue
        if not b: g.run(20); continue
        d = math.hypot(b['pos'][0] - p[0], b['pos'][2] - p[2]); now = (b['hp'], P.hp(), P.rounds())
        if now != last: print('  ', g.vb, 'she', b['hp'], b['act'][:2], 'he', P.hp(), 'rounds', P.rounds(), 'at', int(d)); last = now
        if d < z - 8420 - 130 or abs(p[0] - 10445) > 80:
            try: P.go(10445, z, near=50, fear=0, tries=1, limit=250)
            except Stuck: pass
            continue
        if b['act'][0] == 1 or b['act'][:2] == (2, 0): P.shoot(b, 1, 1000)
        else: g.run(8, 'R1')
    return False
def exit4(): P.go(10450, 7860, near=30, fear=0); P.turn(0x8000, 0x200); until(lambda: P.press() or P.state()[0] != 2, 20, 10, 'UP')
# after the crate: safe((3, 2, 7)) [the code this game had], search(11, 'e280'), take(10209); ask(10208) from Yoko, unlock 33, board(); unlock 29 from 31,
# ladder29(), d51(), take(10211); down29(), d31(), d32(), crate3(), door(43), shelf(), useat(10211), hidden(); hand(54): the ladder; boss4(), exit4()
# (or, when nobody has 10208 yet: flip(64) in 36 and flip(67) in 44, the two pictures whose lamps in room 45 are dark, then search(0, 'e275') in 45)
def flip(n):                                # the switch at the picture's plate (spot n), whichever way it stands
    touch(hand(n)); g.run(60); g.tap('CIRCLE', 4, 40); g.tap('LEFT', 4, 14); g.tap('CIRCLE', 4, 60); P.wait(900, False); g.run(60)
def keypad(n=(0, 7, 2, 1)):                 # the office door on the second floor (D_006D5CC0 by the scene's bits; dial() is s2.py's)
    touch(hand(53)); g.run(60); g.tap('LEFT', 4, 14); g.tap('CIRCLE', 4, 60); dial(n); g.run(200); P.wait(900, False)
    if 'e283' not in P.flags(): raise Stuck('not this number')
# The way in between (2026-12-28): ext(); door(27) up the ladder is a dead end: by(8) from 29 to 34, down34(), under(51 or 52), 31's west end is cut off;
# keypad(), doors 43, 41, 32, crate(), 30: safe, 10209; back up over the crate, 45: 10208; down again, unlock 33, board(); unlock 29 with 10209.
