# rscr.py room[,room...] [op-hex...]: the room scripts (kept by rsdump.py in '+RS+') as a list of ops, each with the C function that does it;
# with ops only the lines of those (rscr.py all D1: every job the rooms start). Its output is game data: keep it out of the repos.
import struct,sys,re,glob
import os; RS=os.environ.get('RS','/tmp/w/rs')
R='/home/claude/outbreak-decomp/'; B=R+'build/SLPM_654.28/'
def segs(p):
    d=open(p,'rb').read(); off=struct.unpack_from('<I',d,28)[0]; n=struct.unpack_from('<H',d,44)[0]; r=[]
    for i in range(n):
        t,o,v,_,f=struct.unpack_from('<5I',d,off+32*i)
        if t==1 and f: r.append((v,d[o:o+f]))
    return r
G=segs(B+'game/linked.elf')
def w(a,s):
    for v,d in s:
        if v<=a<=v+len(d)-4: return struct.unpack_from('<I',d,a-v)[0]
    raise KeyError(hex(a))
doc={}
for f in glob.glob(R+'src/SLPM_654.28/*/*.c'):
    for m in re.finditer(r'/\*((?:(?!\*/).)*)\*/\s*\n(?:#ifdef[^\n]*\n)?[a-z][\w \*]*?func_00([0-9A-F]{6})\(',open(f).read(),re.S): doc.setdefault(m[2],' '.join(m[1].split())[:70])
want=[int(x,16) for x in sys.argv[2:]]
rooms=sorted(int(re.findall(r'_(\d+)\.',x)[0]) for x in glob.glob(''+RS+'/*')) if sys.argv[1]=='all' else [int(x) for x in sys.argv[1].split(',')]
IFS=set()
i=0
while w(0x6E3640+4*i,G)!=0xFFFFFFFF: IFS.add(w(0x6E3640+4*i,G)); i+=1
for room in rooms:
    d=open(''+RS+'/room_%d.bin'%room,'rb').read(); tbl,lo=struct.unpack_from('<2I',d); S=[(tbl,d[8+tbl-lo:])]; tbl+=0x8000 if room else 0
    ent=[w(tbl+4*q,S) for q in range(16 if room else 32)]
    ends=sorted(set(ent))
    for k,p in enumerate(ent):
        if not tbl+0x20<=p<tbl+0x10000 or p&3: continue
        end=min([e for e in ends if e>p] or [p+0x4000]); L=[]; ind=1; hit=False
        while p<end:
            try: x=w(p,S)
            except KeyError: break
            op=x&0xFFFFFF; n=1<<(x>>24)
            if n>64 or op>0x300: L.append('   ?? %08X'%x); break
            try: args=[w(p+4+4*q,S) for q in range(n-1)]
            except KeyError: break
            if op in(0xE4,0xE5): ind=max(1,ind-1)
            fn='%06X'%w(0x6E3870+4*op,G)
            if not want or op in want: L.append('   '*ind+'%02X %s %s  /* %s */'%(op,fn,' '.join('%d'%(q if q<1<<31 else q-(1<<32)) if q<0x100000 or q>0xFFFF0000 else '%X'%q for q in args),doc.get(fn,''))); hit=True
            if op in IFS or op==0xE4: ind+=1
            p+=4*n

        if hit: print('room %d routine %d:'%(room,k)); print('\n'.join(L))
