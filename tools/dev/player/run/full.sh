# full.sh NAME FILE.py: a whole scenario from a script
cd /tmp/w; sh srv.sh $1 save_c5; timeout ${T:-7000} ./pl $1 < $2 > full_$1.txt 2>&1; echo "exit $?" >> full_$1.txt; sh stop.sh $1; echo done >> full_$1.txt
