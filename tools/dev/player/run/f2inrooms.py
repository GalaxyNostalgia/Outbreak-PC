# inrooms.py: the random player in every room of a scenario in turn (jumping there, as scout does): rooms(n, seconds each, seed)
def jump(r,kind,id2):
    G=g.addr('D_004912A0'); O=g.addr('D_003137A0')
    g.w(G+0x35,'B',id2&0xff); g.w(G+0x37,'B',{0:1,1:2,6:4}[kind]); g.w(O+0x20,'2H',g.rd(O+0x1a,'H'),r); g.w(O+0x18,'B',1)
    for i in range(80):
        g.run(10)
        if P.room()==r and P.state()[0]==2: break
    for i in range(60):
        if not P.busy(): break
        g.run(20) if i%3 else g.tap('CROSS',4,10)
def inrooms(n,each=25,seed=1,only=None):
    import json
    m=json.load(open('/tmp/w/scout_f2_%d/map.json'%n)); how={}
    for r,v in m['info'].items():
        for e in v['exits']: how.setdefault(e[0],(e[1],e[2]))
    c=collections.Counter(); found={}
    for r in sorted(int(k) for k in m['info']):
        if only and r not in only: continue
        random.seed(seed*1000+r); g.back('s%d'%n); STUCK[0]=0
        try:
            if r in how: jump(r,*how[r])
            P.on3(bool(seed%2)); last='in%d'%n; g.snap(last); t=time.time(); k=0; v=g.vb; seen=set()
            while time.time()-t<each:
                w=turn1(); c[w]+=1; k+=1; seen.add(P.room()); f=P.foes(3000); found.setdefault(r,0); found[r]=max(found[r],len(f))
                if w=='waits' and P.hp()<=0: break
                if k%8==0 and P.hp()>0 and P.state()[0]==2: g.snap(last)
        except BaseException as e:
            if 'Crash' in type(e).__name__:
                kn='crash%d'%(len(KEPT)+1); KEPT[kn]=list(REC)
                if last in g.snaps: g.snaps[kn]=g.snaps.pop(last)
                print('CRASH',kn,'scenario',n,'room',r,str(e)[:500])
            elif 'busy' in str(e): print('STUCK room',r,P.act(),P.msg(),P.menu(),P.state(),P.pos()); g.snap('stuck%d_%d'%(n,r))
            else: print('room',r,repr(e)[:160])
    print('scenario',n,dict(c)); print(' enemies seen by room',found)
