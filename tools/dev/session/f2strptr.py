"""f2strptr.py [gen dir] [disc program]: words of main's data that point to the start of a text but were left as numbers by gen_data (File 2).
A run of them is a table that belongs into "pointer" in config/f2.json."""
import re,struct,sys
G=sys.argv[1] if len(sys.argv)>1 else '/tmp/w/win/bl/gen'; d=open(sys.argv[2] if len(sys.argv)>2 else '/root/outbreak-work/f2disc/SLPM_656.92','rb').read()
B,E=0x100000,0x100000+0x14ac00
at=lambda a,n:d[0x200+a-B:0x200+a-B+n]
def text(a):
    if not B+0xD0000<=a<E or at(a-1,1)!=b'\0': return None
    s=at(a,200).split(b'\0')[0]
    if len(s)<2: return None
    try: u=s.decode('cp932')
    except UnicodeDecodeError: return None
    return u if all(c=='\n' or c=='\x1b' or ord(c)>=32 for c in u) and (len(s)>=4 or u.isalnum()) else None
# what gen_data made a pointer
done=set(); pos=None
for l in open(G+'/data_main.s'):
    m=re.match(r'(?:.*__)?D_([0-9A-F]{8}):',l)
    if m: pos=int(m[1],16); continue
    m=re.match(r'\s+\.(byte|long|space|skip|zero|fill) (.*)',l)
    if m and pos is not None:
        if m[1]=='long': done.add(pos); pos+=4*(m[2].count(',')+1)
        elif m[1]=='byte': pos+=m[2].count(',')+1
        else: pos+=int(m[2].split(',')[0],0)
run=[]
def out():
    if len(run)>1 or run and len(run[0][1])>5: print('%08X-%08X %3d  %s'%(run[0][0],run[-1][0]+4,len(run),' | '.join(r[1][:18].replace('\n','/') for r in run[:4])))
for a in range(0x1F1C00,E,4):
    if a in done: continue
    w,=struct.unpack('<I',at(a,4)); t=text(w) if w%4==0 else None
    if t is None: continue
    if run and a-run[-1][0]>64: out(); run=[]
    run.append((a,t))
out()
