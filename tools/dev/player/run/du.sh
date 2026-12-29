# du.sh NAME "calls of duel()"
cd /tmp/w; sh srv.sh $1 save_c5; echo "NAME='$1'; exec(open('/tmp/w/outline.py').read(),globals()); exec(open('/tmp/w/duel.py').read(),globals()); $2" | timeout ${T:-1500} ./pl $1 > du_$1.txt 2>&1; sh stop.sh $1; echo done >> du_$1.txt
