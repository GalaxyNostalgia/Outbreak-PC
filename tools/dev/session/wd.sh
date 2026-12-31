# wd.sh func... : draft them now, cast, and show where each differs (P=part V=0|1 NR=runs T=lines)
sed -n '/^D=/,/^done; for/p' /dev/null
D=/tmp/w/dt2; mkdir -p $D/src/SLPM_654.28; cd /home/claude/outbreak-decomp; t=${P:-game}; O=/tmp/w/wd_$$.c
rsync -a --delete --exclude difftest2.so tools/ $D/tools/; for x in asm config include orig requirements.txt configure.py; do [ -e $x ] && ln -sfn $PWD/$x $D/$x; done; for p in main submain demo single netaq game; do rsync -a --delete --exclude 'f2auto*' src/SLPM_654.28/$p/ $D/src/SLPM_654.28/$p/; done
mkdir -p $D/build; ln -sfn $PWD/build/f2auto $D/build/f2auto
python3 tools/dev/f2draft.py --file $O $t /tmp/w/wd_x.c "$@" > /dev/null 2>&1
python3 - $O ${V:-0} "$@" <<'Q'
import re,sys
s=open(sys.argv[1]).read(); v=sys.argv[2]
def pick(m): return m[2] if v=='0' else m[3]
s=re.sub(r'(?ms)^#if DRAFT_(\w+) == 0\n(.*?)^#else[^\n]*\n(.*?)^#endif[^\n]*\n',lambda m:f'/* @{m[1]} */\n'+pick(m),s); open(sys.argv[1],'w').write(s)
Q
python3 tools/dev/f2cast.py $O | head -5
for f in $@; do python3 - $O $f > $D/src/SLPM_654.28/$t/f2auto9.c <<'Q'
import re,sys
s=open(sys.argv[1]).read(); h=s[:s.index('/* @')]; m=re.search(rf'(?ms)^/\* @{sys.argv[2]} \*/\n(.*?)(?=^/\* @|^#endif\n\Z)',s)
def keep(l):
    n=re.search(r'\b((?:F2_)?(?:func|D)_[0-9A-F]{8})\b(?=[\[(;])',l)
    return l.startswith('#') or not n or not l.rstrip().endswith(';') or re.search(rf'\b{n[1]}\b',m[1])
print('\n'.join(l for l in h.split('\n') if keep(l))+'\n'+m[1]+'#endif')
Q
echo "== $f"; (cd $D; DIFFTEST_ALL=1 python3 -I tools/dev/difftest.py $t --f2 --all --file f2auto9.c --func func_$f -n ${NR:-60} --where 2>&1 | tail -${T:-3} | cut -c1-${W:-420}); done
