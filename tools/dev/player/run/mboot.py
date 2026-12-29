# through the films into the match; MSC scenario, MDIF difficulty
title(); start(globals().get('MSC',0),globals().get('MDIF',1),globals().get('MCH',(0,1,2,3)))
def play_(): return all(p.state()[0]==2 for p in P)
for i in range(60):
    both(60)
    if i>28: both(6,*[('START',)]*len(G)); both(30)
    if play_(): break
both(200)
def st(g,p,k):
    a=g.addr('D_00476DD0')+k*0x10E0; return g.rd(a+0x1e2,'H'),[round(x) for x in g.rd(a+0x38,'3f')],g.rd(a+0x92,'h'),g.rd(a+0x544,'h'),g.rd(a+8,'4B'),g.rd(a+0xc7c,'B')
def cmp(t=''):
    print('--',t)
    for k in range(len(G)): print('  player',k,*[st(g,p,k) for g,p in zip(G,P)])
def items():
    r=[{t['i']:(t['id'],t['n'],t['owner'],t['place'],t['flags']&1) for t in p.items(True)} for p in P]
    for i in sorted(set().union(*r)):
        v=[x.get(i) for x in r]
        if any(x!=v[0] for x in v): print('  item',i,v)
def foes():
    r=[sorted((t['kind'],t['set'],round(t['pos'][0]),round(t['pos'][2]),t['hp'],t['act'][:2]) for t in p.things()) for p in P]
    for k,x in enumerate(r): print('  foes',k,len(x),x[:8])
def pic(f='/tmp/w/m_ab.png'):
    from PIL import Image
    im=[g.shot('/tmp/w/m_x%d.png'%i) for i,g in enumerate(G)]
    c=Image.new('RGB',(1280,480*((len(im)+1)//2)))
    for i,x in enumerate(im): c.paste(x,(640*(i%2),480*(i//2)))
    c.save(f)
cmp('there'); items(); foes()
