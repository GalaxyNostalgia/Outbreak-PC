# fxcall.py (gdb): AT=vb:what,... calls something in the running game. head: every zombie's head comes off (func_005ADBA0)
import gdb,struct
gdb.execute("set pagination off");gdb.execute("set confirm off")
inf=gdb.selected_inferior
def rd(a,f): return struct.unpack(f,bytes(inf().read_memory(a,struct.calcsize(f))))
VB=None
for v in ('pc_vblank_count','g_vblanks','g_vblank','vblanks','s_vblanks','vblank_count'):
    try: gdb.parse_and_eval(v); VB=v; break
    except Exception: pass
import os
def A(e): return int(gdb.parse_and_eval('(unsigned)&'+e))
AT=[(int(a.split(':')[0]),a.split(':')[1:]) for a in os.environ['AT'].split(',')]
class S(gdb.Breakpoint):
    def stop(s): return bool(AT) and int(gdb.parse_and_eval(VB))>=AT[0][0]
S('*game__func_005CD660')
gdb.execute("run")
while AT:
    vb,w=AT.pop(0); P=A('((DrawObjFull*)&D_00476DD0)[0]'); pp=rd(P+0x38,'<3f')
    if w[0]=='head':
        q=rd(A('D_0023BDF4'),'<I')[0]; L=[]
        while q:
            if rd(q,'<b')[0] and rd(q+1,'<b')[0] and rd(q+3,'<B')[0]==1: v=rd(q+0x38,'<3f'); L.append((sum((a-b)**2 for a,b in zip(v,pp)),q,v))
            q=rd(q+0x1C,'<I')[0]
        L.sort()
        for z in L: print('HEAD',vb,hex(z[1]),z[2],'us',pp,flush=True); gdb.execute("call ((void(*)(unsigned))game__func_005ADBA0)(%d)"%z[1],to_string=True)
    elif w[0]=='item':
        it=int(gdb.parse_and_eval("(unsigned)&D_003967D0")); own=rd(P+0xC7C,'<B')[0]
        o=int(gdb.parse_and_eval('(unsigned)D_003967D0[%d].obj'%own)) if 0 else rd(it+own*0x3C+int(os.environ.get('OBJOFS','0x0'),0),'<I')[0]
        print('ITEM',vb,own,hex(o),flush=True); gdb.execute("call ((void(*)(unsigned,int,int))game__func_005AE980)(%d,%d,%d)"%(o,int(w[1]),int(w[2],16)),to_string=True)
    gdb.execute("continue")
