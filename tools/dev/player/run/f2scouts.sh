# scouts.sh server scenarios... : every room of them
S=$1; shift; sh /tmp/w/fsrv.sh $S $SAVE
echo "LIMIT=3000" | /tmp/w/fp $S
for n in $*; do T=1500 /tmp/w/fp $S <<X
exec(open('/tmp/w/roam.py').read(),globals()); exec(open('/tmp/w/scout2.py').read(),globals())
'menu' in g.snaps or menu()
scen($n,k=99); g.draw(0); g.back('s$n'); scout(P,'f2_$n')
X
done; echo ENDED
