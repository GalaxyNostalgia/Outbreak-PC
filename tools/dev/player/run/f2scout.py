# f2scout.py (File 2's scout.py): looks at every room of a scenario from a snapshot (jumping from exit to exit), to plan the real way through it:
# its script (for rscr.py), zones, items, things and a picture, in /tmp/w/scout_NAME. Game data: keep it out of the repos.
import os, json, struct, io, contextlib
def scout(P, name, rooms=None, pics=True):
    g = P.g; out = '/tmp/w/scout_' + name; os.makedirs(out + '/rs', exist_ok=True)
    s0 = g.snap('scout0'); info = {}
    b = g.rd('D_00805840', '2I'); links = [g.rd(b[1] + 12 * i, '3bx1bxbxbxh') for i in range(b[0])]
    todo = {}
    def add(ex):
        for r, kind, id2 in ex:
            if 0 <= r < 256 and r not in todo: todo[r] = (kind, id2)
    def exits():
        r = []
        for z in P.zones():
            p = z['p']
            if z['kind'] in (0, 1): r.append((p[1], z['kind'], p[2]))
            elif z['kind'] == 6 and p[3] in (4, 5): r.append((p[6], 6, p[7] | (0x80 if p[3] == 4 else 0)))
        return r
    def note():
        r = P.room(); o = io.StringIO()
        with contextlib.redirect_stdout(o): P.look()
        ex = exits(); info[r] = dict(exits=ex); open('%s/room_%d.txt' % (out, r), 'w').write(o.getvalue())
        s = g.rd(g.addr('D_003137A0') + 0x64, 'I'); lo = s - 0x18000; d = b''
        for a in range(lo, s + 0x18000, 0x1000):
            try: d += g.bytes(a, 0x1000).ljust(0x1000, b'\0')
            except OSError: d += bytes(0x1000)
        open('%s/rs/room_%d.bin' % (out, r), 'wb').write(struct.pack('<2I', s, lo) + d)
        if pics: g.shot('%s/room_%d.png' % (out, r), (480, 360))
        add(ex); return r
    note(); done = {P.room()}
    if rooms:
        for r in rooms: todo.setdefault(r, (0, 0))
    bad = []
    while True:
        r = next((k for k in todo if k not in done), None)
        if r is None: break
        done.add(r); kind, id2 = todo[r]; g.back('scout0')
        G = g.addr('D_004912A0'); O = g.addr('D_003137A0')
        g.w(G + 0x35, 'B', id2 & 0xff); g.w(G + 0x37, 'B', {0: 1, 1: 2, 6: 4}[kind]); g.w(O + 0x20, '2H', g.rd(O + 0x1a, 'H'), r); g.w(O + 0x18, 'B', 1)
        try:
            for i in range(80):
                g.run(10)
                if P.room() == r and P.state()[0] == 2: break
            g.run(40); note()
        except Exception as e:
            bad.append((r, str(e)[:200])); print('room', r, 'bad:', str(e)[:200])
    try: g.back('scout0')
    except Exception as e: print(e)
    json.dump(dict(info=info, links=links, bad=bad), open(out + '/map.json', 'w'))
    print(len(info), 'rooms', sorted(info), 'bad', [x[0] for x in bad], 'not reached', sorted(set(todo) - set(info)))
    for r in sorted(info) if not pics else []: print(r, '->', [(e[0], 'door ladder - - - - hole'.split()[e[1]] + str(e[2])) for e in info[r]['exits']])
    return info, bad
