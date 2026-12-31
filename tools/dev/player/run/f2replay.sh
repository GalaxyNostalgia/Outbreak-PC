# repgdb.sh server crashname but gdbcmds : replays to `but` inputs before the crash, attaches gdb, plays the rest
PID=$(T=200 /tmp/w/fp $1 <<X | tail -1
replay('$2',$3); print(g.pid)
X
); echo pid $PID; (sleep 2; T=60 /tmp/w/fp $1 <<X >/dev/null 2>&1
R=KEPT['$2']
for r in R[len(R)-$3:]: g.plain[0](r[1]) if r[0]=='c' else g.plain[1](r[1],r[2],*r[3])
X
) & timeout 55 gdb -q -batch -p $PID -x $4 2>&1 | grep -v "^\[\|^warning\|^Reading\|^Using\|debuginfo\|^0x.*in __" | head -${N:-60}
