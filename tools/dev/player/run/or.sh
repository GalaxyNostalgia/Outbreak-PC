# or.sh NAME SCENARIO "rooms" "kinds": run/outline.py's one_room()
cd /tmp/w; sh srv.sh $1 save_c5; echo "NAME='$1'; exec(open('/tmp/w/outline.py').read(),globals()); g.limit=time.time()+780; one_room($2,$3,$4,force=(1,0,0,0))" | timeout ${T:-2400} ./pl $1 > or_$1.txt 2>&1; sh stop.sh $1; echo done >> or_$1.txt
