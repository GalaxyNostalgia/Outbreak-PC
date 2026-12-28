# mates.py: how the partners behave. follow(n): our player goes through a few rooms: how much of the time is each partner with him, how soon does one come;
# calls(n): each call, from the same places: who does it, how soon he is near
SA=g.addr('settings')
def improve(k,on): g.w(SA+36+4*k,'i',on)
def q(i): return P.me+i*0x10E0
def alive(i): return g.rd(q(i),'b')
def room(i): return g.rd(q(i)+0x1e2,'H')
def far(i): return math.dist(P.pos(),g.rd(q(i)+0x38,'3f')) if room(i)==P.room() else 9999
def step(i): return g.rd(q(i)+0xff4,'B')
def key(k): g.cmd('key 1 %s'%k); g.run(8); g.cmd('key 0 %s'%k)
W=(1,2)
def follow(snap,ways,n,stay=1500):
    tot=0; w={i:0 for i in W}; come=[]; never=0
    for s in range(n):
        g.back(snap); g.run(1+37*s)
        for r in ways:
            h=P.room()
            try: P.door(r)
            except Exception as e: print('   ',repr(e)[:80]); break
            t0=g.vb; got={}
            while g.vb-t0<stay:
                g.run(30); tot+=1
                for i in W:
                    if alive(i) and room(i)==P.room():
                        w[i]+=1; got.setdefault(i,g.vb-t0)
                if P.hp()<=0: break
            for i in W: come.append(got[i]) if i in got else None; never+=i not in got
    come.sort(); print('with him %s%%, came %d times (half of them within %.1f s), not at all %d'%([round(100*w[i]/max(tot,1)) for i in W],len(come),come[len(come)//2]/60 if come else 0,never),flush=True)
def calls(snap,n,ks=('1','2','3','5'),wait=600):
    for k in ks:
        r=[]
        for s in range(n):
            g.back(snap); g.run(1+53*s); 
            a={i:(round(far(i)),step(i)) for i in W}; key(k); t0=g.vb; near={}; steps={i:set() for i in W}
            m={i:0 for i in W}
            while g.vb-t0<wait:
                g.run(10)
                for i in W:
                    steps[i].add(step(i)); m[i]+=1 if step(i) in (1,) else 0
                    if far(i)<300 and i not in near: near[i]=g.vb-t0
            r.append((a,{i:near.get(i,-1) for i in W},{i:sorted(steps[i]) for i in W}))
        good=[x[1][i] for x in r for i in W if x[1][i]>=0 and x[0][i][0]>=300]; al=[1 for x in r for i in W if x[0][i][0]>=300]
        print('key',k,'near within 10 s: %d of %d not near before'%(len(good),len(al)),'half in %.1f s'%(sorted(good)[len(good)//2]/60 if good else 0),'| step 3 taken',sum(3 in x[2][i] for x in r for i in W),'step 1',sum(1 in x[2][i] for x in r for i in W),'of',len(r)*2,flush=True)
