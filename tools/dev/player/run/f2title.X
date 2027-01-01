g.draw(1)
def shot(k): g.shot('/tmp/w/p%d.png'%k)
for k,n in enumerate([1100,1500,1800,2000,2300,2600,2900,3300,3800,4500,5200,6000]):
    while g.vb<n: g.run(min(50,n-g.vb), 'START' if g.vb in (1100,1300) else None)
    shot(k)
print(g.vb)
