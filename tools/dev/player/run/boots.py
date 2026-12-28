# boots.py: into scenario k with the character ch to the right of Kevin: boots(k, ch).
exec(open('/tmp/w/captour2.py').read(),globals()); exec(open('/tmp/w/tp.py').read(),globals())
def boots(k,ch=0):          # scenario k, character ch to the right of Kevin
    g.draw(0); off=0
    seq=[(1950,'START')]+[(x,'CIRCLE') for x in (2150,2350,2550,2750,2950)]+[(x,'START') for x in (3150,3200,3250,3300)]
    for at,b in seq:
        if k>1 and at==2550: g.run(2540-g.vb); [g.tap('RIGHT',4,50) for i in range(k-1)]; off=54*(k-1)
        if ch and at==2750: g.run(max(2700+off-g.vb,1)); [g.tap('RIGHT',4,50) for i in range(ch)]; off+=54*ch
        g.run(max(at+off-g.vb,1)); g.run(6,b)
    g.run(150)
    for i in range(600):
        if P.state()[0]==2 and not P.busy(): break
        g.run(20)
    if P.menu(): g.tap('CROSS',4,40)
    g.run(60); print('play',k,g.vb,P.room(),'character',g.rd(P.me+0xb98,'B'))
