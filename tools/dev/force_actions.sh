#!/bin/sh
# force_actions.sh <first> <last> [disc]: force_actions.py from the start of play (hexadecimal numbers, 0 to
# E1; about 28 fit before the first scene). Needs a build with symbols, build/linux32.
cd "$(dirname "$0")/../.." || exit 1
D=${3:-$HOME/outbreak-work/f1disc}; T=$(mktemp -d); mkdir "$T/saves"
ACTS=$(python3 -c "import sys; print(','.join('%X' % i for i in range(int(sys.argv[1], 16), int(sys.argv[2], 16) + 1)))" "$1" "$2")
export ACTS
I=START@1300,CIRCLE@1700,CIRCLE@1900,CIRCLE@2100,CIRCLE@2300,CIRCLE@2500,CIRCLE@2700,START@2900,START@3000,START@3100
OUTBREAK_STOP=7200 gdb -q -batch -x tools/dev/force_actions.py --args "${EXE:-build/linux32/outbreak-f1}" --headless \
  --keep-going --input $I --saves "$T/saves" "$D" 2>&1 | grep -a "^action\|left out\|SIG\|^#\|all done"
rm -r "$T"
