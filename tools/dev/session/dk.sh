# dk.sh name range "sigs file" : draft a kind, normalised
N=$1; R=$2; SF=$3; cd /home/claude/outbreak-decomp
F=$(python3 /tmp/claude-0/rng.py $R)
HS=(); while IFS= read -r l; do [ -n "$l" ] && HS+=(--sig "$l"); done < $SF
python3 -I tools/dev/autodraft.py f1.game /tmp/claude-0/$N.c --include leech.h "${HS[@]}" --proto "void @(Thing *t)" $F 2>&1 | tail -2 | cut -c1-900
python3 /tmp/claude-0/norm.py /tmp/claude-0/$N.c /tmp/claude-0/${N}n.c
