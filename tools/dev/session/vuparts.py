# vuparts.py: which VU1 program every model part on the disc asks for (its 0xF0000 block, as main/gamedata.c func_001D5B40 reads it), with the files.
import mmap,re,struct,collections,os,json
D=os.path.expanduser('~/outbreak-work/f1disc/NETBIO00.DAT')
LIGHT=[0,0x100,0x200,0x300,0x400,0x500,0x600,0x700,0x800]; MCOL=[0,4,8,12,16,20,24]; CULL=[0,0x20,0x40,0x60]
PROG={0x20080:'00',0x8802:'01/02',2:'03/04',0x20000:'05/06',0x4202:'07',0x4002:'08',0x4000:'09',0x24000:'0A',0xC202:'0B/0C',0x2C000:'0D',0x2C080:'0E',0x8882:'0F/10',0xC802:'11',0x2C822:'12/13',0x2C802:'14/15',0x28802:'16/17',0x2C380:'18',0x24380:'19',0x24080:'1A'}
def flags(b):
    f=0
    if b[1]==1: f|=2|MCOL[b[2]]
    f|=0x8000 if b[8]==0 else 0
    f|=LIGHT[b[5]]; f|=0x20000 if b[9]==0 else 0
    f|=0x4000 if b[7]==1 else 0; f|=0x80 if b[4]==1 else 0; f|=CULL[b[3]]
    if b[10] in(5,6): f|=b[10]<<24
    return f
fh=open(D,'rb'); m=mmap.mmap(fh.fileno(),0,access=mmap.ACCESS_READ)
def toc(o):
    if m[o:o+4]!=b'AFS\0': return []
    n=struct.unpack_from('<I',m,o+4)[0]
    e=[struct.unpack_from('<2I',m,o+8+i*8) for i in range(n+1)]
    names=[]
    # name directory: pointer after the table or just before the first file
    for cand in (e[n],struct.unpack_from('<2I',m,o+e[0][0]-8)):
        if cand[0] and cand[1]>=n*48 and o+cand[0]+cand[1]<=len(m):
            names=[m[o+cand[0]+i*48:o+cand[0]+i*48+32].split(b'\0')[0].decode('latin1') for i in range(n)]; break
    return [(o+a,s,names[i] if names else str(i)) for i,(a,s) in enumerate(e[:n])]
c=collections.Counter(); where=collections.defaultdict(collections.Counter); models=0
for ai,(ao,asz,an) in enumerate(toc(0)):
    for fo,fs,fn in toc(ao):
        if m[fo:fo+4] not in(b'TEX\0',b'AMO\0') and b'AMO\0' not in m[fo:fo+64]: continue
        models+=1
        for x in re.finditer(rb'\x00\x00\x0f\x00',m[fo:fo+fs]):
            o=fo+x.start(); cnt,size=struct.unpack_from('<2I',m,o+4)
            if not 0x40<=size<=0x100: continue
            b=struct.unpack_from('<18I',m,o+12)
            if b[0]&0xffff0000!=0x10000: continue
            try: f=flags(b)
            except IndexError: c['bad']+=1; continue
            c[f]+=1; where[f]['%s:%s'%(an or ai,fn)]+=1
print('models',models)
for f,k in c.most_common():
    if f=='bad': print(f,k); continue
    print('%08x %-6s %6d parts in %4d files: %s'%(f,PROG.get(f&0xffffff,'none') if not f>>24 else 'hi',k,len(where[f]),' '.join('%s(%d)'%z for z in where[f].most_common(14))))
json.dump({hex(f):dict(w) for f,w in where.items()},open('/tmp/claude-0/where.json','w'))
