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
    signal.alarm(14)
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
    if P.busy():
        STUCK[0]+=1; g.run(40) if STUCK[0]%4 else g.tap(random.choice(('CIRCLE','CROSS')),4,40)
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
        for i in range(5): g.tap(random.choice(('UP','DOWN','LEFT','RIGHT')),4,16)
        g.tap('CROSS',4,40); shut(); return 'options'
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
ROOMS=collections.Counter(); STUCK=[0]
def roam(n,seconds,seed=1):
    random.seed(seed); t=time.time(); c=collections.Counter(); seen=collections.Counter(); ROOMS.clear(); last='s%d'%n; g.back(last); k=0
    while time.time()-t<seconds:
        try:
            w=turn1(); c[w]+=1; k+=1
            if k%10==0 and P.state()[0]==2 and P.hp()>0: g.snap('r%d'%n); last='r%d'%n
        except Exception as e:
            if 'Crash' not in type(e).__name__:
                if 'busy' in str(e): print('STUCK at',g.vb,P.state(),P.act(),P.msg(),P.room(),P.pos()); STUCK[0]=0; g.back('s%d'%n)
                elif 'too long' in str(e): break
                else: print('ERR',repr(e)[:150])
                continue
            s=str(e); key=re.sub(r'\([0-9a-f]+\)','',s)[:150]; seen[key]+=1
            if seen[key]==1: print('CRASH room',P.room() if 0 else '',g.vb,w if k else '',s[:600]); 
            g.back(last)
            for i in range(random.randint(1,5)): random.random()
    g.snap('end%d'%n); print(n,'vb',g.vb,'room',P.room(),'hp',P.hp(),dict(c),'rooms',dict(ROOMS),'crashes',dict(seen))
