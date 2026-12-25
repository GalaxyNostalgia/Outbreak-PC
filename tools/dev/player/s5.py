# s5.py: scenario 5 (decisions, decisions) played from its start to its end, as a player would (after s1.py to s4.py: their helpers)
def way5(*rooms):                           # through doors, one after the other
    for r in rooms:
        if P.room() != r: P.door(r); g.run(20)
def clock(h, m):                            # room 82: the button behind the picture, then the clock's two hands (the memo on the table tells: 4, 7, 9 and 3 draw other figures)
    touch(hand(173)); until(lambda: 'e131' in P.flags(), 60, 10); g.run(30); P.wait()
    touch(hand(51)); P.yes(); until(lambda: 'e132' in P.flags(), 60, 10); g.run(30); P.wait()
    touch(hand(54)); P.yes(); knob(12, (h, m))
    if not until(lambda: 'e35' in P.flags(), 80, 10): raise Stuck('the clock stays shut')
    g.run(100); P.wait()
def knob(kind, steps, side=lambda n: ('RIGHT', n) if n <= 6 else ('LEFT', 12 - n)):       # a dial in the job of that kind: turned to each number, confirmed
    for n in steps:
        if not until(lambda: any(j[0] == kind and j[1] == 5 for j in P.jobs()), 60, 10): raise Stuck('no dial')
        g.run(20); b, k = side(n)
        for i in range(k): g.tap(b, 4, 14)
        g.tap('CIRCLE', 4, 30)
def chains(right):                          # room 87: one of the two chains in the fireplace (either uncovers room 91's jewel; the wrong one lets something in)
    touch(hand(57)); g.run(20); P.yes(); until(lambda: any(j[0] == 13 and j[1] == 5 for j in P.jobs()), 60, 10); g.run(20)
    g.tap('RIGHT' if right else 'LEFT', 4, 14); g.tap('CIRCLE', 4, 30)
    if not until(lambda: 'e122' in P.flags(), 60, 10): raise Stuck('the chains do nothing')
    g.run(60); P.wait()
def r81(): way5(81); P.equip(); clear(900, 8); 'e102' in P.flags() or (search(14, 'e102'), P.take(0))
def up89(): way5(80); way5(89); P.equip(0); clear(900, 10)
def fire(): way5(88); way5(87); clear(600, 6); chains(True)
def piano(): way5(88); way5(89); clear(900, 10); way5(91); P.take(14109); P.take(250)
def moose(): way5(89); clear(700, 6); way5(80); clear(900, 8); useat(14108); P.wait(900, False); useat(14109); g.run(400); P.wait(900, False)
def gap5(room, far=110):                    # through an opening (a zone of kind 1) to that room: some take CIRCLE, some one just walks into
    here = P.room()
    for k in range(6):
        z = next(z for z in P.zones() if z['kind'] == 1 and z['p'][1] == room and z['on']); walk = g.rd(z['a'] + 0x3e, 'B') == 0
        try: P.go(z['x'], z['z'], near=far, fear=0, tries=2, y=z['y'][0])
        except Stuck: g.run(60)
        P.face(z['x'], z['z'], 0x200)
        for i in range(12):
            g.run(12, 'UP')
            if not walk: P.press(); g.run(16)
            if P.act()[1] in (42, 44) or P.room() != here: break
        until(lambda: P.room() != here, 30, 10)
        if P.room() != here: g.run(60); P.wait(900, False); return
    raise Stuck('no way to %d' % room)
def power(num):                             # room 78's terminal: the lift's code
    touch(hand(37)); P.yes(60); g.run(60); dial(num)
    if not until(lambda: 'e107' in P.flags(), 60, 10): raise Stuck('not this number')
    g.run(100); P.wait(900, False)
STOPS = {36: 0, 76: 1, 78: 2, 94: 3}        # B4F, B2F, 1F, 3F
def lift5(room):                            # calls the lift, in while it stands open, and picks the floor
    here = P.room(); l = [r for r in STOPS if r != here]; call = {36: 1, 76: 1, 78: 1, 94: 1}
    for k in range(6):
        z = next(z for z in P.zones() if z['kind'] == 3 and z['p'][0] == 26)
        if not any(j[0] == 0 for j in P.jobs()): touch(z); P.yes()
        if not until(lambda: any(j[0] == 0 and j[1] == 2 for j in P.jobs()), 120, 5): continue
        w = next(q for q in P.zones() if q['kind'] == 1 and q['p'][1] == here); P.go(z['x'], z['z'] , near=60, fear=0, tries=2); P.face(w['x'], w['z'], 0x100)
        until(lambda: any(j[0] == 1 and j[1] == 3 for j in P.jobs()), 40, 6, 'UP')
        if not until(lambda: any(j[0] == 1 and j[1] == 3 for j in P.jobs()), 30, 5): P.wait(300, False); continue
        g.run(20)
        for i in range(l.index(room)): g.tap('RIGHT', 4, 16)
        g.tap('CIRCLE', 4, 60); until(lambda: P.room() == room and P.state()[0] == 2 and not P.busy(), 200, 10)
        if P.room() == room: g.run(60); P.wait(900, False); g.run(60, 'UP'); return
    raise Stuck('the lift does not go to %d' % room)
def hole76():                               # B2F's manhole: down the ladder to room 1
    z = next(z for z in P.zones() if z['kind'] == 6 and z['p'][3] == 2)
    for k in range(6):
        if P.room() != 76: break
        if P.pos()[1] > -1250: P.go(3870, 9230, near=30, fear=0, tries=2); P.face(z['x'], z['z'], 0x200); g.run(20, 'UP'); P.press(); g.run(100)
        if P.act()[1] in (52, 53, 54, 55, 56, 57, 58) or P.pos()[1] < -1210: P.climb('DOWN'); until(lambda: P.room() == 1, 100, 10, 'DOWN')
    if P.room() != 1: raise Stuck('not down the manhole')
    g.run(60); P.wait(900, False)
def edge5(x, z, h, y):                      # up or down the edge at x, z towards h, until we stand at y
    for k in range(4):
        P.go(x, z, near=20, fear=0, tries=2); P.turn(h, 0x100); g.run(30, 'UP'); P.press(); g.run(150); P.wait(300, False)
        if abs(P.pos()[1] - y) < 40: return
        if P.held(): P.shake()
    raise Stuck('not over the edge')
def over6():                                # room 6: from its door down to the walkway, across, up on the other side
    if P.pos()[0] < 3560: edge5(3480, 2300, 0x4000, -1100)
    if P.pos()[1] < -1050: edge5(4680, 2250, 0x4000, -1000)
def back6():                                # room 6: from the console back to the door to 5
    if P.pos()[0] > 4720: edge5(4800, 2290, 0xC000, -1100)
    if P.pos()[1] < -1050: edge5(3600, 2220, 0xC000, -1000)
    way5(5)
def bar5(n, b='RIGHT'):                     # hand over hand along the pipe that begins at spot n of kind 7
    z = next(z for z in P.zones() if z['kind'] == 7 and z['p'][0] == n)
    for k in range(5):
        P.fine.clear(); P.flood(); a = z['p'][2] * math.pi / 32768; at = P.reach(z) or (z['x'], z['z'])
        if k: at = (z['x'] - (30 + 15 * k) * math.sin(a), z['z'] - (30 + 15 * k) * math.cos(a) + (0, 0, 30, -30, 0)[k])
        try: P.go(at[0], at[1], near=18, fear=0, tries=2)
        except Stuck: pass
        P.turn(z['p'][2], 0x200); g.run(20, 'UP'); P.press(); g.run(100)
        if P.act()[1] in (127, 129): break
    else: raise Stuck('he does not take the pipe')
    until(lambda: P.act()[1] == 129, 40, 5); p = P.pos()
    until(lambda: P.act()[1] not in (127, 129, 130, 131), 400, 10, b); P.wait(300, False)
    if math.dist(p[::2], P.pos()[::2]) < 300 or P.pos()[1] < z['y'][0] - 60: raise Stuck('fell off the pipe')
def frogs(r=600, most=16, n=60):            # the big frogs: shot as they come (they take six or seven close shots)
    arm()
    for i in range(n):
        if P.held(): P.shake()
        f = [t for t in P.foes(r) if t['kind'] == 0x17]
        if not f or most <= 0: break
        if P.rounds() <= 0:
            if has(250) and has(0): load(250, 0); continue
            break
        k = P.rounds(); P.shoot(f[0], n=1, r=r); most -= k - P.rounds()
    return not f
def to11():                                 # room 10's far side: from the containers down, up by the fence, to the door
    if P.pos()[0] > 7300 and P.pos()[1] > -1050: edge5(7740, 1440, 0xC000, -1100)
    if P.pos()[1] < -1050: edge5(7200, 1690, 0xC000, -1000)
    way5(11)
def cabin():                                # room 6 from room 8's side: up to the cabin, the sealed container
    if P.pos()[1] < -900: edge5(4560, 1800, 0xC000, -800)
    if P.pos()[0] > 4297: P.inner(2)
    fetch(14105)
def cabin2(): P.pos()[1] > -900 and P.pos()[0] < 4297 and P.inner(2); P.pos()[1] > -900 and edge5(4400, 1800, 0x4000, -1000); way5(8)
def from11():                               # room 10's far side back over both pipes
    if P.pos()[0] < 7120 and P.pos()[2] < 1800: edge5(7120, 1690, 0x4000, -1100)
    if P.pos()[1] < -1050 : edge5(7600, 1440, 0x4000, -1000)
    bar5(4, 'RIGHT')
def up76():                                 # room 1: up the ladder to B2F's manhole
    z = next(z for z in P.zones() if z['kind'] == 6 and z['p'][3] == 3)
    for k in range(6):
        if P.room() != 1: break
        P.go(790, 5110, near=25, fear=0, tries=2); P.face(z['x'], z['z'], 0x200); g.run(20, 'UP'); P.press(); g.run(100)
        if P.pos()[1] > -1380: until(lambda: P.room() == 76, 200, 10, 'UP')
    if P.room() != 76: raise Stuck('not up the ladder')
    until(lambda: not P.busy() and P.act()[1] == 0, 100, 10, 'UP'); g.run(60); P.wait(900, False)
def bugs(kinds=(7,), r=330, most=4):        # insect spray at the spiders or wasps that are near
    n = 0
    for i in range(most):
        if P.held(): P.shake()
        f = [t for t in P.things() if t['vis'] and t['kind'] in kinds and t['hp'] > 0 and math.dist(t['pos'][::2], P.pos()[::2]) < r and P.clear(P.pos(), t['pos'])]
        if not f or not has(28): break
        P.equip(28); t = min(f, key=lambda t: math.dist(t['pos'], P.pos())); h = t['hp']; P.face(t['pos'][0], t['pos'][2], 0x400); until(lambda: P.act()[:2] == (2, 1), 15, 4, 'R1'); g.run(4, 'R1', 'CIRCLE'); g.run(90, 'R1'); g.run(6); n += 1
        print('   spray', h, '->', g.rd(t['a'] + 0x544, 'h'))
    return n
def tunnel():                               # B4F's spiders: down, round the corner, up and along to room 38
    if P.room() == 36: way5(37)
    if P.pos()[0] < 7990: edge5(7920, 2340, 0x4000, -2300)
    bugs()
    if P.pos()[0] < 8350 and P.pos()[1] < -2250: P.go(8200, 3000, near=60, fear=0, tries=2); bugs(); edge5(8240, 3530, 0x4000, -2200)
    gap5(38)
def tunnel2():                              # and back to the lift
    if P.room() == 38: gap5(37)
    if P.pos()[0] > 8280: edge5(8350, 3530, 0xC000, -2300)
    bugs()
    if P.pos()[1] < -2250: P.go(8200, 2900, near=60, fear=0, tries=2); bugs(); edge5(8055, 2340, 0xC000, -2200)
    way5(36)
def thanatos():                             # him, wherever he is: (action, place) or None
    t = next((t for t in P.things() if t['kind'] == 0x2B), None)
    return t and (t['act'], t['pos'])
def lure():                                 # room 80: he comes down; up, over room 86's gantry and down its ladder, while he breaks in below; round him and out by the door he broke
    if P.room() == 85: way5(80)
    way5(89, 86)
    until(lambda: thanatos()[1][0] < 7000 and thanatos()[0][0] in (1, 9), 200, 10)
    P.go(8800, 7920, near=30, fear=0); P.face(8959, 7904); g.run(80, 'UP'); P.press(); g.run(40)
    until(lambda: P.pos()[1] < 10 and not P.busy(), 400, 10, 'DOWN'); g.run(20); P.wait()
    P.go(9000, 7700, near=30, fear=0); until(lambda: thanatos()[0][:2] == (6, 1) and thanatos()[0][2] >= 1, 3000, 2); g.run(20)
    P.go(8800, 7870, near=50, fear=0, tries=2); P.go(8000, 7860, near=60, fear=0); way5(85)
def trap():                                 # room 85: the switch's question answered as he runs under the cable
    touch(hand(47)); g.run(50); g.tap('LEFT', 4, 10)
    if not until(lambda: thanatos()[1][2] < 7980 and thanatos()[1][0] < 6480 and thanatos()[1][1] < 50, 5000, 1): raise Stuck('he does not come')
    g.tap('CIRCLE', 4, 300)
    if 'e119' not in P.flags(): raise Stuck('missed him')
    P.wait(); trade(14107, 14101)
def down5(x, z, y, back=160):               # down the ladder whose hatch is at x, z (it faces 0x4000), to height y
    for k in range(4):
        P.go(x - back, z + 16, near=30, fear=0); P.face(x, z); g.run(80, 'UP'); P.press(); g.run(40)
        until(lambda: P.pos()[1] < y + 10 and not P.busy(), 400, 10, 'DOWN'); g.run(20); P.wait()
        if P.pos()[1] < y + 20: return
    raise Stuck('not down the ladder')
