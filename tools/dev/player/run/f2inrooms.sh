# inrooms.sh server secondseach seed scenarios...
S=$1; E=$2; D=$3; shift 3; sh /tmp/w/fsrv.sh $S $SAVE; echo "LIMIT=3000" | /tmp/w/fp $S
for n in $*; do T=2900 /tmp/w/fp $S <<X
exec(open('/tmp/w/roam.py').read(),globals()); exec(open('/tmp/w/inrooms.py').read(),globals())
'menu' in g.snaps or menu()
scen($n,k=99); g.draw(0); g.back('s$n')
for i in range(400):                       # (the last scenario begins with two films)
    g.run(20); s=P.state()
    if s[0]==2 and not P.busy():
        g.run(300)
        if P.state()[0]==2 and not P.busy(): break
    if i%6==5: g.run(3,'CIRCLE')
g.snap('s$n'); inrooms($n,$E,$D)
X
done; echo ENDED
