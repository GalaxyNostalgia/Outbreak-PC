# camhit.py: does the shot hit what the crosshair is on, whatever the camera page says? camhit(k, settings): each at three distances, and beside the enemy
exec(open('/tmp/w/camset.py').read(),globals())
C3=g.addr('camera3_state')
def shot(far,beside,yaw,t):
    p=P.pos(); look3(yaw,-.05); last=None
    def hold(n,*b):
        for k in range(n):
            f=g.rd(C3+64,'9f'); a,n0=f[0:3],f[6:9]; y=yaw+beside
            # a place on the camera's line, far from him (its middle at the crosshair's height where that lets it stand)
            q=(n0[0]+math.sin(yaw)*far+ (a[0]-n0[0]+ (n0[0]-a[0])*0) *0,p[1],n0[2]+math.cos(yaw)*far)
            c=(a[0]-n0[0])*math.cos(yaw)-(a[2]-n0[2])*math.sin(yaw)     # the camera's way to the side
            q=(p[0]+math.sin(yaw)*far+math.cos(yaw)*(c+beside),p[1],p[2]+math.cos(yaw)*far-math.sin(yaw)*(c+beside))
            g.w(t+0x38,'3f',*q); aimat=p[1]+110; d=math.hypot(q[0]-a[0],q[2]-a[2]); look3(yaw,math.atan2(aimat-a[1],d)); g.run(2,'R1',*b)
    hold(25); h=g.rd(t+0x544,'h'); hold(2,'CIRCLE'); hold(20); return h-g.rd(t+0x544,'h')
def camhit(sets,dists=(110,250,450)):
    p=P.pos(); g.w(P.me+0x544,'h',3000); yaw=max((a*math.pi/8 for a in range(16)),key=lambda y: next((r for r in range(700,100,-50) if P.line((p[0],p[2]),(p[0]+math.sin(y)*r,p[2]+math.cos(y)*r),p[1])),0))
    t=next(t['a'] for t in P.things() if t['hp']>0 and t['vis'] and t['act'][0]==1 and abs(t['pos'][1]-p[1])<60); g.w(P.me+0x92,'h',s16(int(yaw*32768/math.pi))); g.snap('ch')
    for s in sets:
        r=[]
        for d in dists:
            for b in (0,60):
                g.back('ch'); P.on3(); put(**{**NORMAL,**s}); g.w(t+0x544,'h',900); r.append(shot(d,b,yaw,t))
        print(s,'on it:',r[0::2],'60 beside:',r[1::2])
    g.back('ch')
def alone(t):                   # the other enemies out of the way
    for x in P.things():
        if x['a']!=t: g.w(x['a']+0x38,'3f',P.pos()[0],-3000.,P.pos()[2]); g.w(x['a']+0x544,'h',0)
def width(t,yaw,far,sets,step=12,most=132):     # for each setting: which places beside the crosshair's line are hit
    for s in sets:
        r=''
        for b in range(-most,most+1,step):
            g.back('ch'); P.on3(); put(**{**NORMAL,**s}); alone(t); g.w(t+0x544,'h',900); r+='#' if shot(far,b,yaw,t)>0 else '.'
        print('%4d'%far,r[:len(r)//2]+'|'+r[len(r)//2]+'|'+r[len(r)//2+1:],s)
