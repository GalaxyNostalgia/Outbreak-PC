# r5.sh name rooms stop: scenario 5 (decisions, decisions), as sc3bg.sh; TF: only things that match
cd /home/claude/outbreak-pc; ninja -C build/trace32 > /tmp/w/nj.log 2>&1 || { echo BUILD FAILED; grep -E "error|undefined|isn't" /tmp/w/nj.log | cut -c1-300 | head -20; exit 1; }
SAVE=save_s5 MAPF=map5.json sh /tmp/claude-0/sc3bg.sh "$@"
cp /tmp/claude-0/r_$1/map.json /tmp/w/map_$1.json
grep -v "^\[info\]\|^\[New\|^\[Thread\|^Breakp\|ld.so\|^Using\|^VB\|has no reg\|No frame\|No stack\|^Connected\|^Setup DVD\|No registers\|^EXITS" /tmp/claude-0/r_$1/log | python3 -c "
import sys,re,os
tf=os.environ.get('TF','.')
for l in sys.stdin:
    if l.startswith('THINGS'):
        a,b=l.split(' [',1) if 0 else (l[:l.index(\"['h\")] if \"['h\" in l else l.rstrip(),l[l.index(\"['h\"):] if \"['h\" in l else '')
        l=a.replace('THINGS','T')+' '.join(x for x in re.findall(r\"'(h[^']*)'\",b) if re.search(tf,x))+'\n'
    sys.stdout.write(l[:int(os.environ.get('W','700'))].rstrip('\n')+'\n')
" | tail -${TL:-40}
