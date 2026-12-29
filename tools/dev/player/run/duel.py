# duel.py: a boss shot to its end in third person, aimed with the mouse, by a player who keeps his distance; his health and rounds are filled up
def duel(k,room,kind,far=520,near=300,most=160,secs=400,done=None):
    r=room; jump(k,room)
    if P.room()!=room: print('no room',room,P.room()); return
    if not any(t['kind']==kind for t in P.things()): print('room',room,'without it',[hex(t['kind']) for t in P.things()]); return
    g.limit=time.time()+secs; P.on3(); put(**NORMAL); g.w('g_by_pad','i',0); it=lambda: next((t for t in P.things() if t['kind']==kind),None)
    for i in range(700):            # (its entrance scene)
        g.w(P.me+0x544,'h',3000); g.run(10)
        if P.state()[0]==2 and not P.busy() and g.rd('D_0048BF88','B')==0 and i>20: break
    if not it(): print('it left'); return
    t=it(); print('duel: scenario',k,'room',r,'kind %02x'%kind,'hp',t and t['hp'],'after',i*10,flush=True); fired=hurt=0; h0=t['hp']; v0=g.vb; seen={}; free=[]
    for i in range(4000):
        t=it()
        if P.state()[0]!=2: print('state',P.state()); break
        if not t or t['hp']<=0: break
        if fired>=most: break
        g.w(P.me+0x544,'h',3000); g.w(P.me+0xBAC,'I',0); seen[t['act'][:2]]=seen.get(t['act'][:2],0)+1
        if P.held(): P.shake(); continue
        if P.rounds()<=0 or P.hand()!=P.gun():
            g.w(B+P.gun()*60+0x24,'h',7)
            if P.hand()!=P.gun(): P.equip()
        p=P.pos(); q=t['pos']; d=math.hypot(p[0]-q[0],p[2]-q[2]); sees=P.clear(p,q) if hasattr(P,'clear') else True
        if d<near or d>850 or not sees:
            N=[n for n in P.flood() if near+60<math.hypot(n[0]-q[0],n[2]-q[2])<800 and abs(n[1]-p[1])<200 and P.clear(n[:3],q)]
            if N:
                n=min(N,key=lambda n: abs(math.hypot(n[0]-q[0],n[2]-q[2])-far)*.4+math.hypot(n[0]-p[0],n[2]-p[2])*.6)
                try: P.go(n[0],n[2],near=60,fear=0,tries=1,limit=200)
                except Stuck: pass
                if d<near and i%3: continue
        h=t['hp']; r0=P.rounds(); P.shoot(t,1,1000); f=r0-P.rounds()
        if f>0: fired+=f; x=g.rd(t['a']+0x544,'h'); hurt+=x<h; x>=h and free.append((t['act'],int(math.dist(P.pos(),g.rd(t['a']+0x38,'3f')))))
        else: g.run(6)
    t=it(); print('  fired',fired,'that hurt',hurt,'hp',h0,'->',t and t['hp'],'act',t and t['act'],'state',P.state(),'v-blanks',g.vb-v0,'misses',free[:12],'its acts',seen,flush=True); return t
