# visx.sh NAME SETTINGS: how much of him is seen with the camera page set so (scenario 4)
cd /tmp/w; sh srv.sh $1 save_c5
echo "NAME='$1'; exec(open('/tmp/w/camset.py').read(),globals()); _l=look3
def look3(*a): put(**{**NORMAL,**dict($2)}); return _l(*a)
vis(4,5)" | timeout 900 ./pl $1 | tail -2 | cut -c1-200 | sed "s/^/$2: /" > visx_$1.txt; sh stop.sh $1
