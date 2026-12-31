"""f2.py: the player for File 2. Writes game.py and play.py with File 2's names and offsets to /tmp/w/f2play, and starts from there:
    python3 tools/dev/player/f2.py            (after gen_f2src.py; build with -DOUTBREAK_GAME=f2 -DOUTBREAK_REMOTE=ON)
    F2EXE=/path/outbreak-f2 python3 /tmp/w/f2play/play.py serve NAME SAVE,  /tmp/w/f2play/play.py do NAME - < x.py"""
import re, sys, json, pathlib
R = pathlib.Path(__file__).resolve().parents[3]; D = R.parent / 'outbreak-decomp'; O = pathlib.Path('/tmp/w/f2play'); O.mkdir(parents=True, exist_ok=True)
C = D / 'config/SLPM_656.92'; names = {}
for t in ('netaq', 'demo', 'single', 'game', 'submain', 'main'):
    for f in ('map', 'shared'):
        for l in (C / f'{t}.{f}.txt').read_text().splitlines():
            q = l.split()
            if len(q) == 3 and q[1] == '=': names[q[0]] = 'D_%08X' % int(q[2], 16)
            elif len(q) > 1 and q[0].startswith('func_') and q[1].startswith('func_'): names[q[0]] = q[1]
moved = [(int(q[1], 16), int(q[2], 16)) for q in (l.split() for l in (C / 'moved.txt').read_text().splitlines()) if q and q[0] == 'char']
def off(m):
    a = int(m[1], 16); d = 0
    if a == 0x10E0: return '0x1100'
    if not 0x524 <= a < 0x10E0: return m[0]
    for s, by in moved:
        if a >= s: d = by
    return hex(a + d)
for f in ('game.py', 'play.py', 'wander.py'):
    s = (R / 'tools/dev/player' / f).read_text(); lost = set()
    def name(m):
        if m[0] not in names: lost.add(m[0]); return m[0]
        return names[m[0]]
    s = re.sub(r'\b(?:D|func)_[0-9A-F]{8}\b', name, s)
    if f != 'game.py': s = re.sub(r'\b0x([0-9A-Fa-f]{3,4})\b', lambda m: off([m[0], m[1]]) if 0x524 <= int(m[1], 16) <= 0x10E0 else m[0], s)
    s = s.replace("PC + '/build/trace32/outbreak-f1'", "os.environ.get('F2EXE', '/tmp/w/win/bl/outbreak-f2')").replace("'/f1disc'", "'/f2disc'").replace("os.path.dirname(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))))", repr(str(R)))
    # (File 2's training messages: he waits for the button)
    s = s.replace(" or a[1] > 11 and a[1] not in", " or self.g.rd(self.g.addr('D_0048FE70') + 0x298, 'B') or a[1] > 11 and a[1] not in")
    (O / f).write_text(s)
    if lost: print(f, 'no place in File 2:', sorted(lost))
