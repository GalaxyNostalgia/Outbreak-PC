exec(open('/tmp/w/fstart.py').read(),globals()); LIMIT=280
def way1():
    boot(); P.go(7990,12950,near=30); P.face(8300,12950); g.run(60,'UP'); P.wait(1500)
    for n in (0,1,2): readf([z for z in P.zones() if z['kind']==5 and z['p'][0]==n][0])
    walkin(9165,12720); P.wait(1500); P.take(12000); g.run(60); P.wait()
    try: P.door(2)
    except Stuck: pass
    P.use(12000); P.wait(); g.snap('unl'); print('unlocked',P.room(),g.vb)
