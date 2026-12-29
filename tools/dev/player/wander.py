# wander.py: for match.py: the players of a match walk about by themselves, take things, go through doors and shoot, one after another; now and then all
# copies are compared (what they know of the players, items, scene flags and enemies must agree). exec(open(...).read()) there, then wander(minutes).
import random
HEALTHY = globals().get('HEALTHY', True)
import signal
class TooLong(Exception): pass
def _ring(sig, f):                           # not while a game is being talked to: its answer would be taken for the next one's
    while f:
        if f.f_code.co_name == 'flood' or f.f_code.co_filename.endswith(('game.py', 'match.py')) and f.f_code.co_name != 'serve': return signal.setitimer(signal.ITIMER_REAL, .05)
        f = f.f_back
    raise TooLong()
signal.signal(signal.SIGALRM, _ring)
def quiet1(f, *a, **k):                      # (planning a way can take minutes where there is none)
    signal.alarm(15)
    try: return f(*a, **k)
    finally: signal.alarm(0)
def quiet(f, *a, **k):
    try: return quiet1(f, *a, **k)
    except BaseException as e:
        if 'Crash' in type(e).__name__ or 'Timeout' in type(e).__name__: raise
        return None
M = m.G
def differ(tell=True):                       # (somebody may be on his way through a door: what stays different counts)
    b = differ1(False)
    if b: both(400); b = differ1(tell)
    return b
def differ1(tell):
    both(90); bad = []; n = len(M)
    G, P = zip(*[(g, p) for g, p in zip(M, m.P) if p.state()[0] == 2] or [((), ())])    # (who is through sees no more of it)
    if len(G) < 2 or not G[0]: return bad
    for k in range(n):
        v = []
        for g, p in zip(G, P):
            a = g.addr('D_00476DD0') + k * 0x10E0; q = g.rd(a + 0x38, '3f'); v.append((g.rd(a + 0x1e2, 'H'), round(q[0]), round(q[1]), round(q[2]), g.rd(a + 0x544, 'h'), g.rd(a + 0xc7c, 'B')))
        for x in v:
            if x[0] != v[0][0] or x[4:] != v[0][4:] or x[0] == v[0][0] and max(abs(x[i] - v[0][i]) for i in (1, 2, 3)) > 40: bad.append(('player', k, v)); break
    r = [{t['i']: (t['id'], t['n'], t['owner'], t['place']) for t in p.items(True)} for p in P]
    for i in sorted(set().union(*r)):
        v = [x.get(i) for x in r]
        if any(x != v[0] for x in v): bad.append(('item', i, v))
    f = [g.bytes('D_0048AD90', 0x120) for g in G]
    for i in range(0x120):
        if any(x[i] != f[0][i] for x in f): bad.append(('flag', hex(i), [hex(x[i]) for x in f]))
    s = []
    for g in G:
        a = g.addr('D_0071A030'); d = {}
        for i in range(0x40):
            b = g.bytes(a + i * 0x60, 0x60)
            if b[0] != 0xff: d[i] = (b[0x22], struct.unpack_from('<h', b, 0x1c)[0])        # its room, its hp
        s.append(d)
    for i in sorted(set().union(*s)):
        v = [x.get(i) for x in s]
        if any(x != v[0] for x in v): bad.append(('enemy', i, v))
    if tell:
        for b in bad[:14]: print('    differs', *b)
    return bad
def turn(k):
    p = P[k]; g = G[k]
    if HEALTHY and 0 < p.hp() < 1500: g.w(p.me + 0x544, 'h', 2000)
    if p.state()[0] != 2 or p.hp() <= 0: both(60); return 'waits'
    what = random.choice(('item', 'item', 'door', 'door', 'walk', 'shoot', 'use'))
    if p.held(): quiet(p.shake); return 'shakes'
    if what == 'item':
        t = [t for t in p.items() if t['owner'] <= 0 and t['pos'][0]]
        if t: t = random.choice(t); quiet(p.take, i=t['i'], tries=2); return 'item %d' % t['i']
    if what == 'door':
        z = [z['p'][6] if z['kind'] == 6 else z['p'][1] for z in p.zones() if z['kind'] in (0, 1, 6)]
        if z: r = random.choice(z); quiet(p.door, r, tries=2); return 'door to %s: in %d' % (r, p.room())
    if what == 'shoot':
        f = p.foes(900)
        if f: quiet(p.arm if hasattr(p, 'arm') else p.equip); quiet(p.shoot, f[0], 3); return 'shoots'
    if what == 'use': g.tap('START', 4, 30); g.tap('CROSS', 4, 30); return 'menu'
    p.flood(); 
    if p.nodes: n = random.choice(list(p.nodes)); quiet(p.go, n[0], n[2], limit=900)
    return 'walks'
def wander(seconds=180, seed=1, every=8):
    random.seed(seed); t = time.time(); n = 0; c = {}
    while time.time() - t < seconds:
        for k in range(len(G)):
            w = turn(k); n += 1
            c[w.split()[0]] = c.get(w.split()[0], 0) + 1
        for i in range(3):
            if any(p.state()[0] in (4, 14) for p in P): both(6, *[('START',)] * len(G)); both(60)
        if n // len(G) % every == 0: print('vb', G[0].vb, c, [(p.room(), p.hp()) for p in P], [p.state() for p in P], len(differ()), 'differences')
        if all(p.state()[0] in (12, 13, 0) for p in P): break
