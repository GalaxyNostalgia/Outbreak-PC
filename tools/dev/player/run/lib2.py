exec(open('/tmp/w/h.py').read(),globals()); LIMIT=1000
exec(open('/tmp/w/boot2.py').read(),globals())
G=g.addr('D_0048BF60'); O=g.addr('D_00306590')
def warp(r,kind=0,id2=0):
    g.w(G+0x35,'B',id2&0xff); g.w(G+0x37,'B',{0:1,1:2,6:4}[kind]); g.w(O+0x20,'2H',g.rd(O+0x1a,'H'),r); g.w(O+0x18,'B',1)
    for i in range(100):
        g.run(10)
        if P.state()==(2,0) and P.room()==r: break
    g.run(60)
