# exact.py: third person: is an enemy hit exactly when the crosshair is on his drawn body? (server from save_c5; weapons(1,[]) first, its snapshot 'spot')
# zone(id, far): which places beside the line are hit, with the mouse and with the controller; body(id, far): against the picture
exec(open('/tmp/w/camhit.py').read(),globals())
from PIL import Image, ImageChops
B=g.addr('D_003967D0')
def hand_out(id):
    i=next(i for i in range(256) if g.rd(B+i*60,'b') and g.rd(B+i*60+6,'H')==id); g.call('func_005C4900',P.me,0,0,i); g.call('func_005C1A60',P.me,i); g.w(B+i*60+0x28,'h',1); g.run(4)
def ready(id):
    g.back('spot'); hand_out(id); P.equip(id); P.wait(); g.w(P.me+0x544,'h',3000); p=P.pos()
    y=max((a*math.pi/8 for a in range(16)),key=lambda y: next((r for r in range(700,100,-50) if P.line((p[0],p[2]),(p[0]+math.sin(y)*r,p[2]+math.cos(y)*r),p[1])),0))
    t=next(t['a'] for t in P.things() if t['hp']>0 and t['vis'] and t['act'][0]==1 and abs(t['pos'][1]-p[1])<60)
    g.w(P.me+0x92,'h',s16(int(y*32768/math.pi))); P.on3(); put(**NORMAL); alone(t); g.w(t+0x544,'h',9000)
    for i in range(4):          # (the partners would shoot at him too)
        o=g.addr('D_00476DD0')+i*0x10E0
        if o!=P.me: g.w(o+0x38,'3f',p[0]+4000,p[1]-3000,p[2]); g.w(o,'b',0)
    g.run(4); g.snap('ch'); return y,t
def zone(id,far,step=12,most=132):
    y,t=ready(id)
    for pad in (0,1):
        r=''
        for b in range(-most,most+1,step):
            g.back('ch'); g.call('camera3_by_pad',pad); r+='#' if shot(far,b,y,t)>0 else '.'
        print('weapon %3d at %3d'%(id,far),r[:len(r)//2]+'|'+r[len(r)//2]+'|'+r[len(r)//2+1:],'controller' if pad else 'mouse',flush=True)
def keep(t,y,far,b,high,n,*bt):          # he stands far off, b beside the line; the crosshair at that height of him
    for k in range(n):
        f=g.rd(C3+64,'9f'); a,n0=f[0:3],f[6:9]; p=P.pos(); c=(a[0]-n0[0])*math.cos(y)-(a[2]-n0[2])*math.sin(y)
        q=(p[0]+math.sin(y)*far+math.cos(y)*(c+b),p[1],p[2]+math.cos(y)*far-math.sin(y)*(c+b)); g.w(t+0x38,'3f',*q)
        look3(y,math.atan2(p[1]+high-a[1],math.hypot(q[0]-a[0],q[2]-a[2]))); g.run(2,'R1',*bt)
def centre(f,w=640,h=480): g.draw(1); g.run(6,'R1'); g.shot(f,(w,h)); g.draw(0); return Image.open(f).convert('RGB').crop((w//2-2,h//2-2,w//2+2,h//2+2))
def body(id,far,bs,highs):
    y,t=ready(id); n={}; odd=[]
    for h in highs:
        row=''
        for b in bs:
            g.back('ch'); keep(t,y,far,b,h,22); g.snap('aim'); q=g.rd(t+0x38,'3f'); a=centre('/tmp/w/ex_a.png'); g.back('aim'); g.w(t+0x38,'3f',q[0],-3000.,q[2]); c=centre('/tmp/w/ex_b.png')
            on=sum(max(p)>2 for p in ImageChops.difference(a,c).getdata())>=8
            g.back('aim'); h0=g.rd(t+0x544,'h'); keep(t,y,far,b,h,2,'CIRCLE'); keep(t,y,far,b,h,18); hit=g.rd(t+0x544,'h')<h0
            n[on,hit]=n.get((on,hit),0)+1; row+={(1,1):'#',(1,0):'o',(0,1):'+',(0,0):'.'}[int(on),int(hit)]
        print('%4d high %3d  %s'%(far,h,row),flush=True)
    print('on him and hit',n.get((True,True),0),' on him, NOT hit (o)',n.get((True,False),0),' beside him, hit (+)',n.get((False,True),0),' beside, not hit',n.get((False,False),0))
KIND={}
def others(k,want=None,most=30):  # every kind of enemy of scenario k that stands in a room: hits against the picture
    for r in rooms(k):
        try:
            g.run(60); T=[x for x in P.things() if x['hp']>0 and x['vis'] and x['kind'] not in KIND and x['kind']<0x3C and (want is None or x['kind'] in want) and g.rd(x['a']+0x1e0,'B')]
            if not T or P.state()[0]!=2: continue
            g.snap('here')
            for x in T:
                if x['kind'] in KIND: continue
                g.back('here'); one(k,r,x)
        except (Stuck,StopIteration) as e: print('room',r,repr(e)[:80],flush=True)
def one(k,r,x):
    t=x['a']; hand_out(0); P.equip(0); P.wait(); g.w(P.me+0x544,'h',3000); p=P.pos(); far=0
    for f in (220,150):
        y=next((a*math.pi/8 for a in range(16) if P.line((p[0],p[2]),(p[0]+math.sin(a*math.pi/8)*(f+60),p[2]+math.cos(a*math.pi/8)*(f+60)),p[1])),None)
        if y is not None: far=f; break
    if not far: return
    KIND[x['kind']]=1; g.w(P.me+0x92,'h',s16(int(y*32768/math.pi))); P.on3(); put(**NORMAL)
    for q in P.things():
        if q['a']!=t: g.w(q['a']+0x38,'3f',p[0],-3000.,p[2])
    for i in range(4):
        o=g.addr('D_00476DD0')+i*0x10E0
        if o!=P.me: g.w(o+0x38,'3f',p[0]+4000,p[1]-3000,p[2]); g.w(o,'b',0)
    g.w(t+0x544,'h',9000); g.run(4); g.snap('ch'); keep(t,y,far,0,60,22); centre('/tmp/w/kind_%d_%02x.png'%(k,x['kind']))
    n=g.rd(t+0x1e0,'B'); c=g.rd(g.rd(t+0x1dc,'I'),'%df'%(3*n)); h=c[1]-p[1]; can=[]
    for pad in (1,0):           # (asleep, or playing dead, nothing hits it: that says nothing)
        g.back('ch'); g.call('camera3_by_pad',pad); keep(t,y,far,0,h,24); h0=g.rd(t+0x544,'h'); keep(t,y,far,0,h,2,'CIRCLE'); keep(t,y,far,0,h,14); can.append(g.rd(t+0x544,'h')<h0)
    g.back('ch')
    if not can[0]:
        KIND.pop(x['kind']); print('  (scenario %d room %d kind %02x act %s: not to be hit, even with the help)'%(k,r,x['kind'],x['act']),flush=True); return
    q=g.rd(t+0x38,'3f'); rs=[g.rd(g.rd(t+0x1d8,'I')+20*i+12,'f') if 0 else 0 for i in range(n)]
    ys=[c[3*i+1]-p[1] for i in range(n)]; lo,hi=max(6,min(ys)-25),max(ys)+30
    print('scenario %d room %d kind %02x hp %d balls %d heights %s'%(k,r,x['kind'],x['hp'],n,[int(v) for v in ys]),flush=True); tally(t,y,far,range(-60,61,12),[lo+(hi-lo)*i/5 for i in range(5,-1,-1)])
def tally(t,y,far,bs,highs):
    n={}
    for h in highs:
        row=''
        for b in bs:
            g.back('ch'); keep(t,y,far,b,h,24); g.snap('aim'); q=g.rd(t+0x38,'3f'); a=centre('/tmp/w/ex_a.png'); g.back('aim'); g.w(t+0x38,'3f',q[0],-3000.,q[2]); c=centre('/tmp/w/ex_b.png')
            on=sum(max(p)>2 for p in ImageChops.difference(a,c).getdata())>=8
            g.back('aim'); h0=g.rd(t+0x544,'h'); keep(t,y,far,b,h,2,'CIRCLE'); keep(t,y,far,b,h,14); hit=g.rd(t+0x544,'h')<h0
            n[on,hit]=n.get((on,hit),0)+1; row+={(1,1):'#',(1,0):'o',(0,1):'+',(0,0):'.'}[int(on),int(hit)]
        print('    %4d high %3d  %s'%(far,h,row),flush=True)
    print('    on it and hit',n.get((True,True),0),' on it, NOT hit (o)',n.get((True,False),0),' beside it, hit (+)',n.get((False,True),0),' beside, not hit',n.get((False,False),0),flush=True)
