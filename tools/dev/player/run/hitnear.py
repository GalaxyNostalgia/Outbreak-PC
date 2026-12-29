# hitall.py: each gun of a scenario in third person with the mouse: a zombie at 230 (and 450), the crosshair on him and 120 beside him. hitall(k, ids)
exec(open('/tmp/w/outline.py').read(),globals()); exec(open('/tmp/w/weapons.py').read().split("def tryone")[0].split("B=g.addr")[1].join(["B=g.addr",""]),globals())
def hitall(k,ids,fars=(230,450)):
    ok=False
    for r in rooms(k):
        g.run(60); P.wait(300,False); Z=[t for t in P.things() if t['kind']==1 and t['hp']>0 and t['vis'] and t['act'][0]==1]; p=P.pos()
        if not Z or P.state()[0]!=2: continue
        L=[a*math.pi/12 for a in range(24) if P.line((p[0],p[2]),(p[0]+math.sin(a*math.pi/12)*FARL,p[2]+math.cos(a*math.pi/12)*FARL),p[1])]
        for t in Z if L else ():         # one that stands up when he is put there
            g.snap('try'); q0=(p[0]+math.sin(L[0])*FARL*.6,p[1],p[2]+math.cos(L[0])*FARL*.6); clean(t['a']); HOLD[:]=[(1,0,1,0)]; SHOW[0]=1; g.w(P.me+0x544,'h',3000); own45(); P.on3(); put(**NORMAL); aimpt(t['a'],q0,(q0[0],p[1]+120,q0[2]),40); b=balls(t['a']); g.back('try')
            if b and max(x[1] for x in b)-p[1]>110 and all(math.dist((x[0],x[2]),(q0[0],q0[2]))<90 for x in b): Z=[t]; ok=True; break
        if ok: break
    if not ok: print('scenario',k,'no room'); return
    y=L[0]; t=Z[0]['a']; print('scenario',k,'room',r,flush=True); g.snap('r0')
    for id in ids:
        out=[]
        for far in fars:
            for off in (0,120):
                g.back('r0'); HOLD[:]=[(1,0,1,0)]; SHOW[0]=1; g.w(P.me+0x544,'h',3000)
                try: i=weapon(id); give(i); P.equip(id); P.wait()
                except Exception as e: out.append(repr(e)[:50]); continue
                if P.rounds()<=0: g.w(B+i*60+0x24,'h',9)
                clean(t); P.on3(); put(**NORMAL); g.w('g_by_pad','i',0); g.w(t+0x544,'h',9000); q0=(p[0]+math.sin(y)*far,p[1],p[2]+math.cos(y)*far); g.w(P.me+0x92,'h',s16(int(y*32768/math.pi)))
                aimpt(t,q0,(q0[0],p[1]+120,q0[2]),50); b=sorted(balls(t),key=lambda x:x[1])[len(balls(t))//2]; T=(b[0]+math.cos(y)*off,b[1],b[2]-math.sin(y)*off); aimpt(t,q0,T,12)
                if far==230 and not off: g.snap('pp'); shot_('/tmp/w/ha_%d_%d.png'%(k,id)); g.back('pp')
                n0=P.rounds(); h0=g.rd(t+0x544,'h'); a=P.act()[:2]; aimpt(t,q0,T,3,'CIRCLE'); aimpt(t,q0,T,45); FREE[0]=0; g.run(60); out.append(('beside' if off else 'ON',far,'dmg',h0-g.rd(t+0x544,'h'),'rounds',n0-P.rounds(),a if a!=(2,1) else ''))
        print(' weapon',id,*out,flush=True)
    SHOW[0]=0
