# enter.py: every entrance of every room of a scenario, normally and in a hurry: where does he end up? enter(k)
exec(open('/tmp/w/lib2.py').read(),globals()); g.limit=0
_run=type(g).run.__get__(g); IN={0x2c,0x2d,0x43,0x45,0x5c,0x5f,0x66,0x68}
KD={0:1,1:2,6:4}
def come(r,kind,id2,hold):
    g.back('t0'); g.w(G+0x35,'B',id2&0xff); g.w(G+0x37,'B',KD[kind]); g.w(O+0x20,'2H',g.rd(O+0x1a,'H'),r); g.w(O+0x18,'B',1)
    t=None; act=None
    for i in range(700):
        _run(2,*(['CROSS'] if hold else [])); a=P.act(); s=P.state()
        if P.room()==r and s[0]==2:
            if t is None: t=g.vb; act=a[1]
            if a[1] not in IN: return act,g.vb-t,P.pos(),P.head(),a,P.hp()
        elif s[0] not in (2,3): return act,-1,P.pos(),P.head(),a,s
    return act,-2,P.pos(),P.head(),P.act(),P.hp()
def enter(k):
    boot2(k); g.snap('t0'); ways=set(); done={P.room()}; n=bad=0; acts={}
    def add():
        for z in P.zones():
            p=z['p']
            if z['kind'] in (0,1): ways.add((p[1],z['kind'],p[2]&0xff))
            elif z['kind']==6 and p[3] in (4,5): ways.add((p[6],6,(p[7]|(0x80 if p[3]==4 else 0))&0xff))
    add(); seen=set()
    while ways-seen:
        w=min(ways-seen); seen.add(w); r,kd,i2=w
        if not 0<r<256: continue
        try:
            g.back('t0'); a=come(r,kd,i2,0)
            if P.room()==r: add()
            b=come(r,kd,i2,1)
        except Exception as e: print('room',w,'bad',repr(e)[:80]); g.back('t0'); continue
        n+=1; d=math.dist(a[2],b[2]); acts.setdefault(a[0],[]).append((a[1],b[1]))
        if d>8 or a[4][1]!=b[4][1] or abs((a[3]-b[3]+0x8000)%0x10000-0x8000)>0x100: bad+=1; print('  differs',w,'act',a[0],'%.0f'%d,a[1:5],b[1:5],flush=True)
    print('scenario',k,'entrances',n,'differ',bad,{hex(x or 0):(len(v),sum(q[0] for q in v)//len(v),sum(q[1] for q in v)//len(v)) for x,v in acts.items()})
