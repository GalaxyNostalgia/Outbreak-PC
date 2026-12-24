# rooms.py (gdb): visits a scenario's rooms one after another by their exits, STAY ticks each. What is known is kept
# in $MAP (json): "exits" room -> [kind, id, room2, id2], "seen" rooms, "bad" rooms (a crash or a hang there).
import gdb,struct,os,json,threading,time,signal
gdb.execute("set pagination off");gdb.execute("set confirm off")
MAP=os.environ.get('MAP','/tmp/claude-0/map.json'); STAY=int(os.environ.get('STAY','450')); FROM=int(os.environ.get('FROM','5750'))
FIRST=int(os.environ.get('FIRST',str(STAY)))
ONLY=[int(x) for x in os.environ.get('ONLY','').split(',') if x]
NONLY=max(1,len(ONLY))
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
EVERY=int(os.environ.get('EVERY','100000'))   # lists the room's things every so many ticks
CALLS=[]   # what the main loop calls once the game is stopped, before going on
CALL=[x.split(':',1) for x in os.environ.get('CALL','').split(';') if x]   # room+tick:expression;... called then
GIVE=[int(x,0) for x in os.environ.get('GIVE','').split(',') if x]   # room,tick,item: our player gets it
ISZ=int(os.environ.get('ISZ','60'))
MOVE=[int(x) for x in os.environ.get('MOVE','').split(',') if x]   # room,tick,model,x,y,z: puts the things of that model there
PUT=[int(x) for x in os.environ.get('PUT','').split(',') if x]   # room,tick,x,y,z: puts our player there
POKE=[(p.split(',')[0],)+tuple(int(x,0) for x in p.split(',')[1:]) for p in os.environ.get('POKE','').split(';') if p]
FLAGS=[int(x) for x in os.environ.get('FLAGS','').split(',') if x]   # scene flags to set (an enemy set's `flag`)
class K(gdb.Breakpoint):
    def stop(self):
        f,at,a,b=POKE[0]; vb=int(gdb.parse_and_eval(VB))
        if self.location!='*'+f or vb<at: return False
        POKE.pop(0); self.enabled=bool(POKE) and '*'+POKE[0][0]==self.location
        t=rd(int(gdb.parse_and_eval('$esp'))+4,'<I')[0]
        w(t+0x11C,'<I',A('((DrawObjFull*)&D_00476DD0)[0]')); w(t+8,'<4B',a,b,0xFF if a==3 else 0,0)
        print("POKE vb",vb,"act",a,b,"kind",hex(rd(t+3,'<B')[0]),"hp",rd(t+0x544,'<h')[0],flush=True); return False
FLAGLOG=os.environ.get('FLAGLOG')   # says when scene flags change
HPSET=[int(x,0) for x in os.environ.get('HPSET','').split(',') if x]   # model,vb,hp: the things of that model get it
PUTS=[1]*int(os.environ.get('PUTN','99'))
class S(gdb.Breakpoint):
    fl=None
    n=0; last=None; done=False; warps=0
    def stop(self):
        beat[0]=time.time(); g=A('D_0048BF60'); o=A('D_00306590'); st=rd(g,'<b')[0]
        if st!=2: self.n=0; return False
        vb=int(gdb.parse_and_eval(VB)) if VB else 0
        room=rd(o+0x1C,'<H')[0]
        self.n+=1
        if FLAGLOG:
            F=rd(int(gdb.parse_and_eval('(unsigned)&D_0048AC10+0xFB0')),'<32I')
            if F!=self.fl:
                if self.fl: print('FLAGS vb',vb,['%s%d'%('+' if F[i]>>b&1 else '-',i*32+b) for i in range(32) for b in range(32) if (F[i]^self.fl[i])>>b&1][:40],flush=True)
                self.fl=F
        P=A('((DrawObjFull*)&D_00476DD0)[0]')
        if self.n>5 and vb>=FROM: w(P+0x544,'<h',int(os.environ.get('USHP','2000')))
        if PUT and room==PUT[0] and self.n==PUT[1] and PUTS.pop(0) if PUTS else False: w(P+0x38,'<3f',*PUT[2:5]); w(P+0x44,'<3f',*PUT[2:5]); PUT[5:] and (w(P+0x92,'<h',PUT[5]),w(P+0xC4C,'<h',PUT[5])); print('PUT',vb,flush=True)
        if CALL and CALL[0][0]=='%d+%d'%(room,self.n): CALLS.append('p '+CALL.pop(0)[1]); return True
        if GIVE and room==GIVE[0] and self.n==GIVE[1]:
            I=A('game__D_003967D0') if False else int(gdb.parse_and_eval("(unsigned)&D_003967D0"))
            for k in range(256):
                e=I+k*ISZ
                if rd(e+6,'<H')[0]==GIVE[2]:
                    CALLS.append("p ((signed char(*)(unsigned,unsigned,unsigned,unsigned))game__func_005C4900)(%d,0,0,%d)"%(P,k)); CALLS.append('p ((void(*)(unsigned,unsigned))game__func_005C1A60)(%d,%d)'%(P,k)); w(e+0x28,'<h',1); return True
        if HPSET and vb>=HPSET[1]:
            q=rd(A('D_0023BDF4'),'<I')[0]
            while q:
                if rd(q+3,'<B')[0]==HPSET[0]: print('HP of',hex(HPSET[0]),rd(q+0x544,'<h')[0],'->',HPSET[2],'vb',vb,flush=True); w(q+0x544,'<h',HPSET[2])
                q=rd(q+0x1C,'<I')[0]
            HPSET.clear()
        if MOVE and room==MOVE[0] and self.n==MOVE[1]:
            q=rd(A('D_0023BDF4'),'<I')[0]
            while q:
                if rd(q+3,'<B')[0]==MOVE[2]: w(q+0x38,'<3f',*MOVE[3:]); w(q+0x44,'<3f',*MOVE[3:]); print('MOVE',vb,flush=True)
                q=rd(q+0x1C,'<I')[0]
        if room!=self.last:
            self.last=room; cur[0]=room; print("ROOM",room,"vb",vb,"pos",[round(v) for v in rd(P+0x38,'<3f')],flush=True)
        if self.n==200 and room not in db["seen"]: db["seen"].append(room); save()
        if self.n==150 or self.n==STAY-10 or self.n%EVERY==0:
            q=rd(A('D_0023BDF4'),'<I')[0]; L=[]
            while q and len(L)<40:
                b=rd(q,'<12B'); L.append("h%d "%rd(q+0x544,'<h')[0]+"%02x%s:%d.%d.%d(%d,%d,%d)"%(b[3],'' if b[1] else '-',b[8],b[9],b[10],*[round(v) if v==v else -9999 for v in rd(q+0x38,'<3f')])); q=rd(q+0x1C,'<I')[0]
            print("THINGS",room,'vb',vb,'us',[round(v) for v in rd(P+0x38,'<3f')],'act',rd(P+8,'<4B'),'hp',rd(P+0x544,'<h')[0],L,flush=True)
        if self.n==int(os.environ.get('ZONES') or -1):
            z=rd(A('D_0023BD90'),'<I')[0]; k=0
            while z and k<200:
                c=rd(z,'<10i'); print("ZONE",hex(z)[-5:],"kind",hex(rd(z+0x30,'<B')[0]),"on",rd(z+0x3C,'<B')[0],"x",min(c[0:8:2]),max(c[0:8:2]),"z",min(c[1:8:2]),max(c[1:8:2]),"y",c[8],c[9],[hex(v&0xffffffff) for v in rd(z+0x40,'<14i')],flush=True)
                z=rd(z+0x28,'<I')[0]; k+=1
        if self.n==20:
            z=zones(); db["exits"][str(room)]=z; save(); print("EXITS",room,z,flush=True)
        if self.n>=(STAY if self.warps>=NONLY else FIRST) and vb>=FROM and not self.done:
            if room not in db["seen"]: db["seen"].append(room); save()
            e=pick()
            if e is None:
                print("NO MORE ROOMS",flush=True); self.done=True
                return bool(os.environ.get('END','1')=='1')
            cur[0]=e[2]; self.n=0; self.warps+=1
            w(g+0x35,'<B',e[3]&0xFF); w(g+0x37,'<B',{0:1,1:2,6:4}[e[0]]); w(o+0x20,'<2H',rd(o+0x1A,'<H')[0],e[2]); w(o+0x18,'<B',1)
            for f in FLAGS:
                a=int(gdb.parse_and_eval('(unsigned)&D_0048AC10+0xFB0'))+(f>>5)*4; w(a,'<I',rd(a,'<I')[0]|1<<(f&31))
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
while CALLS:
    while CALLS:
        c=CALLS.pop(0); print("CALL",c,gdb.execute(c,to_string=True),flush=True); beat[0]=time.time()
    gdb.execute("continue")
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
