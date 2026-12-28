exec(open('/tmp/w/tpvis.py').read(),globals())
# the largest step of the camera beside its neck while he walks into rooms and turns: g.at (struct) by step
def smooth(k,most=14):
    A=g.addr('camera3_state'); w=[]; n=0
    for r in rooms(k):
        until(lambda: not P.busy() and P.act()[1]<=11,60,10); last=None; turn=0.
        for i in range(120):
            y=g.rd(A+24,'f'); look3(y+(.05 if i//30%2 else -.05)); g.run(2,*(['UP'] if i%60<40 else []))
            if P.room()!=r or P.state()[0]!=2: break
            q=g.rd(A+64,'3f'); nk=g.rd(A+88,'3f'); d=(q[0]-nk[0],q[1]-nk[1],q[2]-nk[2]); y=g.rd(A+24,'f'); s=-d[0]*math.cos(y)+d[2]*math.sin(y)
            if last is not None: w.append((abs(s-last),r,i))
            last=s
        n+=1
        if n>=most: break
    w.sort(reverse=True); print('steps',len(w),'worst',[(round(a,1),r,i) for a,r,i in w[:8]],'over 12:',sum(a>12 for a,_,_ in w),'mean %.2f'%(sum(a for a,_,_ in w)/len(w)))
