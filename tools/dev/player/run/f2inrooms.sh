# inrooms.sh server secondseach seed scenarios...
S=$1; E=$2; D=$3; shift 3; sh /tmp/w/fsrv.sh $S; echo "LIMIT=3000" | /tmp/w/fp $S
for n in $*; do T=2900 /tmp/w/fp $S <<X
exec(open('/tmp/w/roam.py').read(),globals()); exec(open('/tmp/w/inrooms.py').read(),globals())
'menu' in g.snaps or menu()
scen($n,k=99); g.draw(0); inrooms($n,$E,$D)
X
done; echo ENDED
