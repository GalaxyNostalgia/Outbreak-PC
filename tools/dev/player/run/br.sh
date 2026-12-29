# br.sh NAME "calls of bring()": run/outline.py
cd /tmp/w; sh srv.sh $1 save_c5; echo "NAME='$1'; exec(open('/tmp/w/outline.py').read(),globals()); $2" | timeout ${T:-2400} ./pl $1 > br_$1.txt 2>&1; sh stop.sh $1; echo done >> br_$1.txt
