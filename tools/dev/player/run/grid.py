WAIT=lambda v: True
def grid(k,want,room,dist=420,NX=15,NY=13,f='/tmp/w/w0.png',wait=1,fix=1):
    for r in rooms(k):
        if r!=room: continue
        P.wait(400,False); x=[x for x in P.things() if x['kind']==want][0]; t=x['a']; q=g.rd(t+0x38,'3f'); N=sorted(P.flood(),key=lambda n:abs(math.dist(n[:3],q)-dist)); N=[n for n in N if P.line((n[0],n[2]),(q[0],q[2]),n[1])] or N; n=N[0]
        last=None
        for i in range(400 if wait else 0):            # let it come to rest first
            v=g.rd(t+8,'2B')
            if v!=last: print(i*10,v,[int(z) for z in g.rd(t+0x38,'3f')],flush=True); last=v
            if v[0]!=5 and i>3 and WAIT(v): break
            g.w(P.me+0x544,'h',3000); g.run(10)
        q=g.rd(t+0x38,'3f'); N=sorted(P.flood(),key=lambda n:abs(math.dist(n[:3],q)-dist)); N=[n for n in N if P.line((n[0],n[2]),(q[0],q[2]),n[1])] or N; n=N[0]; A=g.rd(t+8,'4B')
        own45(); clean(t); g.w(P.me+0x38,'3f',*n[:3]); g.w(P.me+0x544,'h',3000); g.w('g_by_pad','i',0); P.on3(); put(**NORMAL); g.w(t+0x544,'h',30000); c=(q[0],q[1]+130,q[2]); g.w(P.me+0x92,'h',s16(int(math.atan2(c[0]-n[0],c[2]-n[2])*32768/math.pi)))
        def hold(T,m,*bt):
            for i in range(m): (bt or not fix) or (g.w(t+0x38,'3f',*q),g.w(t+8,'4B',*A)); a=g.rd(C3+64,'3f'); d=[T[j]-a[j] for j in range(3)]; look3(math.atan2(d[0],d[2]),math.atan2(d[1],math.hypot(d[0],d[2]))); g.run(2,'R1',*bt)
        hold(c,30); print('me',P.act(),'boss',g.rd(t+8,'4B'),flush=True); g.snap('aim0'); a=shot_(f); R=[]
        g.back('aim0'); fr=g.rd(C3+64,'6f'); at,ah=fr[:3],fr[3:]; dep=sum((c[j]-at[j])*ah[j] for j in range(3)); yaw=math.atan2(ah[0],ah[2]); rt=(-math.cos(yaw),0,math.sin(yaw)); up=[-ah[1]*math.sin(yaw),math.hypot(ah[0],ah[2]),-ah[1]*math.cos(yaw)]
        for iy in range(NY):
            for ix in range(NX):
                px,py=140+ix*380/(NX-1),20+iy*440/(NY-1); u,v=(px-320)/F*dep,-(py-240)/F*dep; T=[at[j]+ah[j]*dep+rt[j]*u+up[j]*v for j in range(3)]
                g.back('aim0'); hold(T,4); h0=g.rd(t+0x544,'h'); hold(T,2,'CIRCLE'); hold(T,10,'R1'); R.append((px,py,g.rd(t+0x544,'h')<h0)); len(R)==NX*NY//2+1 and print('middle: boss',g.rd(t+8,'4B'),[int(z) for z in g.rd(t+0x38,'3f')],'was',[int(z) for z in q],'ball0',[int(z) for z in g.rd(g.rd(t+0x1DC,'I'),'3f')],'aimed at',[int(z) for z in T],'me',P.act(),flush=True)
        from PIL import ImageDraw
        im=Image.open(f).convert('RGB').point(lambda v:min(255,int(v*2.2))); d=ImageDraw.Draw(im)
        for px,py,h in R: d.ellipse((px-3,py-3,px+3,py+3),fill=(60,255,60) if h else (255,40,40))
        im.save(f); print('hits',sum(h for *_,h in R),'of',len(R)); return
