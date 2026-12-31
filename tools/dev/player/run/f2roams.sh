# roams.sh server seconds seed scenarios... > /tmp/w/roam_<server>.txt
S=$1; T0=$2; SEED=$3; shift 3; sh /tmp/w/fsrv.sh $S
for n in $*; do T=$((T0+200)) /tmp/w/fp $S <<X
exec(open('/tmp/w/roam.py').read(),globals()); LIMIT=$((T0+190))
if not 'MENU' in globals(): menu(); MENU=1
scen($n,k=99); roam($n,$T0,$SEED)
X
done; echo ENDED
