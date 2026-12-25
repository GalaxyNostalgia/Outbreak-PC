# captour.py: captures (gsreplay's) of a scenario from the title on: tour(k). Its menus, opening, screens and the rooms its doors lead to,
# into /tmp/w/cap (they hold the game's pictures: not for the repo). Server from save_c5.
exec(open('/tmp/w/h.py').read(),globals())
import os
os.makedirs('/tmp/w/cap',exist_ok=True)
def cap(name,n=2):
    g.draw(1); g.run(6); g.capture('/tmp/w/cap/%s.gsc'%name,n); g.run(n+1); g.shot('/tmp/w/cap/%s.png'%name)
exec(open('/home/claude/outbreak-pc/tools/dev/player/scout.py').read(),globals())
LIMIT=100000; g.limit=0
def tour(k, rooms_max=60):
    # through the title with captures on the way
    g.draw(1); seq=[(1950,'START')]+[(x,'CIRCLE') for x in (2150,2350,2550,2750,2950)]+[(x,'START') for x in (3150,3200,3250,3300)]
    stops={400,1500,1900} if k==1 else set()
    pts=sorted([(a,0,b) for a,b in seq]+([(400,1,'logo'),(1500,1,'title1'),(1880,1,'title')] if k==1 else [])+[(a,1,'menu%d'%a) for a in (2100,2300,2500,2700,2900,3000,3140)])
    g.draw(0)
    off=0
    for at,kind,b in pts:
        at+=off
        if kind==1:
            if k==1 or at>2500: g.run(max(at-8-g.vb,1)); cap('s%d_%s'%(k,b))
            g.draw(0); continue
        if k>1 and at==2550 and not off: g.run(2540-g.vb); [g.tap('RIGHT',4,50) for i in range(k-1)]; off=54*(k-1)
        g.run(max(at-g.vb,1)); g.run(6,b)
    g.run(150)
    for i in range(400):
        if P.state()[0]==2 and not P.busy(): break
        if i%30==10: cap('s%d_open%d'%(k,i//30)); g.draw(0)
        g.run(20)
    g.run(60); print('play',g.vb,P.room(),P.state()); cap('s%d_start'%k)
    # screens in play
    s0=g.snap('scout0')
    for b,n in (('START','items'),('TRIANGLE','map'),('SELECT','options')):
        g.tap(b,4,60); cap('s%d_%s'%(k,n)); g.tap('CROSS',4,60); g.draw(0)
    g.back('scout0'); todo={}; 
    def exits():
        r=[]
        for z in P.zones():
            p=z['p']
            if z['kind'] in (0,1): r.append((p[1],z['kind'],p[2]))
            elif z['kind']==6 and p[3] in (4,5): r.append((p[6],6,p[7]|(0x80 if p[3]==4 else 0)))
        return r
    def add():
        for r,kd,i2 in exits():
            if 0<=r<256 and r not in todo: todo[r]=(kd,i2)
    add(); done={P.room()}
    while len(done)<rooms_max:
        r=next((q for q in todo if q not in done),None)
        if r is None: break
        done.add(r); kd,i2=todo[r]; g.back('scout0'); G=g.addr('D_0048BF60'); O=g.addr('D_00306590')
        g.w(G+0x35,'B',i2&0xff); g.w(G+0x37,'B',{0:1,1:2,6:4}[kd]); g.w(O+0x20,'2H',g.rd(O+0x1a,'H'),r); g.w(O+0x18,'B',1)
        try:
            for i in range(80):
                g.run(10)
                if P.room()==r and P.state()[0]==2: break
            g.run(40); add(); cap('s%d_r%02d'%(k,r)); 
            if r%3==0: g.run(150,'UP'); cap('s%d_r%02db'%(k,r))
            g.draw(0)
        except Exception as e: print('room',r,'bad',str(e)[:100])
    print('rooms',sorted(done))
