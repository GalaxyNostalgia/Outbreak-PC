# plan.py NAME [rooms]: what scout.py found, short: each room's exits with their keys, key items lying about, the places where items or
# hands do something, and the jobs its script starts. Game data: keep the output out of the repos.
import sys, re, json, subprocess, os
n = sys.argv[1]; D = '/tmp/w/scout_%s/' % n; m = json.load(open(D + 'map.json'))
want = [int(x) for x in sys.argv[2].split(',')] if len(sys.argv) > 2 else sorted(int(k) for k in m['info'])
for r in want:
    print('== room', r)
    for l in open(D + 'room_%d.txt' % r):
        t = l.split()
        if l.startswith('  item') and 'owner 0' in l: print('  ', l.strip())
        elif l.startswith('  thing'): print('  ', l.strip())
        elif l.startswith('  zone'):
            k = int(re.search(r' k(\w\w) ', l)[1], 16); p = l[l.index(']') if ']' in l else 0:]; p = re.sub(r'.*?y\([^)]*\) ', '', l).split()
            at = re.search(r'\((-?\d+),(-?\d+)\) (\S+)', l).group(0); on = re.search(r'on\d', l)[0]
            if k == 0: print('   door%s -> room %s (its %s) %s %s key %s dir %s' % (p[0], p[1], p[2], at, on, p[11], p[6]))
            elif k == 1: print('   ladder%s -> room %s (its %s) %s %s' % (p[0], p[1], p[2], at, on), p[3:])
            elif k == 2: print('   inner door%s %s %s key %s' % (p[0], at, on, p[11]))
            elif k == 4: print('   USE flag %s item %s how %s item2 %s who %s,%s msg %s %s %s' % (p[0], p[2], p[3], p[5], p[6], p[7], p[10], at, on))
            elif k in (6, 7, 8, 9, 10, 11, 12, 13, 0x86): print('   k%02x %s %s' % (k, at, on), p)
    o = subprocess.run([sys.executable, os.path.dirname(os.path.abspath(__file__)) + '/../session/rscr.py', str(r), 'D0', 'D1', '50', 'D2', 'D3'], env=dict(os.environ, RS=D + 'rs'), capture_output=True, text=True).stdout
    for l in o.split('\n'):
        if l.strip() and 'routine' not in l: print('   S', re.sub(r'/\*.*', '', l).strip())
