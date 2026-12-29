STEP=[60]
def S(name,f):                  # one step: a snapshot before it, what went wrong if it does
    g.snap('_t')
    g.limit=time.time()+STEP[0]
    try: f(); g.limit=0; mark(name); return True
    except (Stuck,StopIteration,IndexError,Exception) as e:
        g.limit=0; g.shot('/tmp/w/stuck_%s.png'%name)
        print('!!',name,repr(e)[:200],'room',P.room(),[int(v) for v in P.pos()],P.act(),P.state(),'hp',P.hp(),flush=True); return False
def Z():
    for z in P.zones():
        if z['kind'] in (0,1,2,3,4,6,7): print('  k%d %s (%d,%d) y%d on%d%s'%(z['kind'],z['p'][:4],z['x'],z['z'],z['y'][0],z['on'],' LOCKED' if z['kind']==0 and P.locked(z) else ''))
