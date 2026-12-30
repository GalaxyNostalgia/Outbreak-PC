# functions of a part's range that have no right C yet
cd /home/claude/outbreak-decomp
python3 - "$@" <<'P'
import re,sys
part,a,b=sys.argv[1],int(sys.argv[2],16),int(sys.argv[3],16)
asm=open(f'asm/SLPM_656.92/{part}/text.s').read()
fs=[f for f in re.findall(r'(?m)^glabel func_([0-9A-F]{8})',asm) if a<=int(f,16)<b]
import pathlib
have=set()
for c in pathlib.Path('../outbreak-pc/build/f2/gen/src',part).glob('*.c'):
    have|=set(re.findall(r'(?m)^[A-Za-z][^;{}=#\n]*\bfunc_([0-9A-F]{8})\([^;{}]*\)\s*\{',c.read_text()))
sys.path.insert(0,'/home/claude/outbreak-pc/tools'); sys.path.insert(0,'tools')
import gen_f2src as G
macros='\n'+'\n'.join(h.read_text() for h in sorted(pathlib.Path('include').glob('*.h')))
for c in pathlib.Path('../outbreak-pc/build/f2/gen/src',part).glob('*.c'):       # (what a macro makes)
    t=c.read_text(); G.uses(t,lambda m:(have.update(x[5:] for x in G.makes(t+macros,m[0])),m[0])[1])
print(' '.join(f for f in fs if f not in have))
P
