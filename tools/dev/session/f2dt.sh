# dt.sh part file [more]: difftest, short
cd /home/claude/outbreak-decomp; t=$1; f=$2; shift 2
python3 -I tools/dev/difftest.py $t --f2 --all --file $f -n 100 "$@" > /tmp/w/dt.txt; head -1 /tmp/w/dt.txt; if grep -q nocompile /tmp/w/dt.txt; then grep "^# *[0-9]*:\|Error:" -A1 /tmp/w/dt.txt | grep -v "^--" | awk '!s[$0]++' | head -${H:-24} | cut -c1-160; else tail -n +2 /tmp/w/dt.txt | cut -c1-${W:-230}| head -${H:-40}; fi
