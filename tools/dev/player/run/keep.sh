# keep.sh NAME FILE.py: as full.sh, but the server stays (its snapshots can be used)
cd /tmp/w; sh srv.sh $1 save_c5; timeout ${T:-7000} ./pl $1 < $2 > full_$1.txt 2>&1; echo "exit $?" >> full_$1.txt
