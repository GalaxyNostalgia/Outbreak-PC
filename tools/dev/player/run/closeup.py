# closeup.py: third person: every place in every room that asks or shows something: does its own camera come, and ours again after it? closeups(k)
NAME='q'
exec(open('/tmp/w/tpvis.py').read(),globals())
def age(): return g.rd('pc_vblank_count','I')-g.rd(C3,'I')
def closeups(k,most=7,only=None):
    n=own=bad=0
    for r in rooms(k):
        if only and r not in only: continue
        try:
            for i in range(20):
                if P.state()[0]==2 and not P.busy(): break
                g.run(30)
            g.snap('room'); Z=[z for z in P.zones() if z['kind'] in (3,5,7) and z['on']]; seen=set(); c=0
            for z in Z:
                key=(z['kind'],z['p'][0],round(z['x']/80),round(z['z']/80))
                if key in seen or c>=most: continue
                seen.add(key); g.back('room'); P.flood(); q=P.reach(z,70)
                if not q: continue
                f,_=P.floor(q[0],z['y'][0]+60,q[1]); g.w(P.me+0x38,'3f',q[0],f,q[1]); g.run(4); P.face(z['x'],z['z']); g.run(10,'UP'); g.run(6); c+=1
                if age()>6: continue
                P.press(); g.run(50); a=age(); act=P.act(); m=P.msg(); st=P.state(); h=P.hp()
                if a<=6 and act[1]<12 and m==(1,1): continue       # nothing happened
                n+=1; own+=a>6
                for i in range(40):         # out of it again
                    if age()<=6 and not P.busy() and P.msg()==(1,1) and not P.menu() and i>1: break
                    g.run(4,'CROSS' if i%3 else 'CIRCLE'); g.run(26)
                if (age()>6 or P.busy()) and P.room()==r:
                    bad+=1; print('  room',r,'zone',key,'camera stays away',age(),P.act(),P.state(),P.msg(),P.menu(),flush=True); g.draw(1); g.run(6); g.shot('/tmp/w/cl_%d_%d_%d.png'%(k,r,c),(480,360)); g.draw(0)
        except (Stuck,Crash,IndexError) as e: print('  room',r,repr(e)[:110],flush=True)
    print('scenario',k,'places that did something',n,'with a camera of their own',own,'ours did not come back',bad,flush=True)
