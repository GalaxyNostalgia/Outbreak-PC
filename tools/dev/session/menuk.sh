# menu.sh name input stop: the built File 2 with an input, its own folders
D=/tmp/w/m_$1; rm -rf $D; mkdir -p $D/s $D/f; cd $D
OUTBREAK_READLOG=$D/reads OUTBREAK_STOP=$3 OUTBREAK_DISC=f2disc timeout ${T:-150} ${BIN:-/tmp/w/win/bl/outbreak-f2} --keep-going --fast --input $2 --saves $D/s --dump-frames $D/f ~/outbreak-work/f2disc > $D/log 2>&1
grep -v "ld.so\|display: wrote" $D/log | tail -${N:-3}; OUTBREAK_DISC=f2disc python3 /home/claude/outbreak-pc/tools/dev/sparse.py need $D/reads
