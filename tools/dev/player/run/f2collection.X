g.draw(1)
def shot(k): g.shot('/tmp/w/p%d.png'%k)
def w(n):
    for i in range(0,n,50): g.run(50)
def pr(b,n=40): g.run(6,b); g.run(n)
for n in (1100,1300): 
    while g.vb<n: g.run(50)
    g.run(6,'START')
w(500); pr('DOWN',60); pr('DOWN',60); pr('CIRCLE',300)
A=g.addr('D_00311D34'); g.w(A,'i',800000)
pr('CIRCLE',300); g.w(A,'I',800000); print(g.rd(A,'I'))
pr('CIRCLE',60); pr('LEFT',60); pr('CIRCLE',200); shot(0)
pr('CIRCLE',200); shot(1); pr('R1',60); pr('DOWN',60); shot(2); pr('CROSS',200); shot(3)
pr('R1',100); pr('CIRCLE',60); pr('LEFT',60); pr('CIRCLE',100); shot(4); pr('CIRCLE',200); shot(5); pr('CROSS',150);
pr('R1',100); shot(6); pr('CIRCLE',60); pr('LEFT',60); pr('CIRCLE',150); shot(7); pr('CIRCLE',400); shot(8); w(600); shot(9); pr('START',200); shot(10); pr('CROSS',200); shot(11)
print(g.vb, g.rd(A,'I'))
