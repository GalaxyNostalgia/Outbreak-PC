# captour2.py: the same of any rooms, standing in them and after a walk: tour(4,[(35,0),(33,0)]), into /tmp/w/cap3.
exec(open('/tmp/w/h.py').read(),globals()); LIMIT=100000; g.limit=0
import os; os.makedirs('/tmp/w/cap3',exist_ok=True)
def cap(name,n=4):
    g.draw(1); g.run(6); g.capture('/tmp/w/cap3/%s.gsc'%name,n); g.run(n+1); g.shot('/tmp/w/cap3/%s.png'%name); g.draw(0)
def tour(k,rooms):
    boot2(k); s0=g.snap('t0'); bad=[]
    for r,id2 in rooms:
        try: g.back('t0')
        except Exception as e: print(e); break
        G=g.addr('D_0048BF60'); O=g.addr('D_00306590')
        g.w(G+0x35,'B',id2); g.w(G+0x37,'B',1); g.w(O+0x20,'2H',g.rd(O+0x1a,'H'),r); g.w(O+0x18,'B',1)
        try:
            for i in range(80):
                g.run(10)
                if P.room()==r and P.state()[0]==2: break
            g.run(200); cap('s%d_r%02d'%(k,r)); g.run(120,'UP'); g.run(30,'RIGHT'); g.run(100,'UP'); cap('s%d_r%02db'%(k,r))
        except Exception as e: bad.append((r,str(e)[:60]))
    print('bad',bad)
def boot2(k):
    g.draw(0); off=0
    seq=[(1950,'START')]+[(x,'CIRCLE') for x in (2150,2350,2550,2750,2950)]+[(x,'START') for x in (3150,3200,3250,3300)]
    for at,b in seq:
        if k>1 and at==2550: g.run(2540-g.vb); [g.tap('RIGHT',4,50) for i in range(k-1)]; off=54*(k-1)
        g.run(max(at+off-g.vb,1)); g.run(6,b)
    g.run(150)
    for i in range(600):
        if P.state()[0]==2 and not P.busy(): break
        g.run(20)
    g.run(60); print('play',k,g.vb,P.room())
