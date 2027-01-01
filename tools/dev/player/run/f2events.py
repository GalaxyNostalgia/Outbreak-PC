# events.py: a scenario's own events (the ones that start a cutscene or an ending) set off one by one from its start: tour(n, events)
EV={1:[33,34,35,54,55,58,59,60,61],2:[33,34,35,36,38,39],3:[33,43,39,44,40,41,34,38],4:[38,40,39,41]}
def quiet(f,*a):
    try: return f(*a)
    except BaseException as e:
        if 'Crash' in type(e).__name__: raise
        return repr(e)[:80]
def one(n,e,chain=False,vb=2600,pic=True):
    t0=g.vb; pics=[]; r0=P.room(); g.call('func_005433F0',e,1); last=None; idle=0
    for i in range(vb//50):
        g.run(50); s=(P.state()[0],P.room(),P.busy() if P.state()[0]==2 else None)
        if s!=last:
            print('   ',g.vb-t0,P.state(),P.room(),s[2],[round(v) for v in P.pos()],P.hp(),[hex(t['kind']) for t in P.things()][:8]); last=s
            if pic and len(pics)<4: g.draw(1); g.run(2); g.shot('/tmp/w/ev_%d_%d_%d.ppm'%(n,e,len(pics))); pics.append(1); g.draw(0)
        idle=idle+1 if s[0]==2 and not s[2] else 0
        if idle>16: break
    return s
def tour(n,evs=None,chain=False):
    for e in evs or EV[n]:
        if not chain: g.back('ev%d'%n)
        print('== scenario',n,'event',e)
        try: print('  end',one(n,e,chain))
        except BaseException as x:
            print('  !!',type(x).__name__,str(x)[:300])
            if chain: break
def scene(n):
    a=g.addr('D_0048FE70')+(n>>5)*4; g.w(a,'I',g.rd(a,'I')|1<<(n&31))
def ending(n,how,k0,vb=9000,every=450,most=6):   # how: ('s', bit) or ('e', event): the scenario's end, its results, until the title or vb frames
    g.back('ev%d'%n); how[0]=='s' and scene(how[1]); how[0]=='e' and g.call('func_005433F0',how[1],1)
    t0=g.vb; last=None; k=k0
    while g.vb-t0<vb:
        g.run(50); s=P.state()
        if s!=last: print('   ',g.vb-t0,s); last=s
        if (g.vb-t0)%every<50 and s[0]!=2 and k<k0+most: g.draw(1); g.run(2); shot(k); k+=1; g.draw(0)
        if (g.vb-t0)%150<50: g.run(4,'CIRCLE')
    return k
