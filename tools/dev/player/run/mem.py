# mem.py: the game's block memory (main/blockmem.c) in every room, with its own enemies or all; and through the same doors many times
BM=g.addr('D_00292290'); BL=g.addr('D_00282290')
def mem():
    w=g.rd(BM,'10I'); n=0
    for i in range(0,4096,512): z=g.rd(BL+i*16,'2048I'); n+=sum(1 for j in range(512) if z[4*j+1])
    return w[7],w[1],n
def show(tag):
    u,s,n=mem(); print('%s used %.2f of %.2f MB (free %.2f) blocks %d things %d'%(tag,u/1048576,s/1048576,(s-u)/1048576,n,len([x for x in P.things() if x['kind']<0x3C])),flush=True); return s-u
def memtour(k):
    low=[]
    for r in rooms(k): low.append((show('sc%d room %d'%(k,r)),r))
    print('LEAST free, scenario',k,[(r,round(f/1048576,2)) for f,r in sorted(low)[:4]],flush=True)
def turns(k,a,b,n=12):          # a and b in turn, WITHOUT going back to a snapshot
    boot2(k); third(1); G=g.addr('D_0048BF60'); O=g.addr('D_00306590')
    for i in range(2*n):
        r=(a,b)[i&1]; P.menu() and g.tap('CROSS',4,40); g.w(P.me+0x544,'h',3000)
        g.w(G+0x35,'B',0); g.w(G+0x37,'B',1); g.w(O+0x20,'2H',g.rd(O+0x1a,'H'),r); g.w(O+0x18,'B',1)
        for j in range(80):
            g.run(10)
            if P.room()==r and P.state()[0]==2: break
        g.run(100); show('turn %d room %d'%(i,P.room()))
