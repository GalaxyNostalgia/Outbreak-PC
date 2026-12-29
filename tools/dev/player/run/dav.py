exec(open('/tmp/w/weapons.py').read(),globals())
def dav():
    boots(1,4); g.limit=time.time()+220
    P.on3(False)
    for i in range(400):
        g.run(20)
        if g.vb>8300 and P.state()[0]==2 and any(t['act'][0]==1 and t['vis'] and abs(t['pos'][1]-P.pos()[1])<40 for t in P.things()): break
    P.wait(); print('character kind',g.rd(P.me+0xAB9,'B'),g.rd(P.me+0xB98,'B'),'slots',P.slots(),[(x['id'],x['n'],x['owner']) for x in P.items() if x['id']>=0x190])
    g.snap('d0')
    for b in ('TRIANGLE','SQUARE','CROSS','CIRCLE'):
        g.back('d0'); g.run(40,'R1'); g.run(3,'R1',b); s=set()
        for i in range(30): g.run(2,'R1'); s.add(P.act()[:2])
        print(b,sorted(s))
dav()
