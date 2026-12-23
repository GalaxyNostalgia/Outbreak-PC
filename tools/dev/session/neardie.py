import gdb,struct
gdb.execute("set pagination off");gdb.execute("set confirm off")
P="((DrawObjFull*)&D_00476DD0)[0]"
def rd(a,f): return struct.unpack(f,bytes(gdb.selected_inferior().read_memory(a,struct.calcsize(f))))
def A(e): return int(gdb.parse_and_eval('(unsigned)&'+e))
last=None
class T(gdb.Breakpoint):
    n=0
    def stop(self):
        global last
        self.n+=1
        if self.n in (8900,):
            q="((Thing*)&D_003FFCA0)[46]"
            x,y,z=rd(A(q+'.pos'),'<3f')
            gdb.selected_inferior().write_memory(A(P)+0x38,struct.pack('<3f',x+60,0,z-140))
            print("placed near",x,z)
        if self.n==8901: gdb.selected_inferior().write_memory(A(P)+0x544,struct.pack('<h',500))
        if self.n>8950 and self.n%400==0 and rd(A(P)+8,'<B')[0]==1 and rd(A(P)+0x54F,'<B')[0]==0:
            for i in range(40,60):
                q=f"((Thing*)&D_003FFCA0)[{i}]"
                a=rd(A(q+'.act'),'<4B')
                if int(gdb.parse_and_eval(q+'.hp'))>0 and int(gdb.parse_and_eval(q+'.active')) and a[0] in (1,2):
                    x,y,z=rd(A(q+'.pos'),'<3f'); h=rd(A(q+'.pos')+0x5A,'<H')[0]
                    import math
                    t=h*2*math.pi/65536
                    gdb.selected_inferior().write_memory(A(P)+0x38,struct.pack('<3f',x+90*math.cos(t),y,z-90*math.sin(t)))
                    print("moved to",i,a,round(x),round(z),h,flush=True); break
        if self.n>8900 and self.n%30==0:
            t=[]
            for i in (46,47,48):
                q=f"((Thing*)&D_003FFCA0)[{i}]"
                t.append((int(gdb.parse_and_eval(q+'.hp')),[int(v) for v in rd(A(q+'.act'),'<4B')],int(gdb.parse_and_eval(q+'.unkB1E')),[round(v) for v in rd(A(q+'.pos'),'<3f')]))
            p=A(P); s=(rd(p+0x544,'<h')[0],hex(rd(p+0x54F,'<B')[0]),rd(p+8,'<4B'),rd(p+0xB1E,'<B')[0],[round(v) for v in rd(p+0x38,'<3f')],t)
            if s!=last: print("V",self.n,s,flush=True)
            last=s
        return False
T("*game__func_00639DF0")
gdb.execute("run")
gdb.execute("bt 14")
for c in ("p $eip","x/12i $eip-24","info registers","frame 1","p *p","p list","frame 0","p *(Obj250L*)p","p D_0023BDC0","p D_0023BDD8"):
    try: gdb.execute(c)
    except Exception as e: print(c,e)
try:
    q=int(gdb.parse_and_eval("(unsigned)D_0023BDD8[0]")); k=0
    while q and k<300:
        m=rd(q,"<4b"); u=rd(q+0x14,"<2I2I"); print("L",k,hex(q),m,rd(q+8,"<4B"),rd(q+0xC,"<3h"),hex(u[0]),hex(u[1]),hex(u[2]),hex(u[3]),rd(q+0x204,"<2h"),gdb.execute("info symbol %d"%u[0],to_string=True).split()[0]); q=u[2]; k+=1
except Exception as e: print(e)

for c in ("x/64xw $ebx-64","p sizeof(Task)","p D_0023BDE8","p D_0023BDE4","p D_0023BDE0","x/32xw &D_00386A50"):
    try: gdb.execute(c)
    except Exception as e: print(c,e)
