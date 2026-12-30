# match.py: several copies of the game and our own server on this computer, for testing online play. As play.py:
#   (SERVER_ARGS="--delay 100 --jitter 60" in the environment and m.real = True: as on a slow line)
#   match.py serve NAME [HOW MANY] [SAVE]     keeps them; match.py do NAME CODE (or - and the code on stdin) runs Python there:
#   G (the copies), P (their players), both(n, *buttons of each) lets all of them run n v-blanks side by side, start(scenario, difficulty, characters).
import os, socket, subprocess, sys, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import play
from game import Game, B, PC
PORT = 18653
class Match:
    def __init__(self, name, n=2, save='save_c5'):
        self.port = PORT + os.getpid() % 1000
        self.slog = open('/tmp/w/server_%s.log' % name, 'wb')
        self.server = subprocess.Popen([PC + '/build/trace32/outbreak-server', '--port', str(self.port), *os.environ.get('SERVER_ARGS', '').split()], stdout=self.slog, stderr=self.slog)
        self.G = [Game('%s%d' % (name, i), save) for i in range(n)]; self.P = [play.Player(g) for g in self.G]
        for i, p in enumerate(self.P): p.me += i * 0x10E0               # (in his own copy too he is player i)
        for g in self.G: g.draw(0)
        for i, g in enumerate(self.G): g.run = self.runner(i)       # what one player does (go(), take()...) lets the others go on too
        self.step = 2; self.real = False; self.due = 0
    def both(self, n=1, *pads):                 # pads: one tuple of buttons for each copy, or (buttons, stick)
        pads = list(pads) + [()] * (len(self.G) - len(pads))
        while n > 0:
            k = min(n, self.step); n -= k; on = []
            for g, p in zip(self.G, pads):
                if g.dead or getattr(g, 'gone', 0): continue
                stick = (128, 128)
                if len(p) == 2 and isinstance(p[0], tuple): p, stick = p
                m = 0
                for b in p: m |= B[b]
                g.c.sendall(('run %d %x %d %d\n' % (k, m, *stick)).encode()); on.append(g)
            for g in on: g.vb = int(g.line().split()[1])
            if self.real:                       # at the real speed (with a server that holds packets back)
                self.due = max(self.due + k / 60, time.time() - .1); time.sleep(max(0, self.due - time.time()))
            else: time.sleep(.0004)             # the server's turn
    def runner(self, i):
        def run(n=1, *btn, stick=None):
            if self.G[i].limit and time.time() > self.G[i].limit: raise TimeoutError('this took too long')
            p = [()] * len(self.G); b = tuple(x for x in btn if x); p[i] = (b, stick) if stick else b; self.both(n, *p)
        return run
    def tap(self, i, b, n=4, wait=8):
        p = [()] * len(self.G); p[i] = (b,); self.both(n, *p); self.both(wait)
    def text(self, g, s, at=0x800):             # a string for a call
        a = g.scratch + at; g.w(a, '%ds' % (len(s) + 1), s.encode() + b'\0'); return a
    def lobby(self, i):
        g = self.G[i]; a = g.addr('lobby'); v = g.rd(a, '7i'); return dict(zip(('stage', 'rooms', 'seats', 'me', 'id', 'scenario', 'difficulty'), v))
    def title(self):
        while any(g.vb < 1300 for g in self.G): self.both(50)
        self.both(6, *[('START',)] * len(self.G)); self.both(200)
    def start(self, scenario=0, difficulty=1, characters=(0, 1, 2, 3)):
        G = self.G
        for i, g in enumerate(G): g.w(g.addr('online_settings') + 80, 'i', 1000 + i * 777); g.call('lobby_connect', self.text(g, '%s:%d' % (os.environ.get('SERVER_AT', '127.0.0.1'), self.port)), self.text(g, 'Player %d' % (i + 1), 0x900), self.text(g, os.environ.get('SERVER_WORD', ''), 0xA00))
        self.both(40); print([self.lobby(i) for i in range(len(G))])
        G[0].call('lobby_make', scenario, difficulty); self.both(20)
        for i, g in enumerate(G):
            if i: g.call('lobby_join', self.lobby(0)['id']); self.both(20)
            g.call('lobby_me', characters[i], 1); self.both(20)
        print([self.lobby(i) for i in range(len(G))])
        G[0].call('lobby_start'); self.both(20)
        print([self.lobby(i) for i in range(len(G))])
    def end(self):
        for g in self.G:
            try: g.close()
            except Exception: pass
        self.server.kill()
def serve(name, n='2', save='save_c5'):
    import contextlib, traceback
    path = '/tmp/w/play_%s.sock' % name
    if os.path.exists(path): os.unlink(path)
    s = socket.socket(socket.AF_UNIX); s.bind(path); s.listen(1)
    m = Match(name, int(n), save); ns = {k: getattr(m, k) for k in ('G', 'P', 'both', 'tap', 'start', 'title', 'lobby')}
    exec('import math,time,struct,sys', ns); ns['m'] = m
    ns['g'] = type('All', (), dict(close=lambda self: m.end()))()
    while True:
        c, _ = s.accept(); d = b''
        while not d.endswith(b'\0'):
            x = c.recv(65536)
            if not x: break
            d += x
        o = play.Live('/tmp/w/live_%s' % name)
        for g in m.G: g.limit = time.time() + 900
        with contextlib.redirect_stdout(o):
            try: exec(compile(d[:-1].decode(), '<do>', 'exec'), ns)
            except BaseException: print(traceback.format_exc()[-1800:])
        try: c.sendall(o.getvalue().encode()); c.close()
        except OSError: pass
if __name__ == '__main__':
    if sys.argv[1] == 'serve': serve(*sys.argv[2:])
    else: play.do(sys.argv[2], sys.argv[3] if len(sys.argv) > 3 and sys.argv[3] != '-' else sys.stdin.read())
