"""f2nums.py [build dir] [least]: the numbers that File 2's originals load, test or mask with (li, slti, andi, ori) and that the C built
for File 2 doesn't have at all in that function: a constant File 2 changed and the C didn't. The build: one without inlining
or jump tables (-O0 -fno-jump-tables). Numbers that the compiler may write in another way (0, 1, masks for a type, one more or less in a compare) are left out."""
import re,sys,glob,subprocess
D='/home/claude/outbreak-decomp/'; B=sys.argv[1] if len(sys.argv)>1 else '/tmp/w/win/bc'; least=int(sys.argv[2]) if len(sys.argv)>2 else 1
PARTS=('main','submain','demo','game','single')
nm=lambda s:re.sub(r'^.*func_0*','',s)
asm={}
for p in PARTS:
    for f in glob.glob(D+'asm/SLPM_656.92/%s/**/*.s'%p,recursive=True):
        if '/en/' in f or '/data/' in f: continue
        cur=None
        for l in open(f,errors='replace'):
            m=re.match(r'\s*glabel (func_\w+)',l)
            if m: cur=[]; asm[p,nm(m[1])]=cur; continue
            if l.startswith('endlabel'): cur=None
            elif cur is not None:
                m=re.match(r'\s*/\* *\w+ (\w+) \w+ \*/ +(\S+) *([^/]*)',l)
                if not m: continue
                if re.match(r'mult|div',m[2]): cur[:]=[c for c in cur if c[0]!='addiu' or int(m[1],16)-int(c[2],16)>20]     # (a factor: written with shifts here)
                x=[y.strip() for y in m[3].split(',')]
                if m[2]=='addiu' and len(x)==3 and x[1]=='$zero' or m[2] in('slti','sltiu','andi','ori') and '%' not in m[3] and '(' not in m[3]:
                    try: cur.append((m[2],int(x[-1],0),m[1]))
                    except ValueError: pass
C={}; where={}
for p in PARTS:
    for o in glob.glob(B+'/CMakeFiles/game.dir/**/gen/src/%s/*.o'%p,recursive=True):
        t=subprocess.run(['objdump','-dr','--no-show-raw-insn',o],capture_output=True,text=True).stdout
        f=o.split('/')[-1][:-4]; cur=None
        for l in t.split('\n'):
            m=re.match(r'^[0-9a-f]+ <([^>]+)>:',l)
            if m:
                n=nm(m[1]) if 'func_' in m[1] else f+':'+m[1]
                cur=C.setdefault((p,n),(set(),set())); where[p,n]=f; continue
            if cur is None: continue
            for z in re.findall(r'\$(0x[0-9a-f]+)',l):
                v=int(z,16); cur[0].update({v&0xFFFFFFFF,v&0xFFFF,v&0xFF,v>>16})
            m=re.search(r'R_386_(?:PC32|PLT32)\s+(\S+)',l)
            if m:
                s=re.sub(r'^\.text\.','',m[1]); cur[1].add(nm(s) if 'func_' in s else f+':'+s)
            m=re.search(r'call\s+\w+ <([^>+]+)>',l)
            if m: cur[1].add(nm(m[1]) if 'func_' in m[1] else f+':'+m[1])
out=[]
for k,L in asm.items():
    if k not in C: continue
    have=set(C[k][0]); st=[x for x in C[k][1]]; seen=set()
    while st:
        x=st.pop()
        if x in seen: continue
        seen.add(x); q=(k[0],x)
        if q in C and where[q]==where[k] and (not re.match(r'^[0-9A-F]{5,8}$',x) or len(asm.get(q,()))<12):
            have|=C[q][0]; st+=[y for y in C[q][1] if y not in seen]
    no=[]; own={v for _,v,_ in L}
    for op,v,a in L:
        if op=='addiu' and (v-1 in own or v+1 in own): continue                       # (x == 5 || x == 6 becomes a range)
        u=v&0xFFFFFFFF
        c={u,u&0xFFFF,u&0xFF if v<0 else u}
        if op in('slti','sltiu'): c|={(u-1)&0xFFFFFFFF,(u-1)&0xFFFF,(u+1)&0xFFFF}
        if v in(0,1,2,3,4,-1,0xFF,0xFFFF,0xFFF) or op=='addiu' and v in(8,16,32,64): continue
        if op in('ori','addiu') and u>0xFF: c|={(u>>8)&0xFF}
        if op=='andi' and v==0x80: continue
        if op=='andi': c|={~u&0xFFFF,~u&0xFF,~u&0xFFFFFFFF}
        if not c&have and all((h&0xFFFF)!=(u&0xFFFF) for h in have): no.append('%s %#x@%s'%(op.replace('addiu','li'),v,a[-6:]))
    if len(no)>=least: out.append((k,no))
for k,no in sorted(out): print(k[0],k[1],where[k],*no[:10],'...%d'%len(no) if len(no)>10 else '')
print(len(out))
