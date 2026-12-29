# The boss of scenario 2 room 32: when the game lets Kevin fire (its entrance scene takes the pad away)
def fctl():
    for r in rooms(2):
        if r!=32: continue
        P.wait(20,False); t=[x for x in P.things() if x['kind']==0x1d][0]['a']; own45(); last=None; v0=g.vb; bf=g.addr('D_0048BF60')
        for i in range(260):
            g.w(P.me+0x544,'h',3000); s=(P.state(),'msg',g.rd(bf+0x28,'B'),'C0..C7',g.rd(bf+0xC0,'8B'))
            if s!=last or i%60==0:
                last=s; g.snap('c0'); g.run(60,'R1'); a=P.act(); g.run(4,'R1','CIRCLE'); b=P.act(); g.back('c0'); print(g.vb-v0,s,'boss',g.rd(t+8,'4B'),'R1 ->',a,'CIRCLE ->',b,'FIRES' if b[1]==2 else 'no shot',flush=True)
            g.run(10)
        return
