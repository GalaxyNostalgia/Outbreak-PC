# play.py: plays a scenario through the pad, like a player: walks by the game's own walls, uses doors, items and the action button.
# As a server (`play.py serve NAME SAVE`) it keeps a game open; `play.py do NAME 'python code'` runs code in it (P is the Player).
import sys, math, heapq, io, traceback, contextlib, struct, socket, os, json
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from game import *

def s16(a): return (int(a) + 0x8000 & 0xFFFF) - 0x8000

class Stuck(Exception): pass
class Dead(Exception): pass

class Player:
    R = None                                    # our sphere's radius
    def __init__(self, g):
        self.g = g; self.me = g.addr('D_00476DD0'); self.cell = 60; self.cache = {}; self.croom = None
        self.names = {}; self.alert = True; self.log = []
    # what is so
    def room(self): return self.g.rd(self.g.addr('D_00306590') + 0x1c, 'H')
    def state(self): return self.g.rd('D_0048BF60', '2b')
    def pos(self): return self.g.rd(self.me + 0x38, '3f')
    def act(self): return self.g.rd(self.me + 8, '4B')
    def head(self): return self.g.rd(self.me + 0x92, 'h')
    def hp(self): return self.g.rd(self.me + 0x544, 'h')
    def msg(self): return self.g.rd(self.g.addr('D_0048BF60') + 0x39, 'b'), self.g.rd(self.g.addr('D_0048BF60') + 0x3c, 'b')
    def say(self, *a):
        print('[%d]' % self.g.vb, *a)
    def flags(self):
        g = self.g; b = g.addr('D_0048AC10'); r = set()
        for n, o in (('s', 0), ('e', 0x180), ('E', 0xFB0)):
            w = g.rd(b + o, '16I')
            r |= {'%s%d' % (n, i * 32 + k) for i in range(16) for k in range(32) if w[i] >> k & 1}
        return r
    # the room
    def zones(self):
        g = self.g; z = g.rd('D_0023BD90', 'I'); r = []
        while z and len(r) < 200:
            c = g.rd(z, '10i'); kind = g.rd(z + 0x30, 'B')
            xs, zs = c[0:8:2], c[1:8:2]
            r.append(dict(a=z, kind=kind, on=g.rd(z + 0x3c, 'B'), x=sum(xs) / 4, z=sum(zs) / 4, box=(min(xs), max(xs), min(zs), max(zs)),
                          quad=[(c[i], c[i + 1]) for i in range(0, 8, 2)], y=c[8:10], p=g.rd(z + 0x40, '14i'), who=g.rd(z + 0x31, 'B')))
            z = g.rd(z + 0x28, 'I')
        return r
    def things(self):
        g = self.g; q = g.rd('D_0023BDF4', 'I'); r = []
        while q and len(r) < 60:
            b = g.rd(q, '12B'); r.append(dict(a=q, kind=b[3], vis=b[1], act=b[8:12], pos=g.rd(q + 0x38, '3f'), hp=g.rd(q + 0x544, 'h'), set=g.rd(q + 0xb98, 'B')))
            q = g.rd(q + 0x1c, 'I')
        return r
    def items(self, all=False):
        g = self.g; b = g.addr('D_003967D0'); r = []; here = {z['p'][0] for z in self.zones() if z['kind'] == 0x80}
        d = g.bytes(b, 256 * 60)
        for i in range(256):
            a, u1, ix, u3, place, id, x, y, z = struct.unpack_from('<2bBb2H3f', d, i * 60); fl = struct.unpack_from('<i', d, i * 60 + 0x18)[0]
            n, _, owner = struct.unpack_from('<hhh', d, i * 60 + 0x24)
            if a and (all or i in here or owner > 0): r.append(dict(i=i, id=id, place=place, pos=(x, y, z), n=n, owner=owner, flags=fl))
        return r
    def look(self, zones=True):
        g = self.g; p = self.pos()
        print('vb %d room %d pos %d,%d,%d head %x hp %d act %s state %s msg %s' % (g.vb, self.room(), *p, self.head() & 0xffff, self.hp(), self.act(), self.state(), self.msg()))
        for i in range(1, 4):
            q = self.me + i * 0x10E0
            if g.rd(q, 'b'): print('  partner %d kind %d ch %d hp %d at %d,%d,%d room %d act %s' % (i, g.rd(q + 3, 'B'), g.rd(q + 0xb98, 'B'), g.rd(q + 0x544, 'h'), *g.rd(q + 0x38, '3f'), g.rd(q + 0x1e2, 'H'), g.rd(q + 8, '4B')))
        for t in self.things(): print('  thing k%02x hp %d act %s at %d,%d,%d vis %d set %d' % (t['kind'], t['hp'], t['act'], *t['pos'], t['vis'], t['set']))
        for t in self.items():
            print('  item #%d id %d(%x) n %d owner %d at %d,%d,%d fl %x' % (t['i'], t['id'], t['id'], t['n'], t['owner'], *t['pos'], t['flags'] & 0xffffffff))
        if zones:
            for z in self.zones():
                print('  zone %x k%02x on%d who%x (%d,%d) %dx%d y%s %s' % (z['a'], z['kind'], z['on'], z['who'], z['x'], z['z'], z['box'][1] - z['box'][0], z['box'][3] - z['box'][2], z['y'],
                      ' '.join('%d' % v if abs(v) < 1 << 20 else '%x' % (v & 0xffffffff) for v in z['p'])))
    # walls
    def free(self, x, y, z):
        g = self.g; s = g.scratch
        if self.R is None: self.R = max(g.rd(self.me + 0x1b8, 'f'), 1)
        off = g.rd(self.me + 0x1ac, '3f')
        g.w(s, '4f', x, y + off[1], z, 0)
        r, _ = g.call('func_005E63E0', self.R * .98, s, s, s + 64, s + 128, s + 192, g.rd(self.me + 0x190, 'I'), g.rd(self.me + 0x194, 'I'), 0)
        return r == 0
    def floor(self, x, y, z):
        g = self.g; s = g.scratch; g.w(s, '4f', x, y, z, 0)
        r, f = g.call('func_005E5B40', s, s + 64, 0xff); return f, g.rd(s + 64, 'B')
    def clear(self, a, b):
        g = self.g; s = g.scratch; g.w(s, '4f', a[0], a[1] + 60, a[2], 0); g.w(s + 16, '4f', b[0], b[1] + 60, b[2], 0)
        return g.call('func_00549860', s, s + 16, g.rd(self.me + 0x190, 'I'), g.rd(self.me + 0x194, 'I'), s + 32)[0] & 0xff == 0
    def node(self, i, j, y):
        c = self.cell; k = (i, j, round(y / 40)); v = self.cache.get(k)
        if v is None:
            x, z = i * c, j * c; f, kd = self.floor(x, y + 20, z)
            v = self.cache[k] = (f, self.free(x, f, z) and abs(f - y) < 120)
        return v
    def avoid(self):                        # who to keep away from
        return [t['pos'] for t in self.things() if t['hp'] > 0 and t['vis'] and t['act'][0] not in (4, 5, 7)]
    def others(self):                       # characters that stand in the way
        g = self.g; r = []
        for i in range(1, 4):
            q = self.me + i * 0x10E0
            if g.rd(q, 'b') and g.rd(q + 0x1e2, 'H') == self.room(): r.append(g.rd(q + 0x38, '3f'))
        return r
    pushes = False                          # go(): no way round the partners: against them (they step aside, or he gets by)
    class Fine(dict):                       # rooms with passages too narrow for the usual grid: how fine it has to be
        def add(self, r): self[r] = 15 if self.get(r) == 30 else self.get(r, 30)
        def full(self, r): return self.get(r) == 15
        def discard(self, r): self.pop(r, None)
    fine = Fine()
    heights = {}                            # of the places that front() and reach() chose, where there are floors above each other
    def at_height(self, x, z, y):
        L = [n[1] for n in self.nodes if math.hypot(n[0] - x, n[2] - z) < 120]
        k = (round(x), round(z)); self.heights.pop(k, None)
        if L and max(L) - min(L) > 200: self.heights[k] = y
        return x, z
    def flood(self, at=None):
        g = self.g; m = self.me; self.cell = self.fine.get(self.room(), 60)
        if self.state()[0] == 13 or self.hp() <= 0 and self.act()[0] == 4: raise Dead('he died in room %d' % self.room())
        for i in range(200):                # (the walls are gone while a scene loads)
            if self.state()[0] == 2: break
            g.run(20)
        self.R = max(g.rd(m + 0x1b8, 'f'), 1); p = at or self.pos()
        r = g.cmd('flood %f %f %f %x %x %x %x %x %f %f %f' % (self.R * .98, g.rd(m + 0x1b0, 'f'), self.cell, g.rd(m + 0x190, 'I'), g.rd(m + 0x194, 'I'),
                  g.addr('func_005E63E0'), g.addr('func_005E5B40'), g.addr('func_00549860'), *p)).split()
        n = int(r[1]); d = os.pread(g.mem, n * 40, int(r[2])); c = self.cell
        self.nodes = [(t[0] * c, t[2], t[1] * c, t[3:]) for t in struct.iter_unpack('<2hf8i', d)]
        return self.nodes
    def path(self, x, z, near=0, fear=250, y=None):
        """(how near it gets, the way there), round enemies"""
        N = self.flood(); foes = self.avoid() if fear else []; pals = () if self.pushes else self.others(); c = self.cell; n = len(N)
        D = (c, c, c, c, c * 1.414, c * 1.414, c * 1.414, c * 1.414); extra = {}
        for e, r, k in [(e, 105, 0) for e in pals] + [(e, fear, 3) for e in foes]:
            for i, q in enumerate(N):
                if abs(q[0] - e[0]) < r and abs(q[2] - e[2]) < r and abs(q[1] - e[1]) < 200:
                    d = math.hypot(q[0] - e[0], q[2] - e[2])
                    if d < r: extra[i] = extra.get(i, 0) + ((r - d) * k if k else 700)
        dist = [1e9] * n; frm = [-1] * n; dist[0] = 0; q = [(0, 0)]; best = (1e9, 0)
        goals = [math.hypot(a[0] - x, a[2] - z) + (0 if y is None else abs(a[1] - y) * 2) for a in N]; lim = max(near, min(goals) + 1)
        while q:
            d, i = heapq.heappop(q)
            if d > dist[i]: continue
            if goals[i] <= lim: best = (goals[i], i); break
            for k, j in enumerate(N[i][3]):
                if j >= 0:
                    e = d + D[k] + extra.get(j, 0)
                    if e < dist[j]: dist[j] = e; frm[j] = i; heapq.heappush(q, (e, j))
        w = []; i = best[1]
        while i >= 0: w.append((N[i][0], N[i][2], N[i][1])); i = frm[i]
        w.reverse(); return best[0], w
    def reachable(self, x, z, r): return any(math.hypot(a[0] - x, a[2] - z) <= r for a in self.nodes)
    # the pad
    def step(self, n, *b, stick=None):
        self.g.run(n, *b, stick=stick)
    def held(self): return self.act()[0] == 5 and self.state()[0] == 2        # something has hold of us
    def shake(self, n=400):                 # gets free
        for i in range(n // 8):
            if not self.held(): return True
            self.g.run(2, 'LEFT', 'CIRCLE'); self.g.run(2, 'CROSS'); self.g.run(2, 'RIGHT', 'CIRCLE'); self.g.run(2, 'SQUARE')
        return False
    def gun(self): return self.g.rd(self.me + 0xc88, 'B')
    def hand(self): return self.g.rd(self.me + 0xc7c, 'B')     # (0xc7f is what was used last)
    def rounds(self, i=None): return self.g.rd(self.g.addr('D_003967D0') + (self.hand() if i is None else i) * 60 + 0x24, 'h')
    def equip(self, id=None):               # takes a weapon in hand: our own (the special slot), or item id
        g = self.g; self.wait()
        i = self.gun() if id is None else next(t[0] for t in self.slots() if t and t[1] == id)
        for k in range(4):
            if self.g.rd(self.me + 0xc7c, 'B') == i: return True
            if id is not None: self.use(id); continue
            while not self.menu(): self.wait(200); g.tap('START', 4, 50)
            g.tap('DOWN', 4, 14); g.tap('DOWN', 4, 14); g.tap('CIRCLE', 4, 20); g.tap('CIRCLE', 4, 30)
            for j in range(8):
                if not self.menu(): break
                g.tap('CROSS', 4, 24)
            self.wait()
        return False
    third = False                           # the third-person camera is on: he aims where it looks
    def on3(self, on=True): self.third = on; self.g.w(self.g.addr('settings') + 44, 'i', int(on))
    def look3(self, yaw, pitch=0.): self.g.w(self.g.addr('camera3_state') + 24, '2f', yaw, pitch)
    def aim(self, n, *b, at=None, h=None):  # n v-blanks with R1 (and b) held; in third person the crosshair on the thing at, or his heading h (or as it is)
        g = self.g
        while n > 0:
            if self.third:
                if at is not None:
                    c = g.rd(g.addr('camera3_state') + 64, '3f'); m = g.rd(at + 0x34, 'I')       # (the bone that the game aims at too)
                    q = g.rd(g.rd(m + 0x820 + 4 * g.rd(at + 0x551, 'B'), 'I') + 0x30, '3f'); d = (q[0] - c[0], q[1] - c[1], q[2] - c[2])
                    self.look3(math.atan2(d[0], d[2]), math.atan2(d[1], math.hypot(d[0], d[2])))
                else: self.look3((self.head() if h is None else h) * math.pi / 32768)
            g.run(min(2, n), 'R1', *b); n -= 2
    def foes(self, r=700):                  # those who can hurt us, the nearest first
        p = self.pos(); o = []
        for t in self.things():
            d = math.hypot(t['pos'][0] - p[0], t['pos'][2] - p[2])
            if t['hp'] > 0 and t['vis'] and t['act'][0] not in (4, 5, 7) and d < r and abs(t['pos'][1] - p[1]) < 150: o.append((d, t))
        return [t for d, t in sorted(o, key=lambda x: x[0])]
    def shoot(self, t, n=8, r=650):         # aims at t and fires n times at the most; its hp after
        g = self.g; a = t['a']; hp = lambda: g.rd(a + 0x544, 'h')
        for k in range(n):
            if self.held(): self.shake()
            if hp() <= 0 or g.rd(a + 8, 'B') in (4, 5, 7) or self.rounds() <= 0: break
            q = g.rd(a + 0x38, '3f'); p = self.pos()
            if math.hypot(q[0] - p[0], q[2] - p[2]) > r: break
            if abs(s16(int(math.atan2(q[0] - p[0], q[2] - p[2]) * 32768 / math.pi) - self.head())) > 0x800: g.run(4); self.face(q[0], q[2], 0x400)
            for i in range(20):             # (the weapon has to be up)
                self.aim(4, at=a)
                if self.act()[:2] == (2, 1) and (i > 3 or not self.third): break
            self.aim(3, at=a); self.aim(4, 'CIRCLE', at=a); self.aim(26, at=a)
        g.run(10); return hp()
    def unequip(self):                      # the hands free
        for k in range(4):
            i = self.g.rd(self.me + 0xc7c, 'B')
            if i == 0: return True
            if i == self.gun(): self._gunslot()
            else: self.use(next(t[1] for t in self.slots() if t and t[0] == i))
    def _gunslot(self):
        g = self.g
        while not self.menu(): self.wait(200); g.tap('START', 4, 50)
        g.tap('DOWN', 4, 14); g.tap('DOWN', 4, 14); g.tap('CIRCLE', 4, 20); g.tap('CIRCLE', 4, 30)
        for j in range(8):
            if not self.menu(): break
            g.tap('CROSS', 4, 24)
        self.wait()
    def hit(self, h, n=1):                  # strikes towards heading h
        g = self.g
        for k in range(n):
            if self.held(): self.shake()
            self.aim(16, h=h)
            for i in range(0 if self.third else 60):
                d = s16(h - self.head())
                if abs(d) < 0x500: break
                g.run(2, 'R1', 'LEFT' if d > 0 else 'RIGHT')
            self.aim(4, 'CIRCLE', h=h); self.aim(50, h=h)
        g.run(20)
    def club(self, r=450, most=6):          # strikes what is near, with what is in hand
        g = self.g
        for k in range(most):
            if self.held(): self.shake()
            f = self.foes(r)
            if not f: return True
            q = f[0]['pos']; p = self.pos(); d = math.hypot(q[0] - p[0], q[2] - p[2]); self.face(q[0], q[2], 0x500, 60)
            if d > 130: g.run(int(min(30, (d - 110) / 5)) + 1, 'UP'); continue
            self.aim(8); self.aim(4, 'CIRCLE'); self.aim(44); g.run(4)
        return not self.foes(r)
    def fight(self, r=450, most=6):
        for k in range(most):
            f = self.foes(r)
            if self.held(): self.shake()
            if not f or self.rounds() <= 0: break
            self.shoot(f[0])
        return not self.foes(r)
    def busy(self):
        a = self.act(); return self.state()[0] != 2 or a[0] != 1 or a[1] > 11 and a[1] not in (72, 73, 74, 75, 76, 77, 78, 116, 117, 118, 119, 222) or self.g.rd(self.g.addr('D_0048BF60') + 0x3c, 'b') > 1
    def scene(self, n=9000):                # waits a cutscene out (or a room's change)
        for i in range(n // 20):
            if self.state()[0] == 2: return
            self.g.run(20)
    def wait(self, n=600, skip=True):           # until we can move again
        self.scene()
        for i in range(n // 10):
            if not self.busy(): return True
            if skip and i % 4 == 3: self.g.run(3, 'CIRCLE'); self.g.run(7)
            else: self.g.run(10)
        return False
    def line(self, a, b, y):                    # can we walk straight there?
        d = math.hypot(b[0] - a[0], b[1] - a[1]); n = int(d / 18) + 1; pf = y; pals = self.others() if d > 60 and not self.pushes else ()
        prev = (a[0], y, a[1])
        for i in range(1, n + 1):
            x, z = a[0] + (b[0] - a[0]) * i / n, a[1] + (b[1] - a[1]) * i / n; f, _ = self.floor(x, pf + 20, z)
            if abs(f - pf) > 60 or not self.free(x, f, z) or not self.clear(prev, (x, f, z)): return False
            if i > 2 and any(math.hypot(x - e[0], z - e[2]) < 98 for e in pals): return False
            pf = f; prev = (x, f, z)
        return True
    def turn(self, h, tol=0x300, n=600):
        for i in range(n):
            d = s16(h - self.head())
            if abs(d) < tol: return True
            self.g.run(2, 'LEFT' if d > 0 else 'RIGHT')
        return False
    def face(self, x, z, tol=0x300, n=600):
        p = self.pos(); return self.turn(int(math.atan2(x - p[0], z - p[2]) * 32768 / math.pi), tol, n)
    def go(self, x, z, near=30, run=True, fear=250, tries=8, limit=4000, y=None):       # (y: which of two floors, one above the other)
        if y is None: y = self.heights.get((round(x), round(z)))
        room = self.room(); t0 = self.g.vb; there = lambda p: y is None or abs(p[1] - y) < 150
        for k in range(tries * 6):
            p = self.pos(); self.pushes = k % 3 == 2 or self.g.vb - t0 > limit / 3
            if math.hypot(p[0] - x, p[2] - z) <= near and there(p): return True
            left, w = self.path(x, z, max(0, near - 10), fear, y)
            if left > max(near, self.cell * 1.5) and not self.fine.full(room): self.fine.add(room); continue
            if left > max(near, self.cell * 1.5): self.fine.discard(room); raise Stuck('no way to %d,%d: nearest %d away at %s' % (x, z, left, w[-1]))
            w = w[1:] or w
            if left <= self.cell * 1.5 and near < self.cell and self.line(w[-1], (x, z), p[1]) : w.append((x, z, w[-1][2]))
            i = 0; last = (p, self.g.vb); steps = recalc = 0
            while True:
                if self.room() != room: return True
                p = self.pos()
                if math.hypot(p[0] - x, p[2] - z) <= near and there(p): return True
                if self.g.vb - t0 > limit: raise Stuck('took too long to %d,%d at %s' % (x, z, p))
                if self.g.vb - t0 > limit / 3 and not self.pushes: break
                if self.held(): self.shake()
                if self.busy():
                    self.scene()
                    if not self.wait(1200): raise Stuck('busy: act %s state %s' % (self.act(), self.state()))
                    break
                while i < len(w) - 1 and math.hypot(p[0] - w[i][0], p[2] - w[i][1]) < 40 and abs(p[1] - w[i][2]) < 150: i += 1
                if recalc <= 0:
                    j = len(w) - 1
                    while j > i and (abs(w[j][2] - p[1]) > 170 or not self.line((p[0], p[2]), w[j], p[1])): j = i + (j - i) // 2 if j - i > 3 else j - 1
                    i = max(i, j); recalc = 8
                recalc -= 1
                if i == len(w) - 1 and math.hypot(p[0] - w[i][0], p[2] - w[i][1]) < 14:
                    if math.hypot(p[0] - x, p[2] - z) <= max(near, self.cell * 1.5) and there(p): return True
                    break
                crawl = self.act()[1] >= 0x70
                if self.g.vb - last[1] > (300 if crawl else 60):
                    if math.hypot(p[0] - last[0][0], p[2] - last[0][2]) < 15:
                        self.g.run(14, 'DOWN'); self.g.run(12, 'LEFT' if k & 1 else 'RIGHT'); self.g.run(16, 'UP'); break
                    last = (p, self.g.vb)
                steps += 1
                if fear and steps % 45 == 0 and self.avoid(): break
                d = s16(int(math.atan2(w[i][0] - p[0], w[i][1] - p[2]) * 32768 / math.pi) - self.head()); b = []
                dist = math.hypot(p[0] - w[i][0], p[2] - w[i][1])
                if abs(d) < (0x1800 if dist > 120 else 0xA00): b.append('UP'); run and (dist > 60 or i < len(w) - 1) and b.append('CROSS')
                if abs(d) > 0x180: b.append('LEFT' if d > 0 else 'RIGHT')
                if crawl: b = ['UP'] if abs(d) < 0x500 else [b[-1]]
                if 'UP' not in b: last = (p, last[1] + 1)
                self.g.run(2, *b)
        p = self.pos(); raise Stuck('gave up on %d,%d at %d,%d act %s' % (x, z, p[0], p[2], self.act()))
    def zone(self, a=None, **kw):               # a zone by kind=, room= (a door), id= (its first number)
        for z in self.zones():
            if a is not None and z['a'] != a: continue
            if 'kind' in kw and z['kind'] != kw['kind']: continue
            if 'room' in kw and not (z['kind'] == 0 and z['p'][1] == kw['room'] or z['kind'] == 1 and z['p'][1] == kw['room'] or z['kind'] == 6 and z['p'][6] == kw['room']): continue
            if 'id' in kw and z['p'][0] != kw['id']: continue
            return z
    def press(self, b='CIRCLE'): self.g.run(4, b); self.g.run(4)
    def near(self, x, y, z, d=85):          # free places round a point, the nearest first
        p = self.pos(); r = []; self.flood(); L = [n[1] for n in self.nodes if math.hypot(n[0] - x, n[2] - z) < 200]
        self.level = max((v for v in L if y - 260 < v < y + 60), default=None) if L and max(L) - min(L) > 200 else None    # (two floors there, one above the other)
        for a in range(16):
            for k in (d, d * 1.25, d * .8, d * 1.5):
                q, w = x + math.sin(a * math.pi / 8) * k, z + math.cos(a * math.pi / 8) * k
                f, _ = self.floor(q, (p[1] if self.level is None else self.level) + 60, w)
                if self.level is not None and not any(math.hypot(n[0] - q, n[2] - w) <= self.cell and abs(n[1] - self.level) < 150 for n in self.nodes): continue
                if self.reachable(q, w, self.cell) and self.free(q, f, w): r.append((k * 3 + math.hypot(p[0] - q, p[2] - w), q, w))
        return [t[1:] for t in sorted(r)]
    def bag(self): return [(t['i'], t['id'], t['n']) for t in self.items(True) if t['owner'] == self.g.rd(self.me + 0xb98, 'B') + 1 or t['owner'] == 1 + self.g.rd(self.me + 3, 'B') and False]
    def slots(self):                        # our four slots: (index, item id) or None
        ix = self.g.rd(self.me + 0xc84, '4B'); b = self.g.addr('D_003967D0')
        return [(i, self.g.rd(b + i * 60 + 6, 'H')) if i else None for i in ix]
    def menu(self): return self.g.rd(self.g.addr('D_00720BE0') + 4, 'B')
    def use(self, id, act=0, act2=None, wait=600):    # START, the item, its action in the list (0: use, or take in hand), then with act2 the other slot
        k = next(k for k, t in enumerate(self.slots()) if t and t[1] == id); g = self.g
        for i in range(20):
            if self.menu(): break
            self.wait(300); g.tap('START', 4, 40)
        if k & 1: g.tap('RIGHT', 4, 14)
        if k & 2: g.tap('DOWN', 4, 14)
        g.tap('CIRCLE', 4, 20)
        for i in range(act): g.tap('DOWN', 4, 14)
        g.tap('CIRCLE', 4, 20)
        if act2 is not None:                # (the cursor starts on the first slot)
            if act2 & 1: g.tap('RIGHT', 4, 14)
            if act2 & 2: g.tap('DOWN', 4, 14)
            g.tap('CIRCLE', 4, 20)
        for i in range(200):                # (loading: a round at a time, and any button stops it)
            if self.act()[0] != 1 or self.act()[1] not in (0x2F, 0x40): break
            g.run(10)
        for i in range(6):
            if not self.menu(): break
            g.run(10)
        for i in range(8):
            if not self.menu(): break
            g.tap('CROSS', 4, 24)
        self.wait(wait)
    def take(self, id=None, i=None, tries=6, at=None):   # picks an item up
        if all(self.slots()): raise Stuck('the pockets are full')      # (it would go for what is in the first one)
        t = next(t for t in self.items() if t['owner'] == 0 and (id is None or t['id'] == id) and (i is None or t['i'] == i)); x, y, z = t['pos']; n = 0; had = self.slots()
        self.level = None
        for q in [at] if at else self.near(x, y, z):
            if n >= tries: break
            try: self.go(*q, near=20, y=self.level)
            except Stuck: continue
            n += 1; self.face(x, z); self.press()
            for k in range(40):
                self.g.run(6)
                if self.slots() != had and any(v and v[1] == t['id'] for v in self.slots()): self.wait(); return True
                if not any(u['i'] == t['i'] and u['owner'] == 0 and u['flags'] & 1 and u['i'] in [w['p'][0] for w in self.zones() if w['kind'] == 0x80] for u in self.items(True)): self.wait(); return True
                if k in (8, 20, 28): self.press()
                if k > 12 and not self.busy(): break
        if n < tries and not self.fine.full(self.room()) and not at:        # (nothing near it on this grid: a finer one)
            self.fine.add(self.room()); return self.take(id, i, tries, at)
        raise Stuck('could not take %s' % t)
    def reach(self, z, d=95):                   # a place from where the zone is in front of us
        best = None; p = self.pos(); self.flood()
        for a in range(16):
            for r in (d, d * 1.3, d * .75):
                x, y, w = z['x'] + math.sin(a * math.pi / 8) * r, z['y'][0], z['z'] + math.cos(a * math.pi / 8) * r
                f, _ = self.floor(x, p[1] + 100 if abs(p[1] - y) > 400 else y + 30, w)
                if self.reachable(x, w, self.cell) and self.free(x, f, w):
                    q = math.hypot(p[0] - x, p[2] - w) + (0 if r == d else 200)
                    if best is None or q < best[0]: best = (q, x, w)
        if best is None and not self.fine.full(self.room()): self.fine.add(self.room()); return self.reach(z, d)
        return best and self.at_height(*best[1:], z['y'][0])
    def front(self, z):                     # where to stand before a door
        self.flood(); p = self.pos(); best = None; h = z['p'][6] if z['kind'] == 0 else 0; nx, nz = math.sin(h * math.pi / 32768), math.cos(h * math.pi / 32768)
        for x, y, w, _ in self.nodes:
            dx, dz = x - z['x'], w - z['z']; d = math.hypot(dx, dz)
            if d > 260 or not z['y'][0] - 150 < y < z['y'][0] + 150: continue
            side = abs(dx * nz - dz * nx) if z['kind'] == 0 else 0
            c = side * 3 + abs(d - 75) + math.hypot(p[0] - x, p[2] - w) * .02
            if best is None or c < best[0]: best = (c, x, w, y)
        if best is None and not self.fine.full(self.room()): self.fine.add(self.room()); return self.front(z)
        if best is None: self.fine.discard(self.room()); raise Stuck('nowhere to stand at %s' % z)      # (back to the wide grid: it gets over sills that the finer ones do not)
        return self.at_height(*best[1:])
    def at(self, z):                        # right up against it, facing it
        for k in range(3):
            self.face(z['x'], z['z'], 0x280); self.g.run(12, 'UP')
        self.g.run(4)
    def edges(self, reach=66, full=False):  # what the action button would climb, jump or push from the places we can get to: {kind: [(x, z, heading)]}
        g = self.g; s = g.scratch; r = {}; m, sk = g.rd(self.me + 0x190, 'I'), 0; f = g.addr('func_005494C0')
        for x, y, z, to in self.flood():
            if not full and -1 not in to: continue
            for h in range(8):
                a = h * math.pi / 4; g.w(s, '4f', x, y, z, 0); g.w(s + 16, '4f', x + math.sin(a) * reach, y + 10, z + math.cos(a) * reach, 0); g.w(s + 80, 'I', 0)
                if g.call(f, s, s + 16, s + 32, s + 48, -1, 0, s + 80)[0] & 0xff:
                    k = g.rd(s + 80, 'I')
                    if k not in (0, 1): r.setdefault(k, []).append((x, z, h * 0x2000))
        return r
    def hops(self):                         # steps and ledges we could climb from here, one of each: (kind, x, z, heading)
        r = []
        for k, v in self.edges(100, True).items():
            if k & 0xffff == 1: continue
            left = list(v)
            while left:                     # the middle of each stretch
                h = left[0][2]; same = [t for t in left if t[2] == h]; grp = [same[0]]; grew = True
                while grew:
                    grew = False
                    for t in same:
                        if t not in grp and any(abs(t[0] - u[0]) + abs(t[1] - u[1]) <= self.cell * 1.5 for u in grp): grp.append(t); grew = True
                left = [t for t in left if t not in grp]
                mx, mz = sum(t[0] for t in grp) / len(grp), sum(t[1] for t in grp) / len(grp)
                grp.sort(key=lambda t: abs(t[0] - mx) + abs(t[1] - mz)); r += [(k, *t, len(grp) - .1 * i) for i, t in enumerate(grp[:3])]
        return r
    def hop(self, x, z, h, tries=3):        # climbs the step there; whether it took us anywhere
        for k in range(tries):
            a = self.pos(); room = self.room()
            self.go(x, z, near=12, tries=3); self.turn(h, 0x100); q = None
            for i in range(20):             # right up against it
                self.g.run(6, 'UP'); p = self.pos()
                if q and math.hypot(p[0] - q[0], p[2] - q[2]) < 2: break
                q = p
            self.press(); self.g.run(30)
            self.wait(1500, skip=False); b = self.pos()
            if self.room() != room or abs(b[1] - a[1]) > 40 or math.hypot(b[0] - x, b[2] - z) > 90: return True
        return False
    def way(self, ok, depth=4):             # climbs, up to depth steps, until ok() (tried out on snapshots first)
        g = self.g; seen = []
        def look(d, path):
            if ok(): return path
            N = {(n[0], round(n[1] / 40), n[2]) for n in self.flood()}
            if any(len(N & o) > .5 * len(N) for o in seen) or d == 0: return None
            seen.append(N); name = '_way%d' % d; g.snap(name)
            try:
                for k, x, z, h, n in sorted(self.hops(), key=lambda t: -t[4]):
                    g.back(name)
                    try:
                        if not self.hop(x, z, h, 2): continue
                    except Stuck: continue
                    r = look(d - 1, path + [(x, z, h)])
                    if r: return r
            finally: pass
            return None
        g.snap('_way'); r = look(depth, []); g.back('_way')
        for d in range(1, depth + 1):
            if '_way%d' % d in g.snaps: g.drop('_way%d' % d)
        g.drop('_way')
        if r is None: return None
        for x, z, h in r:
            if not self.hop(x, z, h): raise Stuck('the step at %d,%d stays' % (x, z))
        return r
    def near_to(self, x, z, r=150, y=None):      # whether we can walk to within r of there
        return any(math.hypot(a[0] - x, a[2] - z) <= r and (y is None or abs(a[1] - y) < 160) for a in self.flood())
    def travel(self, x, z, near=60, y=None):     # go, over steps and ledges if need be
        if not self.near_to(x, z, max(near, 90), y):
            w = self.way(lambda: self.near_to(x, z, max(near, 90), y)); print('  over', w)
            if w is None: raise Stuck('no way to %d,%d even by climbing' % (x, z))
        return self.go(x, z, near=near)
    def jobs(self):                         # the timed jobs that run: (kind, step, arguments)
        g = self.g; b = g.addr('D_00387670'); r = []
        for i in range(10):
            a = g.rd(b + i * 0x110, '8b')
            if a[0]: r.append((a[2] & 0xff, a[4], g.rd(b + i * 0x110 + 0x60, '5i')))
        return r
    def yes(self, n=60): self.g.run(n); self.g.tap('LEFT', 4, 16); self.g.tap('CIRCLE', 4, 20)
    def script(self, out):                  # keeps the room's script for session/rscr.py (RS=out): what this room wants from us
        g = self.g; s = g.rd(g.addr('D_00306590') + 0x64, 'I'); lo = s - 0x18000; d = b''
        for a in range(lo, s + 0x18000, 0x1000):
            try: d += g.bytes(a, 0x1000).ljust(0x1000, b'\0')
            except Exception: d += bytes(0x1000)
        os.makedirs(out, exist_ok=True); open('%s/room_%d.bin' % (out, self.room()), 'wb').write(struct.pack('<2I', s, lo) + d)
    def climb(self, b='UP', n=2400):        # on a ladder: to its other end
        for i in range(n // 10):
            self.g.run(10, b)
            if not self.busy() and i > 2: self.g.run(10); return True
        raise Stuck('still on the ladder: %s %s' % (self.act(), self.pos()))
    def closeup(self, lens=7.0):            # the room's camera on us, enlarged (55 is a usual lens), until the next one is picked: to look at hands and faces
        g = self.g; c = g.rd(g.addr('D_003AEF50') + 0x18, 'I'); g.w(c + 1, 'B', 9); g.w(c + 0x14, '2f', lens, lens)
    def map(self):                          # where we can walk, by height (a letter each 50)
        N = self.flood(); c = self.cell; xs = [n[0] for n in N]; zs = [n[2] for n in N]; lo = min(n[1] for n in N); S = {(n[0], n[2]): n[1] for n in N}; p = self.pos()
        print('x from %d, heights from %d' % (min(xs), lo))
        for z in range(int(min(zs)), int(max(zs)) + 1, c):
            print('%6d ' % z + ''.join('@' if abs(x - p[0]) <= c / 2 and abs(z - p[2]) <= c / 2 else chr(97 + min(25, int((S[(x, z)] - lo) / 50))) if (x, z) in S else '.' for x in range(int(min(xs)), int(max(xs)) + 1, c)))
    def inner(self, id, key=None):          # through a door inside the room (kind 2; two zones, one for each side)
        zs = [z for z in self.zones() if z['kind'] == 2 and z['p'][0] == id]; p = self.pos()
        for k in range(6):
            best = None; self.flood()
            for z in zs:
                try: f = self.front(z)
                except Stuck: continue
                d = math.hypot(f[0] - p[0], f[1] - p[2]) + math.hypot(f[0] - z['x'], f[1] - z['z'])
                if best is None or d < best[0]: best = (d, z, f)
            if not best: raise Stuck('nowhere to stand')
            z, f = best[1:]
            try: self.go(*f, near=16, limit=700)
            except Stuck: self.go(*f, near=48)          # (right at the door, a little beside the place)
            self.at(z)
            if key and self.g.rd(self.g.addr('D_0048AFB0') + 12 * self.room(), 'H') >> id & 1: self.use(key); continue
            p0 = self.pos(); self.press()
            for i in range(60):
                self.g.run(10)
                if i > 6 and not self.busy(): break
            p1 = self.pos(); a, b = (p0[0] - z['x'], p0[2] - z['z']), (p1[0] - z['x'], p1[2] - z['z'])
            if a[0] * b[0] + a[1] * b[1] < 0: return True
        raise Stuck('the inner door %d stays shut' % id)
    def unlock(self, room, key, **kw):
        z = self.zone(room=room, **kw)
        for k in range(5):
            self.go(*self.front(z), near=16); self.at(z)
            self.use(key)
            if not any(t and t[1] == key for t in self.slots()) or not self.locked(z): return True
        raise Stuck('the key %d does nothing' % key)
    def locked(self, z): return self.g.rd(self.g.addr('D_0048AFB0') + 12 * self.room(), 'H') >> z['p'][0] & 1
    def door(self, room=None, z=None, tries=4, **kw):          # through the door to that room
        here = self.room()
        if z is None:                       # the one we can get to, of those that lead there
            c = [y for y in self.zones() if (y['kind'] in (0, 1) and y['p'][1] == room or y['kind'] == 6 and y['p'][6] == room) and ('id' not in kw or y['p'][0] == kw['id'])]
            for y in c:
                try: self.front(y); z = y; break
                except Stuck: pass
            z = z or (c and c[0]) or None
        if z is None: raise Stuck('no door to %s here' % room)
        def can():
            was = self.fine.get(here)
            try: self.front(z); return True
            except Stuck:
                self.fine.discard(here)
                if was: self.fine[here] = was
                return False
        if not can():
            w = self.way(can); print('  over', w)
            if w is None: raise Stuck('no way to the door to %s' % room)
        for k in range(tries):
            try: self.go(*self.front(z), near=16)
            except Stuck:
                if self.room() == here:
                    if k == tries - 1: raise
                    self.g.run(120); continue
            if self.room() != here: self.wait(); return True
            self.at(z); self.press()
            for i in range(80):
                self.g.run(10)
                if self.room() != here and self.state()[0] == 2 and not self.busy(): return True
                if i > 6 and self.room() == here and self.state()[0] == 2 and not self.busy(): break
        raise Stuck('the door to %s stays shut: act %s msg %s' % (room, self.act(), self.msg()))

class Live(io.StringIO):                    # what a script prints, also as it goes
    def __init__(self, path): super().__init__(); self.f = open(path, 'w')
    def write(self, s): self.f.write(s); self.f.flush(); return super().write(s)
def serve(name, save, exe=None):
    from game import Game
    path = '/tmp/w/play_%s.sock' % name
    if os.path.exists(path): os.unlink(path)
    ns = {}; exec('from game import *\nimport math,time,struct,sys', ns)
    s = socket.socket(socket.AF_UNIX); s.bind(path); s.listen(1)
    ns['g'] = g = Game(name, save, exe); ns['P'] = Player(g); ns['Stuck'] = Stuck; ns['s16'] = s16
    import importlib
    def reload():
        import play as m; importlib.reload(m); import game; importlib.reload(game); m.Crash = game.Crash; ns['g'].__class__ = game.Game; ns['P'].__class__ = m.Player; ns['Stuck'] = m.Stuck
    ns['reload'] = reload
    while True:
        c, _ = s.accept(); d = b''
        while not d.endswith(b'\0'):
            x = c.recv(65536)
            if not x: break
            d += x
        o = Live('/tmp/w/live_%s' % name if os.path.isdir('/tmp/w') else os.devnull); ns['g'].limit = time.time() + float(ns.get('LIMIT', 100))
        with contextlib.redirect_stdout(o):
            try: exec(compile(d[:-1].decode(), '<do>', 'exec'), ns)
            except BaseException: print(''.join(traceback.format_exc().split('\n', 0))[-1800:])
        try: c.sendall(o.getvalue().encode()); c.close()
        except OSError: pass

def do(name, code):
    s = socket.socket(socket.AF_UNIX); s.connect('/tmp/w/play_%s.sock' % name); s.sendall(code.encode() + b'\0')
    while True:
        d = s.recv(65536)
        if not d: break
        sys.stdout.write(d.decode())

if __name__ == '__main__':
    if sys.argv[1] == 'serve': serve(*sys.argv[2:])
    else: do(sys.argv[2], sys.argv[3] if len(sys.argv) > 3 and sys.argv[3] != '-' else sys.stdin.read())
