# f2ok.sh main 001D5170 ...: these are right, checked by hand (File 1 addresses)
cd /home/claude/outbreak-decomp; t=$1; shift; for f in $@; do python3 -I tools/dev/f2try.py $t func_$f ok -q; done
