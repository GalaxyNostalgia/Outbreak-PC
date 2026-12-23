# nm.sh ovl file func...: compares NON_MATCHING functions with the originals (a copy of the file without the guards)
cd /home/claude/outbreak-decomp; O=$1; F=$2; shift 2
sed 's/^#ifdef NON_MATCHING.*/#if 1/' $F > src/SLPM_654.28/$O/_nm_tmp.c
python3 -I tools/try.py f1.$O src/SLPM_654.28/$O/_nm_tmp.c > /tmp/claude-0/nm.out 2>&1; for f in "$@"; do grep "$f" /tmp/claude-0/nm.out | head -1; grep -q "OK *$f\|$f.*match" /tmp/claude-0/nm.out || true; done; grep -A6 "Error" /tmp/claude-0/nm.out | head -${E:-12}
[ -n "$D" ] && OVL=$O sh tools/dev/dis.sh src/SLPM_654.28/$O/_nm_tmp.c $D | python3 /tmp/claude-0/df.py
rm -f src/SLPM_654.28/$O/_nm_tmp.c
