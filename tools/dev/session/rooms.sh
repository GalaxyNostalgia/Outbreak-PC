# rooms.sh <stop> [seed]: scenario 2 from the save, then every room of it in turn (rooms.py; MAP, STAY, FROM, ONLY, POKE), walking at random
I=$(python3 /tmp/claude-0/rin.py ${2:-1} 5800 $1)
PY=/tmp/claude-0/rooms.py L=${L:-70} sh /tmp/claude-0/sc2.sh "$I" $1
grep -a "^ROOM\|^EXITS\|^WARP\|^NO MORE\|^STOPPED\|^VB\|^POKE" /tmp/claude-0/t/log | cut -c1-260
