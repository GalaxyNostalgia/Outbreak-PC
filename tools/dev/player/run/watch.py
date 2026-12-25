def watch(n=150,step=20,shots=6,stop=None):
    f=P.flags(); last=None; k=0; g.draw(1)
    for i in range(n):
        g.run(step); s=(P.room(),P.state(),P.act()[:2],tuple(sorted(P.flags()-f)),P.msg())
        if s!=last:
            print(g.vb,s,P.hp(),[(t['kind'],t['act'][:3],int(t['pos'][0]),int(t['pos'][2])) for t in P.things() if t['vis']]); last=s
            if k<shots: g.shot('/tmp/w/p%d.png'%k); k+=1
        if stop and stop(): break
    g.draw(0)
