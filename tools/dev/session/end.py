import gdb,struct,os
gdb.execute("set pagination off");gdb.execute("set confirm off")
def A(e): return int(gdb.parse_and_eval('(unsigned)&'+e))
def w(a,b): gdb.selected_inferior().write_memory(a,b)
MODE=os.environ.get('MODE','clear'); AT=int(os.environ.get('AT','300'))
SCEN=os.environ.get('SCEN')
class T(gdb.Breakpoint):
    n=0
    def stop(self):
        self.n+=1
        if self.n==AT:
            g=A('D_0048BF60')
            if MODE=='clear':
                w(A('D_00389650')+0x46,b'\1'); w(A('D_00389650')+0x48,struct.pack('<2II',0x1F7,3,240)); w(A('D_00389650')+0x54,b'\x18')
                w(A('D_00389650')+0x44,b'\0\1')
            else: w(g+0xA7,b'\1')
            w(g+0x29,b'\1'); print("ENDING",flush=True)
        return False
T("*game__func_00639DF0")
class S(gdb.Breakpoint):
    last=None
    def stop(self):
        beat[0]=time.time(); g=A('D_0048BF60'); v=struct.unpack('<2b',bytes(gdb.selected_inferior().read_memory(g,2)))
        if v!=self.last: print("STATE",v,gdb.parse_and_eval('g_vblanks') if 0 else '',flush=True); self.last=v
        return False
S("*game__func_005CD660")
import threading,time,signal
beat=[time.time()]
def watch():
    while True:
        time.sleep(3)
        try:
            pid=gdb.selected_inferior().pid
        except Exception: continue
        if pid and time.time()-beat[0]>float(os.environ.get('HANG','60')):
            os.kill(pid,signal.SIGINT); return
threading.Thread(target=watch,daemon=True).start()
gdb.execute("run")
gdb.execute("bt 14")
