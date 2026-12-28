# doors.py: third person: a picture just after each door of a scenario: doors(k, folder) (what stands beside the camera there?)
exec(open('/tmp/w/tpvis.py').read(),globals())
def doors(k,out,most=40):
    os.makedirs(out,exist_ok=True); n=0
    for r in rooms(k):
        if P.state()[0]!=2: continue
        until(lambda: not P.busy() and P.act()[1] <= 11, 60, 10); g.run(16); g.draw(1); g.run(6); g.shot('%s/%d_%02d.png'%(out,k,r),(320,240)); g.draw(0); n+=1
        if n>=most: break
    print('pictures',n)
