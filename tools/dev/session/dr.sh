# dr.sh name "<proto>" range... : autodraft of missing functions in address ranges -> name2.c (compact)
N=$1; P=$2; shift 2; cd /home/claude/outbreak-decomp
F=$(python3 /tmp/claude-0/rng.py "$@"); . /tmp/claude-0/hs.sh
python3 -I tools/dev/autodraft.py f1.${OVL:-game} /tmp/claude-0/$N.c "${HS[@]}" $INC --proto "$P" $F 2>&1 | tail -2 | cut -c1-900
python3 - $N <<'P'
import re,sys
n=sys.argv[1]; s=open('/tmp/claude-0/%s.c'%n).read()
s=s[re.search(r'^\w+ \**func_',s,re.M).start():]
s=re.sub(r'typedef struct \{[^}]*\} \w+;\n','',s)
s=re.sub(r'\n\n+','\n',s).replace('    ','  ')
open('/tmp/claude-0/%s2.c'%n,'w').write(s); print(s.count('\n'),len(s))
P
