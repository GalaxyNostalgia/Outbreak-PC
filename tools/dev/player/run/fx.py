def xl(): return open('/tmp/w/g_%s/log'%NAME).read().count('x87')
def findx(k,room):
    g.back('t0') if 't0' in g.snaps else None
    jump(k,room); own45(); g.limit=time.time()+200; n=xl(); g.snap('x0'); p=0
    for i in range(400):
        b=('R1',) if i%30<24 else ('R1','CIRCLE'); g.snap('xa' if i%2 else 'xb'); g.w(P.me+0x544,'h',3000); g.run(4,*b)
        if xl()>n:
            g.back('xa' if i%2 else 'xb'); print('in step',i,b,'from vb',g.vb,'pid',g.pid,P.act()); 
            for j in range(4):
                g.snap('xc'); g.run(1,*b)
                if xl()>n+1: g.back('xc'); print('v-blank',j,g.vb,'pid',g.pid); BT[:]=[b]; return True
    print('none')
BT=[]
