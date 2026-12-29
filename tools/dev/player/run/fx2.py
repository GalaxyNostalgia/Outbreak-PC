def finer(name,seq):           # seq: [(n,buttons)...] from snapshot name; finds the v-blank that warns
    g.back(name); n=xl(); 
    for m,b in seq:
        for j in range(m):
            g.snap('xc'); g.run(1,*b)
            if xl()>n: g.back('xc'); print('v-blank',g.vb,'buttons',b,'pid',g.pid,P.act(),flush=True); return b
    print('none in',name)
def v5way():
    for r in rooms(2):
        if r!=32: continue
        P.wait(20,False); own45(); g.w(P.me+0x544,'h',3000); g.snap('c0'); return finer('c0',[(60,('R1',)),(4,('R1','CIRCLE')),(40,('R1',))])
