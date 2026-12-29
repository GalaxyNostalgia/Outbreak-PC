# ol.sh NAME SCENARIO "more arguments": run/outline.py's kinds() for a scenario
cd /tmp/w; sh srv.sh $1 save_c5; echo "NAME='$1'; exec(open('/tmp/w/outline.py').read(),globals()); kinds($2$3)" | timeout ${T:-1700} ./pl $1 > ol_$1.txt 2>&1; sh stop.sh $1; echo done >> ol_$1.txt
