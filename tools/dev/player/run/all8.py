exec(open('/tmp/w/weapons.py').read(),globals())
def lo(): return [l.strip() for l in open('/tmp/w/g_%s/log'%NAME) if 'left out' in l or 'x87' in l or 'unimpl' in l]
def one8(ch):
    boots(1,ch); g.limit=time.time()+400; n=len(lo())
    for i in range(400):
        g.run(20)
        if g.vb>8300 and P.state()[0]==2 and any(t['act'][0]==1 and t['vis'] for t in P.things()): break
    P.wait(); own=[(x['i'],x['id'],x['n']) for x in P.items() if x['id']>=0x190 and x['owner']==1]; print('CHARACTER',ch,own,'hp',P.hp(),flush=True)
    g.w(P.me+0x544,'h',3000); g.snap('d0'); got={}
    # his own moves: aiming with each button, held, and running with it; then with each partner state
    for b in (('CROSS',),('SQUARE',),('TRIANGLE',),('CIRCLE',),('UP','CROSS'),('DOWN','CROSS'),('LEFT','CROSS')):
        for hold in (3,60):
            g.back('d0'); g.run(40,'R1'); g.run(hold,'R1',*b); s=set()
            for i in range(60): g.run(2,'R1'); s.add('%x/%x'%P.act()[:2])
            got[b,hold]=sorted(s)
    for b in (('SQUARE',),('CROSS','SQUARE'),('L1',),('L3',),('R2',)):
        g.back('d0'); g.run(4,*b); s=set()
        for i in range(60): g.run(2); s.add('%x/%x'%P.act()[:2])
        got[b,0]=sorted(s)
    print('  moves',sorted(set(sum(got.values(),[]))),flush=True)
    for i,id,cnt in own:
        g.back('d0')
        try:
            give(i); P.use(id); s=set()
            for k in range(60): g.run(3); s.add('%x/%x'%P.act()[:2])
            P.wait(200); g.run(40,'R1'); g.run(4,'R1','CIRCLE')
            for k in range(60): g.run(2,'R1'); s.add('%x/%x'%P.act()[:2])
            print('  item',id,'x%d'%cnt,'->',[x['n'] for x in P.items() if x['i']==i],'hand',P.hand()==i,sorted(s),flush=True)
        except (Stuck,StopIteration,Crash,Exception) as e: print('  item',id,repr(e)[:90],flush=True)
    m=lo()[n:]; print('  LOG',sorted(set(x[:90] for x in m)),flush=True)
