# kinds.sh NAME SCENARIO: run/exact.py's others() for a scenario
cd /tmp/w; sh srv.sh $1 save_c5
echo "NAME='$1'
import re
exec(open('/tmp/w/exact.py').read().replace('/tmp/w/ex_','/tmp/w/ex$1_'),globals()); others($2)" | timeout 1500 ./pl $1 > kinds_$2.txt 2>&1; sh stop.sh $1; echo done >> kinds_$2.txt
