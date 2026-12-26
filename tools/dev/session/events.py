# events.py: the scenarios' event tables (conditions, event, points: submain/records.c) and what opens each collection entry (submain/results.c),
# read from the linked overlays. Its output is game data: keep it out of the repos.
import struct
def segs(p):
    d=open(p,'rb').read(); off=struct.unpack_from('<I',d,28)[0]; n=struct.unpack_from('<H',d,44)[0]; r=[]
    for i in range(n):
        t,o,v,_,f=struct.unpack_from('<5I',d,off+32*i)
        if t==1 and f: r.append((v,d[o:o+f]))
    return r
B='/home/claude/outbreak-decomp/build/SLPM_654.28/'
import glob
S=segs(B+'submain/linked.elf')+segs(B+'main/linked.elf')
def rd(a,f):
    for v,d in S:
        if v<=a<v+len(d): return struct.unpack_from('<'+f,d,a-v)
    raise KeyError(hex(a))

for s in range(5):
    for t in (0, 1):
        p = rd(0x359AF0 + 8 * s + 4 * t, 'I')[0]
        while rd(p, 'B')[0] != 0xFF:
            e = rd(p, '2B4H'); print('set', s, 'cond', e[0], e[1], 'args', e[2], e[3], 'event', e[4], 'points', e[5]); p += 10
def u8s(p):
    r=[]
    while 1:
        x=rd(p,'B')[0]
        if x==0xFF: return r
        r.append(x); p+=1
ec=[]; a=0x359EC0
while rd(a,'H')[0]!=0xFFFF: ec.append(rd(a,'3H')); a+=6
print('fact<-event',[(hex(f),s,n) for f,s,n in ec])
E=[]; i=0
while (p:=rd(0x359EF0+4*i,'I')[0]): E.append(u8s(p)); i+=1
print(len(E),'entries')
use={}
for i,e in enumerate(E):
    for f in e: use.setdefault(f,[]).append(i)
for f in sorted(use): print(hex(f),'opens',use[f][:12],len(use[f]), 'alone' if any(E[i]==[f] for i in use[f]) else '')
print('no facts:',[i for i,e in enumerate(E) if not e])
print('lines of 5F/60:',[(i,rd(0x35A1C0+i,'B')[0]) for f in (0x5f,0x60) for i in use.get(f,[])])
print()
for i in range(len(E)):
    L=rd(0x35A1C0+i,'B')[0]
    if L in (1,4,9,10,11,12,13,14) and i>35 or not E[i]: print('entry',i,'line',L,'facts',[hex(x) for x in E[i]],'raw',rd(rd(0x359EF0+4*i,'I')[0],'6B'),hex(rd(0x359EF0+4*i,'I')[0]))
a=0x2167D0; L=[]
while (x:=rd(a,'h')[0])!=-1: L.append(x); a+=2
print('open at the start:',L)
