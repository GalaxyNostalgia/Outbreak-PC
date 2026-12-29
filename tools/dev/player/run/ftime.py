def ftime(step=40,n=24):
    for r in rooms(2):
        if r!=32: continue
        P.wait(40,False); x=[x for x in P.things() if x['kind']==0x1d][0]; t=x['a']; own45(); clean(t); P.on3(); put(**NORMAL)
        for i in range(n):
            g.w(P.me+0x544,'h',3000); g.w(t+0x544,'h',30000); g.snap('f0'); out=[]
            q=g.rd(t+0x38,'3f'); N=sorted(P.flood(),key=lambda n:abs(math.dist(n[:3],q)-420)); N=[n for n in N if P.line((n[0],n[2]),(q[0],q[2]),n[1])] or N; p=N[0]
            for pad in (0,1):
                g.back('f0'); g.w('g_by_pad','i',pad); g.w(P.me+0x38,'3f',*p[:3]); g.w(P.me+0x92,'h',s16(int(math.atan2(q[0]-p[0],q[2]-p[2])*32768/math.pi)))
                def hold(m_,*bt):
                    for _ in range(m_):
                        c=g.rd(g.rd(t+0x1DC,'I'),'3f'); a=g.rd(C3+64,'3f'); d=[c[j]-a[j] for j in range(3)]; look3(math.atan2(d[0],d[2]),math.atan2(d[1],math.hypot(d[0],d[2]))); g.run(2,'R1',*bt); g.w('g_by_pad','i',pad)
                hold(30); s=P.act(); v=g.rd(t+8,'4B'); r0=P.rounds() if hasattr(P,'rounds') else '-'; h0=g.rd(t+0x544,'h'); hold(2,'CIRCLE'); s2=P.act(); hold(12); out.append(('pad' if pad else 'mouse','me',s,s2,'boss',v,'HIT %d'%(h0-g.rd(t+0x544,'h')) if g.rd(t+0x544,'h')<h0 else 'no hit','sees',g.rd(t+0xBF8,'4h')))
            print(i*step+40,p[:3],*out,flush=True); g.back('f0'); g.run(step)
        return
