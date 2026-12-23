# motgen.py func...: a per-motion table function (sounds by motion and frame) as C, from m2c's draft
import re,sys,subprocess
asm=open('asm/SLPM_654.28/game/text.s').read()
SP={'func_00565790':3,'func_005658B0':4,'func_00565DA0':5,'func_00578DB0':4,'func_00578E40':4,'func_00578F00':5,'func_00578FA0':4,'func_00579240':4,'func_005792F0':2}
def t0s(f):
    m=re.search('glabel '+f+r'\n(.*?)endlabel',asm,re.S)[1].split('\n')
    L=[re.sub(r'/\*.*?\*/','',l).split() for l in m]; L=[l for l in L if l]
    reg='?'; out=[]
    i=0
    def st(l):
        if len(l)>1 and l[1]=='$t0,': return {'addiu':l[-1],'daddu':'0'}.get(l[0],'?')
    for i,l in enumerate(L):
        if l[0].startswith('.L'): reg='?'
        if l[0]=='jal':
            r=st(L[i+1]) or reg
            out.append((l[1],r)); reg='?'; continue
        r=st(l)
        if r and not(i and L[i-1][0]=='jal'): reg=r
    return out
for f in sys.argv[1:]:
    d=subprocess.run(['python3','-I','tools/draft.py','f1.game',f],capture_output=True,text=True).stdout
    T=[r for n,r in t0s(f) if n in('func_00578F00','func_00578FA0','func_00565DA0')]
    body=d[d.index('void '+f):].split('\n'); out=[]; run=[]
    def flush():
        global run
        out.extend(f'    case {hex(k).upper().replace("X","x")}:' for k in sorted(run)); run=[]
    for l in body:
        l=re.sub(r'\s*/\* .*?\*/','',l) if 'fallthrough' not in l else l
        s=l.strip()
        m=re.match(r'case (\w+):$',s)
        if m: run.append(int(m[1],0)); continue
        if run and 'fallthrough' in s: continue
        if not s: continue
        if run: flush()
        l=re.sub(r'M2C_FIELD\(arg0, u?s?\d+ \*, 0x1F2\)','t->unk1F2',l)
        l=l.replace('void *arg0, f32 fparg0','Thing *t, f32 speed').replace('fparg0','speed').replace('arg0','t'); l=re.sub(r'M2C_FIELD\(t, (\w+) \*, ',r'FIELD(t, \1, ',l)
        m=re.match(r'(\s*)(func_\w+)\((.*)\);$',l)
        if m and m[2] in SP:
            a=[x for x in m[3].split(', ') if x!='speed']
            if m[2] in('func_00578F00','func_00578FA0','func_00565DA0'):
                r=T.pop(0); a.append(r)
                if m[2]=='func_00578FA0' : pass
            l=f'{m[1]}{m[2]}({", ".join(a)}, speed);'
        out.append(l.replace('return;','break;'))
    print('\n'.join(out)); assert not T,T
