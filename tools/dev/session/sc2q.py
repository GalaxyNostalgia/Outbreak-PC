exec(open('/tmp/claude-0/sc2.py').read().split('for c in ("bt')[0])
import struct
inf=gdb.selected_inferior()
def rd(a,n): return struct.unpack('<%dI'%n,bytes(inf.read_memory(a,4*n)))
q=int(gdb.parse_and_eval('(unsigned)&D_00281AF0'))
gdb.execute('p D_00281AF0'); gdb.execute('p D_00281DB0.bufIndex')
cur=int(gdb.parse_and_eval('D_00281AF0.current'))&0xffffffff
print('cur',hex(cur)); a=cur&0x0fffffff
ret=[]
L=[]
for k in range(20000):
    try: t=rd(a,4)
    except gdb.MemoryError: break
    qwc=t[0]&0xffff; id=(t[0]>>28)&7
    L.append((hex(a),id,qwc,t[0]>>31,hex(t[1]),hex(t[2]),hex(t[3])))
    if id in(0,7): break
    if id==1: a+=16*(qwc+1)
    elif id==2: a=t[1]
    elif id==3: a+=16
    elif id==5: ret.append(a+16*(qwc+1)); a=t[1]
    elif id==6:
        if not ret: break
        a=ret.pop()
    else: break
    a&=0x7fffffff
print('N',len(L))
for x in L[-30:]:
    print("T",*x)
a=int(L[-1][0],16)
for i in range(-24,12): print("M",hex(a+i*16),*[hex(v) for v in rd(a+i*16,4)])
