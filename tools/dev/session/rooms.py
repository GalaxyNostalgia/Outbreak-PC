# rooms.py (gdb): visits a scenario's rooms one after another by their exits, STAY ticks each. What is known is kept
# in $MAP (json): "exits" room -> [kind, id, room2, id2], "seen" rooms, "bad" rooms (a crash or a hang there).
import gdb,struct,os,json,threading,time,signal
gdb.execute("set pagination off");gdb.execute("set confirm off")
MAP=os.environ.get('MAP','/tmp/claude-0/map.json'); STAY=int(os.environ.get('STAY','450')); FROM=int(os.environ.get('FROM','5750'))
ONLY=[int(x) for x in os.environ.get('ONLY','').split(',') if x]
db=json.load(open(MAP)) if os.path.exists(MAP) else {"exits":{},"seen":[],"bad":[]}
def save(): json.dump(db,open(MAP,'w'))
inf=gdb.selected_inferior
def rd(a,f): return struct.unpack(f,bytes(inf().read_memory(a,struct.calcsize(f))))
def w(a,f,*v): inf().write_memory(a,struct.pack(f,*v))
def A(e): return int(gdb.parse_and_eval('(unsigned)&'+e))
beat=[time.time()]; cur=[None]; O=[]
def zones():
    r=[]; z=rd(A('D_0023BD90'),'<I')[0]; k=0
    while z and k<200:
        kind=rd(z+0x30,'<B')[0]; b=rd(z+0x40,'<9i')
        if kind in(0,1): r.append((kind,b[0],b[1],b[2]))
        elif kind==6 and b[3] in(4,5): r.append((kind,b[0],b[6],b[7]|(0x80 if b[3]==4 else 0)))
        z=rd(z+0x28,'<I')[0]; k+=1
    return r
def pick():
    if ONLY:
        while ONLY:
            r=ONLY.pop(0)
            for ex in db["exits"].values():
                for e in ex:
                    if e[2]==r: return e
        return None
    for ex in db["exits"].values():
        for e in ex:
            if e[2] not in db["seen"] and e[2] not in db["bad"] and 0<=e[2]<256: return e
# POKE="game__func_00655B10,vb,act0,act1;...": the first thing that function (its kind's work) runs for after that v-blank
# is put into an action, hit by our player
POKE=[(p.split(',')[0],)+tuple(int(x,0) for x in p.split(',')[1:]) for p in os.environ.get('POKE','').split(';') if p]
class K(gdb.Breakpoint):
    def stop(self):
        f,at,a,b=POKE[0]; vb=int(gdb.parse_and_eval(VB))
        if self.location!='*'+f or vb<at: return False
        POKE.pop(0); self.enabled=bool(POKE) and '*'+POKE[0][0]==self.location
        t=rd(int(gdb.parse_and_eval('$esp'))+4,'<I')[0]
        w(t+0x11C,'<I',A('((DrawObjFull*)&D_00476DD0)[0]')); w(t+8,'<4B',a,b,0xFF if a==3 else 0,0)
        print("POKE vb",vb,"act",a,b,"kind",hex(rd(t+3,'<B')[0]),"hp",rd(t+0x544,'<h')[0],flush=True); return False
class S(gdb.Breakpoint):
    n=0; last=None; done=False
    def stop(self):
        beat[0]=time.time(); g=A('D_0048BF60'); o=A('D_00306590'); st=rd(g,'<b')[0]
        if st!=2: self.n=0; return False
        vb=int(gdb.parse_and_eval(VB)) if VB else 0
        room=rd(o+0x1C,'<H')[0]
        self.n+=1
        P=A('((DrawObjFull*)&D_00476DD0)[0]')
        if self.n>5 and vb>=FROM: w(P+0x544,'<h',2000)
        if room!=self.last:
            self.last=room; cur[0]=room; print("ROOM",room,"vb",vb,"pos",[round(v) for v in rd(P+0x38,'<3f')],flush=True)
        if self.n==200 and room not in db["seen"]: db["seen"].append(room); save()
        if self.n==20:
            z=zones(); db["exits"][str(room)]=z; save(); print("EXITS",room,z,flush=True)
        if self.n>=STAY and vb>=FROM and not self.done:
            if room not in db["seen"]: db["seen"].append(room); save()
            e=pick()
            if e is None:
                print("NO MORE ROOMS",flush=True); self.done=True
                return bool(os.environ.get('END','1')=='1')
            cur[0]=e[2]; self.n=0
            w(g+0x35,'<B',e[3]&0xFF); w(g+0x37,'<B',{0:1,1:2,6:4}[e[0]]); w(o+0x20,'<2H',rd(o+0x1A,'<H')[0],e[2]); w(o+0x18,'<B',1)
            print("WARP",room,"->",e,"vb",vb,flush=True)
        return False
VB=None
for v in ('pc_vblank_count','g_vblanks','g_vblank','vblanks','s_vblanks','vblank_count'):
    try: gdb.parse_and_eval(v); VB=v; break
    except Exception: pass
print("VB",VB)
S("*game__func_005CD660")
for f in {p[0] for p in POKE}: K("*"+f)
def watch():
    time.sleep(60); beat[0]=max(beat[0],time.time()-20)
    while True:
        time.sleep(2)
        try: pid=inf().pid
        except Exception: continue
        if pid and time.time()-beat[0]>float(os.environ.get('HANG','60')): os.kill(pid,signal.SIGINT); return
threading.Thread(target=watch,daemon=True).start()
gdb.execute("run")
try:
    f=gdb.selected_frame()
    if cur[0] is not None:
        sig=gdb.execute("p $_siginfo.si_signo",to_string=True).split()[-1]
        print("STOPPED in room",cur[0],"signal",sig)
        if sig in('11','2','6','8') and cur[0] not in db["bad"]: db["bad"].append(cur[0]); save()
except Exception as e: print("end:",e)
for c in ("bt 14","p $eip","x/6i $eip-12","info registers","info locals")+tuple(filter(None,os.environ.get('CMD','').split(';'))):
    try: gdb.execute(c)
    except Exception as e: print(c,e)
