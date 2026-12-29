K=4
exec(open("/tmp/w/whole.py").read(),globals())
exec(open("/tmp/w/go.py").read(),globals())
def get(id,tries=5):
    for k in range(tries):
        if has(id): return
        o=[x['owner'] for x in P.items() if x['id']==id]
        try:
            if o and o[0]==0: pocket((id,)); fetch(id,1)
            elif o: pocket((id,)); letgo(id)
            else: raise Stuck('no item %d here'%id)
        except (Stuck,StopIteration) as e: print('  get',id,repr(e)[:90],flush=True); g.run(80)
    if not has(id): raise Stuck('no %d'%id)
JUNK=(103,)+tuple(JUNK)
def door():                                 # the office door's number of this game
    b=g.rd(g.addr('D_0048AC10')+4,'I'); n=3 if b&8 else 2 if b&4 else 1 if b&2 else 0; return tuple(g.bytes(g.addr('D_006D5CC0')+4*n,4))
def letgo(id):                              # the partner who has it drops it (the game's own way to drop an item)
    for x in P.items():
        if x['id']==id and x['owner'] not in (0,1): k=x['owner']-1; g.call('func_005C13D0',mate(k),x['i']); g.run(2); g.call('func_005C4900',P.me,0,0,x['i']); g.call('func_005C1A60',P.me,x['i']); g.run(4); print('   partner',k,'gave',id,P.slots(),flush=True)
def up32(): P.room()==30 and P.door(31); P.room()==31 and P.door(32); g.run(20); crate3()
def r29():
    P.room()==41 and P.door(43); P.room()==43 and P.door(29); P.room()!=29 and P.door(29)
WAY=[('radio',start4),('tag',tag),('yard',yard),('ext',ext),('keypad',lambda: keypad(door())),('r43',lambda: P.door(43)),('r41',lambda: P.door(41)),('r32',lambda: P.door(32)),('crate',crate),('r30',lambda: P.door(30)),
 ('safe',lambda: safe((3,2,7))),('k9',lambda: get(10209)),('up',up32),('r29b',r29),('r45',lambda: by(10)),('k8',lambda: get(10208)),('r29c',r29)]
def way(names=None):
    for n,f in WAY:
        if names and n not in names: continue
        for k in range(4):
            if S(n,f): break
            if k<3: g.back('_t'); g.run(37*(k+1)); print('   again',n,flush=True)
        else: print('STOPPED at',n); Z(); look(); print(P.slots()); return False
        for s in list(g.snaps)[:-6]:
            pass
    return True
boots(4); P.on3(); partners(0); helped(); way()
