exec(open('/home/claude/outbreak-pc/tools/dev/player/s1.py').read(),globals()); exec(open('/home/claude/outbreak-pc/tools/dev/player/s2.py').read(),globals())
def st(t=''): print(t,g.vb,'room',P.room(),P.state(),'hp',P.hp(),P.act()[:3],'rounds',P.rounds(P.gun()),P.slots(),'%d,%d,%d'%P.pos(),[(t['kind'],t['hp'],t['act'][0],int(t['pos'][0]),int(t['pos'][2])) for t in P.things() if t['vis']],[tuple(int(v) for v in o) for o in P.others()])
def show(pic='/tmp/w/a.png',hops=False,m=True):
    P.look(); m and P.map(); print(P.jobs(),P.slots(),P.hops()[:6] if hops else ''); g.shot(pic)
def page(pic='/tmp/w/b.png',*moves):          # the item page, the cursor moved
    g.draw(1); g.tap('START',4,50)
    for b in moves: g.tap(b,4,14)
    g.run(20); g.shot(pic); g.tap('CROSS',4,40); g.draw(0); P.wait()
import io, contextlib
def look(m=False):                     # short: our character, partners, things, free items, zones that do something
    b=io.StringIO()
    with contextlib.redirect_stdout(b): P.look()
    for l in b.getvalue().split('\n'):
        w=l.split()
        if 'item' in w[:1] and 'owner 0' not in l: continue
        if 'zone' in w[:1]:
            if w[2] in ('k05','k80','k84','k85') : continue
            l='  z'+' '.join(w[2:8])+' '+' '.join(w[8:18])
        print(l[:130])
    if m:
        c=P.fine.get(P.room(),60)
        P.map()
def show(pic='/tmp/w/a.png',hops=False,m=False):
    look(m); print(P.jobs(),P.slots(),P.hops()[:6] if hops else ''); g.shot(pic)
import contextlib as _c
@_c.contextmanager
def trace(every=150):
    o=type(g).run.__get__(g); L=[0,P.hp()]
    def run(n,*b):
        r=o(n,*b)
        if g.vb-L[0]>every or P.hp()!=L[1]: L[0]=g.vb; L[1]=P.hp(); print(g.vb,P.hp(),P.act()[:3],[int(v) for v in P.pos()],[(j[0],j[1]) for j in P.jobs()],[('%x'%t['kind'],t['hp'],t['act'][:2],[int(v) for v in t['pos']]) for t in P.things() if t['vis']],[z['on'] for z in P.zones() if z['kind']==3 and z['p'][0]==50])
        return r
    g.run=run
    try: yield
    finally: del g.run
def doors():
    P.fine.clear(); P.flood()
    for z in P.zones():
        if z['kind'] in (0,1,2,3,4,6,7): 
            n=min((math.hypot(q[0]-z['x'],q[2]-z['z']) for q in P.nodes if abs(q[1]-z['y'][0])<150),default=9999); print('  k%d %d -> %s (%d,%d) y%d on%d%s'%(z['kind'],z['p'][0],z['p'][1:4],z['x'],z['z'],z['y'][0],z['on'],' LOCKED' if z['kind']==0 and P.locked(z) else ''),'near' if n<150 else 'away %d'%n)
    print('  ',[(t['id'],[int(v) for v in t['pos']]) for t in P.items() if t['owner']==0])
