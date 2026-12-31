exec(open('/tmp/w/fstart.py').read(),globals())
def menu():
    g.draw(0)
    for at,b in [(1100,'START'),(1300,'START'),(1400,'START'),(1500,'CIRCLE'),(1650,'CIRCLE'),(1900,None)]:
        g.run(max(at-g.vb,1)); b and g.run(6,b)
    g.snap('menu')
def scen(n,ch=0,k=0):
    g.back('menu')
    for i in range(n): g.run(6,'RIGHT'); g.run(50)
    g.run(6,'CIRCLE'); g.run(240)
    for i in range(ch): g.run(6,'RIGHT'); g.run(30)
    for i in range(3): g.run(6,'CIRCLE'); g.run(240)
    last=None
    for i in range(500):
        g.run(20); s=P.state()
        if s!=last or i%25==0:
            print(g.vb,s,P.room() if s[0]==2 else '',P.busy()); last=s
            if k<12: g.draw(1); g.run(2); shot(k); g.draw(0); k+=1
        if s[0]==2 and not P.busy(): break
        if i%6==5: g.run(3,'CIRCLE')
    g.snap('s%d'%n); print('playing',g.vb,P.room(),P.pos(),k)
