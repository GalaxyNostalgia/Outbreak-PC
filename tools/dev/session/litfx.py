# litfx.py (gdb, PY=): once a scenario's play has started, lists the effects whose parts want a VU1 program (WANT, default 7): the
# group each part of the effects' model has says which (unk48).
import gdb,struct,os
exec(open('/tmp/claude-0/rooms.py').read().split("beat=[time.time()]")[0])
WANT=int(os.environ.get('WANT','7'),0)
class L(gdb.Breakpoint):
    def stop(self):
        if rd(A('D_0048BF60'),'<b')[0]!=2: return False
        self.k=getattr(self,'k',0)+1
        return self.k==60
L("*game__func_005CD660")
gdb.execute("run")
def ev(e): return int(gdb.parse_and_eval(e))
E=A('D_00363950'); mdl=rd(E+0x18,'<I')[0]; parts=rd(mdl+0x808,'<I')[0]; n=rd(mdl+0x80C,'<I')[0]
print('model',hex(mdl),'parts',hex(parts),'n?',n)
G=ev('(unsigned)D_0023BA2C'); GS=ev('sizeof(*D_0023BA2C)')
print('group size',GS)
off=ev('(unsigned)&((FlPacketGroup*)0)->unk48')
kinds={}
for k in range(230):
    g=rd(parts+k*0x98,'<i')[0]
    if 0<g<=0x280: kinds[k]=rd(G+(g-1)*GS+off,'<i')[0]
print('parts by program',{p:sum(1 for k in kinds if kinds[k]==p) for p in set(kinds.values())},'wanted',[k for k in kinds if kinds[k]==WANT])
M=A('D_00389750'); cnt=rd(M+0x820,'<h')[0]; ids=rd(M+0x824,'<%dh'%cnt)
rowof={}
for r,i in enumerate(ids): rowof.setdefault(i,r)
for k in sorted(x for x in kinds if kinds[x]==WANT): print('PART',k,'row,col',[('id%02x'%(ids[r]&0xffff),c) for r in range(cnt) for c in range(16) if rd(mdl+0x1024+r*32+c*2,'<h')[0]==k][:4])
first=rd(A('D_003639B0'),'<512B'); num=rd(A('D_00363BB0'),'<512b'); base=rd(A('D_0036396C'),'<I')[0]
for i in range(0x200):
    if num[i]<=0: continue
    for v in range(num[i]):
        d=base+(first[i]+v)*0x14; o=rd(d,'<i')[0]; np=rd(d+0xC,'<H')[0]
        if np>16: continue
        hit=[]
        for j in range(np):
            pd=rd(base+o+j*8,'<8B'); r=rowof.get(pd[4],-1)
            if r<0: continue
            k=rd(mdl+0x1024+r*32+pd[5]*2,'<h')[0]
            if kinds.get(k)==WANT: hit.append((j,'id%02x'%pd[4],pd[5],'model part %d'%k))
        if hit: print('EFFECT %02x variant %d of %d, %d parts:'%(i,v,num[i],np),hit)
gdb.execute("kill")
