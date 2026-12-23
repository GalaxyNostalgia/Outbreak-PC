# ovd.py ADDR n fmt : overlay game data at an address
import sys,struct,glob,re
a=int(sys.argv[1],16); n=int(sys.argv[2]); f=sys.argv[3]
s=open('/home/claude/outbreak-decomp/asm/SLPM_654.28/game/data/data.data.s').read()
m=re.search(r'/\*\s*\w+\s+%08X'%a,s,re.I)
b=b''
for l in s[m.start():m.start()+6000].split('\n'):
    k=re.search(r'\.(word|short|byte|float|asciz|ascii)\s+(.*)',l)
    if not k: continue
    t,v=k[1],k[2].strip()
    if t=='word':
        try: b+=struct.pack('<I',int(v,0)&0xffffffff)
        except: b+=b'\0'*4
    elif t=='short': b+=struct.pack('<H',int(v,0)&0xffff)
    elif t=='byte': b+=struct.pack('<B',int(v,0)&0xff)
    elif t=='float': b+=struct.pack('<f',float(v))
    else: b+=eval('b'+v)
    if len(b)>=n*struct.calcsize(f): break
print(struct.unpack_from('<%d%s'%(n,f),b))
