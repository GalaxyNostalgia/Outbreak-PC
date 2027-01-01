# roam.py: one player of File 2 walks about at random in a scenario: items, doors, shots, blows, the menus' pages, the map, calls, files.
import random, signal, time, re, collections
exec(open('/tmp/w/scen.py').read(),globals())
class TooLong(Exception): pass
def _ring(sig,f):
    q=f
    while q:
        if q.f_code.co_filename.endswith('game.py'): return signal.setitimer(signal.ITIMER_REAL,.05)
        q=q.f_back
    raise TooLong()
signal.signal(signal.SIGALRM,_ring)
def quiet(f,*a,**k):
    signal.alarm(45)
    try: return f(*a,**k)
    except BaseException as e:
        if 'Crash' in type(e).__name__: raise
        return None
    finally: signal.alarm(0)
def shut():
    for i in range(8):
        if not P.menu(): return
        g.tap('CROSS',4,24)
    g.tap('START',4,30)
def turn1():
    if 0<P.hp()<1500: g.w(P.me+0x540,'h',2000)
    if P.state()[0]!=2: g.run(60,*(['START'] if P.state()[0] in(4,14) else [])); return 'waits'
    if P.held(): quiet(P.shake); return 'shakes'
    if P.act()[0]==1 and P.act()[1]==0x34: quiet(P.climb,random.choice(('UP','DOWN'))); return 'climbs'
    if P.busy():
        STUCK[0]+=1; P.menu() and STUCK[0]%5==4 and g.tap('START',4,40); g.run(40) if STUCK[0]%4 else g.tap(random.choice(('CIRCLE','CROSS')),4,40)
        if STUCK[0]>60: raise TooLong('busy')
        return 'busy'
    STUCK[0]=0
    w=random.choice(('item','item','door','door','door','walk','shoot','hit','menu','map','call','file','edge','options','mix'))
    if w=='item':
        t=[t for t in P.items() if t['owner']<=0 and t['pos'][0]]
        if t: t=random.choice(t); quiet(P.take,i=t['i'],tries=2); return 'item'
    if w=='door':
        z=[z['p'][6] if z['kind']==6 else z['p'][1] for z in P.zones() if z['kind'] in(0,1,6)]
        if z: r=random.choice(z); quiet(P.door,r,tries=2); ROOMS[P.room()]+=1; return 'door'
    if w=='shoot':
        f=P.foes(900)
        if f: quiet(P.equip); quiet(P.shoot,f[0],3); return 'shoots'
    if w=='hit': quiet(P.club); return 'hits'
    if w in('menu','mix'):
        g.tap('START',4,40)
        for i in range(random.randint(2,14)): g.tap(random.choice(('UP','DOWN','LEFT','RIGHT','CIRCLE','CIRCLE','L1','R1','TRIANGLE','SQUARE')),4,16)
        shut(); return 'menu'
    if w=='map':
        g.tap('TRIANGLE',4,60)
        for i in range(4): g.tap(random.choice(('UP','DOWN','LEFT','RIGHT','L1','R1','SQUARE')),6,20)
        g.tap('CROSS',4,40); shut(); return 'map'
    if w=='options':
        g.tap('SELECT',4,60)
        g.tap('DOWN',4,16); g.tap('DOWN',4,16)      # (not the kind of controller: the player's buttons would change)
        for i in range(4): g.tap(random.choice(('DOWN','LEFT','RIGHT')),4,16)
        g.tap('SELECT',4,40); shut(); return 'options'
    if w=='call': g.run(8,stick=random.choice(((128,0),(128,255),(0,128),(255,128)))) if 0 else g.tap('SQUARE',4,30); return 'call'
    if w=='file':
        z=[z for z in P.zones() if z['kind'] in(5,3,128) and z['on']]
        if z:
            z=random.choice(z)
            quiet(P.go,z['x'],z['z'],near=70,limit=900); quiet(P.face,z['x'],z['z']); g.tap('CIRCLE',4,40); g.tap(random.choice(('LEFT','CIRCLE','CROSS')),4,30); g.tap('CIRCLE',4,40); shut(); return 'zone'
    if w=='edge':
        e=quiet(P.hops)
        if e: k,x,z,h=random.choice(e)[:4]; quiet(P.hop,x,z,h); return 'hop'
    quiet(P.flood)
    if getattr(P,'nodes',None): n=random.choice(list(P.nodes)); quiet(P.go,n[0],n[2],limit=900)
    return 'walks'
# every input since the last snapshot is written down, so that a crash can be played again: replay('crash1')
REC=[]; KEPT={}
if not hasattr(g,'plain'):
    g.plain=(g.cmd,g.w,g.back,g.snap)
def _cmd(s):
    if s.split()[0] in('run','call','key'): REC.append(('c',s))
    return g.plain[0](s)
def _w(a,f,*v): REC.append(('w',g.addr(a),f,v)); return g.plain[1](a,f,*v)
def _back(n): r=g.plain[2](n); REC.clear(); return r
def _snap(n=None): r=g.plain[3](n); REC.clear(); return r
g.cmd,g.w,g.back,g.snap=_cmd,_w,_back,_snap
def keep(last):
    n='crash%d'%(len(KEPT)+1); KEPT[n]=[r for r in REC]; g.snaps[n]=g.snaps.pop(last); return n
def replay(n,but=0):
    g.back(n); R=KEPT[n]
    for r in R[:len(R)-but]: g.plain[0](r[1]) if r[0]=='c' else g.plain[1](r[1],r[2],*r[3])
    g.vb=0
ROOMS=collections.Counter(); STUCK=[0]
def roam(n,seconds,seed=1):
    random.seed(seed); t=time.time(); c=collections.Counter(); seen=collections.Counter(); ROOMS.clear(); last='s%d'%n; g.back(last); k=0; P.on3(bool(seed%2))
    while time.time()-t<seconds:
        try:
            w=turn1(); c[w]+=1; k+=1
            if k%10==0 and P.state()[0]==2 and P.hp()>0: g.snap('r%d'%n); last='r%d'%n
        except Exception as e:
            if 'Crash' not in type(e).__name__:
                if 'busy' in str(e): print('STUCK at',g.vb,P.state(),P.act(),P.msg(),P.room(),P.pos()); STUCK[0]=0; g.snap('stuck%d_%d'%(n,k)); last='s%d'%n; g.back(last)
                elif 'too long' in str(e): break
                else: print('ERR',repr(e)[:150])
                continue
            s=str(e); key=re.sub(r'\([0-9a-f]+\)','',s)[:150]; seen[key]+=1
            if seen[key]==1: 
                kn=''
                if last[0]=='r': kn=keep(last); last='s%d'%n
                print('CRASH',kn,g.vb,w if k else '',s[:600])
            g.back(last)
            for i in range(random.randint(1,5)): random.random()
    g.snap('end%d'%n); print(n,'vb',g.vb,'room',P.room(),'hp',P.hp(),dict(c),'rooms',dict(ROOMS),'crashes',dict(seen))
