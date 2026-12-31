# roams.sh server seconds seed scenarios... > /tmp/w/roam_<server>.txt
S=$1; T0=$2; SEED=$3; shift 3; sh /tmp/w/fsrv.sh $S
/tmp/w/fp $S <<X
exec(open('/tmp/w/roam.py').read(),globals()); LIMIT=$((T0+190)); menu()
X
for n in $*; do T=$((T0+200)) /tmp/w/fp $S <<X
exec(open('/tmp/w/roam.py').read(),globals()); scen($n,k=99); roam($n,$T0,$SEED)
X
done; echo ENDED
