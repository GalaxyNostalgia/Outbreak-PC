# game.py: runs the Linux test build under a script's control (src/remote.c, cmake -DOUTBREAK_REMOTE=ON): presses the pad,
# reads the game's memory, takes snapshots and pictures. What plays with it: play.py.
import os, socket, struct, subprocess, bisect, time
PC = os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))
WORK = os.path.expanduser('~/outbreak-work')
B = dict(SELECT=0x100, L3=0x200, R3=0x400, START=0x800, UP=0x1000, RIGHT=0x2000, DOWN=0x4000, LEFT=0x8000, L2=1, R2=2, L1=4, R1=8,
         TRIANGLE=0x10, CIRCLE=0x20, CROSS=0x40, SQUARE=0x80)

class Crash(Exception): pass

class Game:
    dead = False                # it crashed: the process waits for gdb (or for back() to end it)
    def __init__(self, name, save=None, exe=None, disc=None, env={}):
        self.dir = '/tmp/w/g_' + name
        subprocess.run(['rm', '-rf', self.dir]); os.makedirs(self.dir)
        self.exe = exe or PC + '/build/trace32/outbreak-f1'
        subprocess.run(['cp', '-r', WORK + '/' + (save or 'saves'), self.dir + '/saves'])
        self.sym = {}
        for l in subprocess.run(['nm', self.exe], capture_output=True, text=True).stdout.split('\n'):
            p = l.split()
            if len(p) == 3: self.sym[p[2]] = int(p[0], 16)
        self.text = sorted((v, k) for k, v in self.sym.items())
        s = socket.socket(socket.AF_UNIX); s.bind(self.dir + '/sock'); s.listen(1); s.settimeout(120)
        self.log = open(self.dir + '/log', 'ab')
        self.proc = subprocess.Popen([self.exe, '--headless', '--keep-going', '--remote', self.dir + '/sock', '--saves', self.dir + '/saves', *os.environ.get('GAME_ARGS', '').replace('NAME', name).split(),
                                      disc or WORK + '/f1disc'], stdout=self.log, stderr=self.log,
                                     env=dict(os.environ, OUTBREAK_GS_THREADS='1', **env))
        self.c = s.accept()[0]; self.c.settimeout(300); self.buf = b''
        h = self.line().split(); self.pid, self.scratch = int(h[1]), int(h[2]); self.vb = 0
        self.openmem(); self.snaps = {}; self.nsnap = 0; self.drawing = True
    def openmem(self):
        self.mem = os.open('/proc/%d/mem' % self.pid, os.O_RDWR)
    def line(self):
        while b'\n' not in self.buf:
            d = self.c.recv(4096)
            if not d: raise Crash('the game ended')
            self.buf += d
        l, self.buf = self.buf.split(b'\n', 1); l = l.decode()
        if l.startswith('crash'):
            p = l.split(); self.dead = True; raise Crash('signal %s at %s (%s), from %s' % (p[1], self.where(int(p[2], 16)), p[3], ' < '.join(self.where(int(x, 16)) for x in p[4:14])))
        return l
    def where(self, a):
        i = bisect.bisect(self.text, (a, '~')) - 1
        return '%s+%x' % (self.text[i][1], a - self.text[i][0]) if i >= 0 else hex(a)
    def cmd(self, s):
        if self.dead: raise Crash('it crashed before: go back() to a snapshot')
        self.c.sendall(s.encode() + b'\n'); return self.line()
    limit = 0                   # a time of day after which run() gives up
    def run(self, n=1, *btn, stick=None):
        if self.limit and time.time() > self.limit: raise TimeoutError('this took too long')
        m = 0
        for b in btn: m |= B[b] if b else 0
        self.vb = int(self.cmd('run %d %x %d %d' % (n, m, *(stick or (128, 128)))).split()[1])
    def tap(self, b, n=4, wait=8):
        self.run(n, b); self.run(wait)
    def draw(self, on): self.cmd('draw %d' % on); self.drawing = on
    def key(self, *names, n=4, wait=8):         # the keyboard and mouse (src/keys.c): these held for n v-blanks
        for k in names: self.cmd('key 1 ' + k)
        self.run(n)
        for k in names: self.cmd('key 0 ' + k)
        self.run(wait)
    # memory
    def addr(self, a):
        if isinstance(a, int): return a
        for p in ('', 'game__', 'single__', 'submain__'):
            if p + a in self.sym: return self.sym[p + a]
        raise KeyError(a)
    def rd(self, a, f):
        n = struct.calcsize('<' + f); r = struct.unpack('<' + f, os.pread(self.mem, n, self.addr(a)))
        return r[0] if len(r) == 1 else r
    def bytes(self, a, n): return os.pread(self.mem, n, self.addr(a))
    def w(self, a, f, *v): os.pwrite(self.mem, struct.pack('<' + f, *v), self.addr(a))
    def call(self, f, *args):
        w = []
        for x in args: w.append(struct.unpack('<I', struct.pack('<f', x))[0] if isinstance(x, float) else x & 0xffffffff)
        r = self.cmd('call %x ' % self.addr(f) + ' '.join('%x' % x for x in w)).split()
        v = int(r[1]); return (v - (1 << 32) if v >> 31 else v), float(r[2])
    # snapshots
    def snap(self, name=None):
        self.nsnap += 1; name = name or 's%d' % self.nsnap
        if name in self.snaps: self.drop(name)
        p = '%s/snap%d' % (self.dir, self.nsnap); os.mkfifo(p); fd = os.open(p, os.O_RDWR)
        self.pid = int(self.cmd('snap ' + p).split()[1]); os.close(self.mem); self.openmem()
        self.snaps[name] = (fd, self.vb); return name
    def back(self, name):
        fd, vb = self.snaps[name]
        if self.dead: os.kill(self.pid, 9); self.dead = False
        else:
            self.c.sendall(b'exit\n')
            for i in range(2000):           # until it is gone: else the new one might read that line
                try:
                    if open('/proc/%d/stat' % self.pid).read().rsplit(')', 1)[1].split()[0] in 'ZX': break
                except OSError: break
                time.sleep(.001)
        os.close(self.mem); os.write(fd, b'r'); self.pid = int(self.line().split()[1]); self.vb = vb; self.openmem()
        self.cmd('draw %d' % self.drawing)
    def drop(self, name):
        fd, _ = self.snaps.pop(name); os.write(fd, b'q')
    def shot(self, path, scale=None):
        if not self.drawing: self.draw(1); self.run(4); self.draw(0)
        self.cmd('shot /tmp/w/shot_%d.ppm' % os.getpid())
        from PIL import Image
        im = Image.open('/tmp/w/shot_%d.ppm' % os.getpid()); im = im.resize(scale or (640, 480)); im.save(path); return im
    def capture(self, path, n): self.cmd('capture %d %s' % (n, path))      # the next n v-blanks, for gsreplay
    def close(self):
        for n in list(self.snaps): self.drop(n)
        try: self.c.sendall(b'exit\n')
        except OSError: pass
        self.c.close()
