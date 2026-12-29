# outline.py: third person, aimed with the mouse: shots at points of an enemy's drawn outline, where it stands (walls and ceilings too).
# kinds(k, want): every kind of scenario k, all its groups on (allon.py); NAME: the server's
exec(open('/tmp/w/allon.py').read(),globals())
F=240/math.tan(math.radians(21)); SHOW=[0]; GONE=[0]; HOLD=[]; FREE=[0]; DONE={}; W_,H_=640,480
def own45():                     # Kevin's own gun, loaded
    P.equip(); P.wait(); i=P.hand(); g.w(B+i*60+0x24,'h',7); return g.rd(B+i*60+6,'H'),P.rounds()
def balls(t):
    n=g.rd(t+0x1e0,'B'); a=g.rd(t+0x1dc,'I'); return [g.rd(a+12*i,'3f') for i in range(n)] if n and a else []
def aimpt(t,q0,T,n,*bt):         # the crosshair on the point T of the room; the enemy is held at its place
    for i in range(n):
        g.w(t+0x38,'3f',*q0); a=g.rd(C3+64,'3f')
        if SHOW[0]: g.w(t+1,'B',1)
        if HOLD and not bt and not FREE[0]: g.w(t+8,'4B',*HOLD[0])
        if bt: FREE[0]=1
        d=[T[j]-a[j] for j in range(3)]
        look3(math.atan2(d[0],d[2]),math.atan2(d[1],math.hypot(d[0],d[2]))); g.run(2,'R1',*bt)
def shot_(f): g.draw(1); g.run(6,'R1'); g.shot(f,(W_,H_)); g.draw(0); return np.asarray(Image.open(f).convert('RGB')).astype(np.int16)
_b2=g.back
def back2(*a,**k): FREE[0]=0; return _b2(*a,**k)
g.back=back2
def pair(snap,t,q0):
    g.back(snap); a=shot_('/tmp/w/ol_%s_a.png'%NAME); g.back(snap); g.w(t+1,'B',0) if GONE[0] else g.w(t+0x38,'3f',q0[0],q0[1]-6000.,q0[2]); b=shot_('/tmp/w/ol_%s_b.png'%NAME); return np.abs(a-b).max(2)>3
def places(q):                   # where he could stand to see the point q (those with a free way to it first)
    N=[n for n in P.flood() if 150<math.dist(n[:3],q)<650 and abs(n[1]-q[1])<450]; N.sort(key=lambda n:abs(math.dist(n[:3],q)-280)); r=[]
    for n in N:
        if all(math.dist(n[:3],m[:3])>80 for m in r): r.append(n)
        if len(r)>=10: break
    return sorted(r,key=lambda n:not P.line((n[0],n[2]),(q[0],q[2]),n[1]))
def clean(t):
    for x in P.things():
        if x['a']!=t and x['kind']<0x3C: g.w(x['a']+0x38,'3f',P.pos()[0],P.pos()[1]-6000.,P.pos()[2])
    for i in range(4):
        o=g.addr('D_00476DD0')+i*0x10E0
        if o!=P.me: g.w(o+0x38,'3f',P.pos()[0]+4000,P.pos()[1]-6000,P.pos()[2]); g.w(o,'b',0)
def survey(k,r,x,N=40,force=None,only=None):
    t=x['a']; own45(); q0=g.rd(t+0x38,'3f'); B_=balls(t); HOLD[:]=[tuple(force or x['act'])]
    if not B_: return 'no balls'
    c=[sum(b[j] for b in B_)/len(B_) for j in range(3)]; g.snap('pre'); why='no place to see it from'
    places_=only or places(c)
    for n in places_:
        g.back('pre'); g.w(P.me+0x38,'3f',*n[:3]); g.w(P.me+0x544,'h',3000); clean(t); g.w(t+0x544,'h',9000); g.w('g_by_pad','i',0); P.on3(); put(**NORMAL)
        if force: g.w(t+8,'4B',*force)
        look3(math.atan2(c[0]-n[0],c[2]-n[2]),0); g.w(P.me+0x92,'h',s16(int(math.atan2(c[0]-n[0],c[2]-n[2])*32768/math.pi))); aimpt(t,q0,c,26); 
        if P.act()[1] not in (0,1) and P.act()[0]!=2: why='he cannot aim there'; continue
        c2=balls(t); c2=[sum(b[j] for b in c2)/len(c2) for j in range(3)]; aimpt(t,q0,c2,6); g.snap('aim0'); m=pair('aim0',t,q0)
        if m.sum()<250: why='not seen (%d pixels)'%m.sum(); continue
        if P.act()[0]!=2: why='he cannot aim there %s'%(P.act(),); continue
        # can it be hit at all? each ball, with the original's help
        ok=False
        g.back('aim0'); bs=balls(t)[:4]
        for b in bs:
            g.back('aim0'); g.w('g_by_pad','i',1); aimpt(t,q0,b,6); h0=g.rd(t+0x544,'h'); aimpt(t,q0,b,2,'CIRCLE'); aimpt(t,q0,b,14); ok=ok or g.rd(t+0x544,'h')<h0
        if not ok: why='nothing hits it as it is (act %s)'%(x['act'],); continue
        g.back('aim0'); f=g.rd(C3+64,'6f'); at,ah=f[:3],f[3:]; dep=sum((c2[j]-at[j])*ah[j] for j in range(3)); yaw=math.atan2(ah[0],ah[2]); rt=(-math.cos(yaw),0,math.sin(yaw)); up=[ah[1]*rt[2]*0-ah[1]*math.sin(yaw),math.hypot(ah[0],ah[2]),-ah[1]*math.cos(yaw)]
        ys,xs=np.nonzero(m); rnd=random.Random(1); pick=[rnd.randrange(len(xs)) for _ in range(N)]; T={}; miss=[]
        for i in pick:
            u,v=(xs[i]-W_/2)/F*dep,-(ys[i]-H_/2)/F*dep; pt=[at[j]+ah[j]*dep+rt[j]*u+up[j]*v for j in range(3)]
            g.back('aim0'); aimpt(t,q0,pt,7); g.snap('aim'); d=pair('aim',t,q0); on=int(d[H_//2-2:H_//2+2,W_//2-2:W_//2+2].sum())>=10
            g.back('aim'); h0=g.rd(t+0x544,'h'); aimpt(t,q0,pt,2,'CIRCLE'); aimpt(t,q0,pt,14); hit=g.rd(t+0x544,'h')<h0; T[on,hit]=T.get((on,hit),0)+1
            if on and not hit: miss.append((int(xs[i]),int(ys[i])))
        im=Image.open('/tmp/w/ol_%s_a.png'%NAME) if 0 else None
        g.back('aim0'); a=shot_('/tmp/w/ol_%s_a.png'%NAME); np.save('/tmp/w/ol_%d_%02x.npy'%(k,x['kind']),dict(pic=a.astype(np.uint8),mask=m,miss=miss,all=[(int(xs[i]),int(ys[i])) for i in pick]),allow_pickle=True)
        on=T.get((True,True),0)+T.get((True,False),0)
        print('scenario %d room %d kind %02x act %s dist %d balls %d: on it %d, hit %d, NOT hit %d (beside it: hit %d, not %d)'%(k,r,x['kind'],x['act'],dep,len(B_),on,T.get((True,True),0),T.get((True,False),0),T.get((False,True),0),T.get((False,False),0)),flush=True); return None
    return why+' (%d places)'%len(places_)
def kinds(k,want=None,skip=(),tries=3,force=None):
    bad={}
    for r in rooms(k):
        try:
            g.run(40); T=[x for x in P.things() if x['kind']<0x3C and x['kind'] not in DONE and x['kind'] not in skip and (want is None or x['kind'] in want)]
            if not T or P.state()[0]!=2: continue
            g.snap('here')
            for x in T:
                if x['kind'] in DONE or bad.get((r,x['kind']),0)>=tries: continue
                g.back('here'); w=survey(k,r,x,force=force)
                if w is None: DONE[x['kind']]=1
                else: bad[r,x['kind']]=bad.get((r,x['kind']),0)+1; print('  (scenario %d room %d kind %02x act %s: %s)'%(k,r,x['kind'],x['act'],w),flush=True)
        except (Stuck,StopIteration,Crash) as e: print('room',r,repr(e)[:160],flush=True)
def jump(k,r,spot=0,kd=0):       # straight into a room, all enemy groups on
    if 't0' in g.snaps: g.back('t0')
    else: boot2(k); third(1); g.snap('t0'); groups()
    P.menu() and g.tap('CROSS',4,40); G=g.addr('D_0048BF60'); O=g.addr('D_00306590')
    g.w(G+0x35,'B',spot); g.w(G+0x37,'B',{0:1,1:2,6:4}[kd]); g.w(O+0x20,'2H',g.rd(O+0x1a,'H'),r); g.w(O+0x18,'B',1)
    for i in range(80):
        g.run(10)
        if P.room()==r and P.state()[0]==2: break
    g.run(100); groups()

def one_room(k,rs,want,force=None,tries=2):    # kinds of enemies in the rooms rs
    for r in rs:
        try: jump(k,r)
        except (Stuck,Crash,StopIteration) as e: print('room',r,repr(e)[:160],flush=True); continue
        if P.room()!=r: print('not in room',r,P.room()); continue
        P.wait(600,False); T=[x for x in P.things() if x['kind'] in want]; T.sort(key=lambda x:-x['vis']); g.snap('here'); n={}
        print('room',r,[('%02x'%x['kind'],x['hp'],x['vis'],x['act']) for x in T],flush=True)
        for x in T:
            q=x['kind']
            if (r,q) in DONE or n.get(q,0)>=tries: continue
            for f in (None,force) if force else (None,):
                g.back('here')
                try: w=survey(k,r,x,force=f)
                except (Stuck,Crash,StopIteration) as e: w=repr(e)[:160]
                if w is None: DONE[r,q]=1; break
                print('  (scenario %d room %d kind %02x act %s%s: %s)'%(k,r,q,x['act'],' forced' if f else '',w),flush=True)
            n[q]=n.get(q,0)+1

def bring(k,r,want,act=(1,0,0,0),on=None,far=250,tries=3,N=40):       # the same, but the enemy is brought before him, to the ground
    if on is not None: GROUPS[0]=on
    try: jump(k,r)
    except (Stuck,Crash,StopIteration) as e: print('room',r,repr(e)[:200],flush=True); return
    P.wait(600,False); print('room',r,P.room(),[('%02x'%x['kind'],x['hp'],x['vis'],x['act']) for x in P.things() if x['kind']<0x3c],flush=True)
    if P.room()!=r: return
    g.snap('here'); p=P.pos(); L=[n for n in P.flood() if abs(n[1]-p[1])<40 and 170<math.dist(n[:3],p)<420 and P.line((p[0],p[2]),(n[0],n[2]),p[1])]; L.sort(key=lambda n:abs(math.dist(n[:3],p)-far))
    if not L: print('  no room before him'); return
    for q in want:
        done=False
        for x in [x for x in P.things() if x['kind']==q][:2]:
            for n in L[:1]+L[len(L)//2:len(L)//2+1]+L[-1:]:
                if done: break
                g.back('here'); t=x['a']; SHOW[0]=1; g.w(t+1,'B',1); g.w(t+8,'4B',*act); at=n[:3]
                for i in range(20): g.w(t+0x38,'3f',*at); g.w(t+1,'B',1); g.run(2)
                y=dict(x,act=act,pos=at)
                try: w=survey(k,r,y,N=N,force=act,only=[(*p,)])
                except (Stuck,Crash,StopIteration) as e: w=repr(e)[:160]
                if w is None: done=True
                else: print('  (scenario %d room %d kind %02x brought: %s)'%(k,r,q,w),flush=True)
    SHOW[0]=0
def spots(k,r,n=5):              # the entrance of a room from which most can be reached
    best=None
    for s in range(n):
        try: jump(k,r,s)
        except (Stuck,Crash,StopIteration) as e: continue
        if P.room()==r and P.state()[0]==2:
            q=len(P.flood()); print('  entrance',s,'places',q,[int(v) for v in P.pos()],flush=True)
            if best is None or q>best[0]: best=(q,s)
    return best[1] if best else 0
def at_spot(k,r,want,on=None):
    global jump
    if on is not None: GROUPS[0]=on
    s=spots(k,r); j=jump; jump=lambda k,r,spot=0,kd=0: j(k,r,s)
    try: one_room(k,(r,),want,force=(1,0,0,0))
    finally: jump=j
def here_or_brought(k,want,on=None,N=40):     # a tour (rooms() finds the doors): where one of these is, as it stands, else brought before him
    if on is not None: GROUPS[0]=on
    for r in rooms(k):
        T=[x for x in P.things() if x['kind'] in want and x['kind'] not in DONE]
        if not T or P.state()[0]!=2: continue
        P.wait(400,False); g.snap('here'); p=P.pos(); fl=P.flood(); print('room',r,'places',len(fl),'me',[int(v) for v in p],[('%02x'%x['kind'],x['act'],[int(v) for v in x['pos']]) for x in T],flush=True)
        L=[n for n in fl if abs(n[1]-p[1])<60 and 170<math.dist(n[:3],p)<500 and P.line((p[0],p[2]),(n[0],n[2]),p[1])]; L.sort(key=lambda n:-math.dist(n[:3],p))
        for x in T:
            q=x['kind']
            if q in DONE: continue
            g.back('here'); SHOW[0]=0
            try: w=survey(k,r,x,N=N)
            except (Stuck,Crash,StopIteration) as e: w=repr(e)[:160]
            if w is None: DONE[q]=1; continue
            print('  %02x as it stands: %s'%(q,w),flush=True)
            for n in (L[:1]+L[len(L)//2:len(L)//2+1]):
                g.back('here'); t=x['a']; SHOW[0]=1; at=n[:3]; g.w(t+8,'4B',1,0,0,0)
                for i in range(20): g.w(t+0x38,'3f',*at); g.w(t+1,'B',1); g.run(2)
                try: w=survey(k,r,dict(x,act=(1,0,0,0),pos=at),N=N,force=(1,0,0,0),only=[tuple(p)])
                except (Stuck,Crash,StopIteration) as e: w=repr(e)[:160]
                if w is None: DONE[q]=1; break
                print('  %02x brought: %s'%(q,w),flush=True)
            SHOW[0]=0
def boss(k,want,room,acts,on=None,N=50):      # as it stands, held in one of these actions; else brought before him in it
    if on is not None: GROUPS[0]=on
    for r in rooms(k):
        if r!=room: continue
        GONE[0]=1; P.wait(400,False); g.snap('here'); p=P.pos()
        for act in acts:
            for br in (0,1,2):
                g.back('here'); x=[x for x in P.things() if x['kind']==want][0]; t=x['a']; SHOW[0]=1; g.w(t+8,'4B',*act); only=None; at=x['pos']
                if br:
                    L=[n for n in P.flood() if abs(n[1]-p[1])<60 and 200<math.dist(n[:3],p)<650 and P.line((p[0],p[2]),(n[0],n[2]),p[1])]; L.sort(key=lambda n:-math.dist(n[:3],p))
                    if not L: continue
                    at=L[0 if br==1 else len(L)//2][:3]; only=[tuple(p)]
                for i in range(20): g.w(t+0x38,'3f',*at); g.w(t+1,'B',1); g.run(2)
                try: w=survey(k,r,dict(x,act=act,pos=at),N=N,force=act,only=only)
                except (Stuck,Crash,StopIteration) as e: w=repr(e)[:160]
                if w is None: return
                print('  %02x %s brought %d: %s'%(want,act,br,w),flush=True)
        return
