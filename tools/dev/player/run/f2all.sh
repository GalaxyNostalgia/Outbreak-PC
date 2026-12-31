# f2all.sh: File 2's training scenario, the whole way up to the roof and its zombie (about ten minutes; a snapshot after each lesson,
# g.back('t27') is the roof with the zombie coming). way1.py/way2.py/fstart.py in /tmp/w are f2way1.py, f2way2.py, f2start.py here.
sh /tmp/w/fsrv.sh a; T=1700 /tmp/w/fp a <<'X' > /tmp/w/all.txt 2>&1
exec(open('/tmp/w/way2.py').read(),globals()); LIMIT=1600; allway(); roof(); print(fight())
X
echo END >> /tmp/w/all.txt
