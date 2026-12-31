# dw.sh part file.c func...: where C differs from File 2's original
cd /home/claude/outbreak-decomp; P=$1; f=$2; shift 2; for x in $@; do echo "== $f $x"; timeout 100 python3 -I tools/dev/difftest.py $P --f2 --all --same-source -n ${NR:-60} --file $f --func func_$x --where 2>&1 | tail -n +2 | head -${H:-12} | cut -c1-${W:-300}; done
