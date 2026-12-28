# weapons.py: every weapon of a scenario fired in third person at an enemy on the crosshair and beside it: weapons(1, [0, 4, 11]) (server from save_c5).
NAME='w'
exec(open('/tmp/w/tpvis.py').read(),globals()); exec(open('/tmp/w/boots.py').read(),globals())
from PIL import Image
B=g.addr('D_003967D0')
def give(i):
    r=g.call('func_005C4900',P.me,0,0,i); g.call('func_005C1A60',P.me,i); g.w(B+i*60+0x28,'h',1); g.run(4); return r[0]
def weapon(id):
    for i in range(256):
        e=g.rd(B+i*60,'4b2H')
        if e[0] and e[5]==id: return i
def tryone(id,far=230):
    g.back('spot'); i=weapon(id); give(i); 
    try: ok=P.equip(id)
    except Exception as e: ok=repr(e)[:60]
    P.wait(); n=P.rounds()
    # a place with free sight, a target in it
    p=P.pos(); best=None
    for a in range(16):
        y=a*math.pi/8; q=(p[0]+math.sin(y)*far,p[1],p[2]+math.cos(y)*far)
        if P.line((p[0],p[2]),(q[0],q[2]),p[1]): best=(y,q); break
    if not best: print(id,'no room'); return
    y,q=best; T=[t for t in P.things() if t['hp']>0 and t['vis'] and t['act'][0]==1 and abs(t['pos'][1]-p[1])<60]; t=T[0]['a'] if T else None
    look3(y,0); g.w(P.me+0x92,'h',s16(int(y*32768/math.pi))); hp0=None
    def hold():             # on the crosshair's line
        f=g.rd(C3,'Ii3fi2f4f3fi9f'); a,d=f[16:19],f[19:22]; m=.0
        if t and cur[0]==0: qq=(a[0]+d[0]*(far+100),p[1],a[2]+d[2]*(far+100)); last[:]=qq
        if t: g.w(t+0x38,'3f',*last)
    cur=[0]; last=list(q)
    res=[]; pic=None
    for off in (0,.35):                  # at him, and well beside him
        cur[0]=off
        look3(y+off,-.05); 
        for k in range(20): hold(); look3(y+off,-.05); g.run(2,'R1')
        h0=g.rd(t+0x544,'h') if t else 0; n0=P.rounds(); acts=set(); ta=set()
        g.draw(1)
        for k in range(3): hold(); g.run(1,'R1','CIRCLE')
        for k in range(45):
            hold(); g.run(2,'R1'); acts.add(P.act()[:2]); t and ta.add(g.rd(t+8,'2B'))
            if off==0 and k==3: g.shot('/tmp/w/wp_%d_a.png'%id,(480,360))
            if off==0 and k==14: g.shot('/tmp/w/wp_%d_b.png'%id,(480,360))
        g.draw(0); res.append(('hp',h0,g.rd(t+0x544,'h') if t else 0,'rounds',n0,P.rounds(),sorted(acts),'its',sorted(ta)))
    print(id,'item',i,'equipped',ok,'hand',P.hand(),'aim gave yaw off %d'%s16(P.head()-int((y+.6)*32768/math.pi)),*res,flush=True)
def weapons(k,ids):
    if k==1:
        boots(1); third(1)
        for i in range(400):
            g.run(20)
            if g.vb>8300 and P.state()[0]==2 and any(t['act'][0]==1 and t['vis'] and abs(t['pos'][1]-P.pos()[1])<40 for t in P.things()): break
        P.menu() and g.tap('CROSS',4,40); g.run(200); T=[t for t in P.things() if t['hp']>0 and t['vis']]; look()
    else:
      for r in rooms(k):
        g.run(200); T=[t for t in P.things() if t['hp']>0 and t['vis'] and t['kind'] in (0,1,2,3,4,5)]
        if T: break
    print('room',P.room(),[(hex(t['kind']),t['hp']) for t in T]); [g.w(P.me+i*0x10E0+0x544,'h',3000) for i in range(3)]
    for i in range(20):
        if not P.busy(): break
        g.run(30)
    g.snap('spot')
    for id in ids:
        try: tryone(id)
        except Exception as e: print(id,repr(e)[:150],flush=True)
