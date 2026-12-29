# whole.py: a whole scenario with the third-person camera (set K first): boots(K); P.on3(); partners(0); helped(); go2(). helped() keeps his health up.
exec(open('/tmp/w/boots.py').read(),globals()); LIMIT=100000; g.limit=0
import os; os.makedirs('/tmp/w/way',exist_ok=True); NS=[0]; ON=[0,0]
def mark(n):
    g.snap(n); NS[0]+=1; g.draw(1); g.run(6); g.shot('/tmp/w/way/s%d_%02d_%s.png'%(K,NS[0],n),(480,360)); g.draw(0); a=g.rd('pc_vblank_count','I')-g.rd(C3,'I')
    assert g.rd('g_by_pad','i')==0        # (aimed with the mouse: no help)
    print('*',n,'room',P.room(),'vb',g.vb,'hp',P.hp(),'third person %s'%('on' if a<6 else 'OFF %d'%a),flush=True)
def partners(on): g.w(g.addr('settings')+120+4*8,'i',on)
def helped(low=1200):       # his health never runs out: these runs are about the camera, not about the fights
    o=type(g).run.__get__(g)
    def run(n=1,*b,stick=None):
        o(n,*b,stick=stick)
        if 0<=g.rd(P.me+0x544,'h')<low: g.w(P.me+0x544,'h',2300)
        g.w(P.me+0xBAC,'I',0)                                               # (nor does the virus win)
    g.run=run
JUNK={2:(301,300,302,309,250,254,200,1,13507),3:(300,301,302,309,250,200,112,12805,0),4:(300,301,302,309,250,254,455,0),5:(300,301,302,309,250,257,262,207,0)}[K]
def pocket(keep=()):        # a free pocket for what he is about to take
    for id in JUNK:
        if not all(P.slots()): return
        if id not in keep: drop(id)
import importlib,play as _pl; _take=importlib.reload(_pl).Player.take; _pl.Crash=Crash
def take(self,*a,**k): pocket((a[0],) if a else ()); return _take(self,*a,**k)
type(P).take=take
_m=mark
for n in {2:(1,2),3:(2,3),4:(4,),5:(5,)}[K]: exec(open('/home/claude/outbreak-pc/tools/dev/player/s%d.py'%n).read(),globals())
mark=_m
def drop(*ids):             # makes room: what isn't needed any more
    for id in ids:
        if not all(P.slots()): return
        for t in P.slots():
            if t and t[1]==id: g.call('func_005C13D0',P.me,t[0]); print('  dropped',id,P.slots())
