# f2cmpf1.sh src/SLPM_654.28/main/x.c: File 1 still compiles to the same code as in /tmp/w/old (git worktree add /tmp/w/old <commit>); from the decomp, through find and xargs
f=$1; b=$(echo $f | tr / _); F="-m32 -O2 -g0 -fno-pie -msse2 -mfpmath=sse -fno-builtin -fno-strict-aliasing -fno-aggressive-loop-optimizations -fwrapv -w -DPLATFORM_PC -DNON_MATCHING -DVERSION_F1"
gcc $F -I/tmp/w/old/include -c /tmp/w/old/$f -o /tmp/w/o_$b.o 2>/dev/null || { echo "new file $f"; exit; }
gcc $F -I/home/claude/outbreak-decomp/include -c /home/claude/outbreak-decomp/$f -o /tmp/w/n_$b.o 2>/tmp/w/err_$b || { echo "FAIL $f"; exit; }
for x in o n; do strip -g --remove-section=.comment /tmp/w/${x}_$b.o; done
cmp -s /tmp/w/o_$b.o /tmp/w/n_$b.o && echo same || echo "DIFF $f"; rm -f /tmp/w/[on]_$b.o /tmp/w/err_$b
