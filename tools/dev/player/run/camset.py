# camset.py: third person: the camera page's settings at their ends: camset(k, folder) writes a picture of each, walking and aiming; frozen(): what moves in the preview
import re
exec(open('/tmp/w/tpvis.py').read(),globals())
_f=re.search(r'typedef struct \{(.*?)\} Settings',open('/home/claude/outbreak-pc/src/settings.h').read(),re.S).group(1)
_n=[x.strip() for l in re.findall(r'^    int ([^;]+);',_f,re.M) for x in l.split(',')]
OFF={re.sub(r'\[.*','',n):i*4 for i,n in enumerate(_n)}
def put(**k):
    for n,v in k.items(): g.w(g.addr('settings')+OFF[n],'i',v)
NORMAL=dict(camera_back=100,camera_height=0,camera_side=100,camera_left=0,camera_zoom=100,camera_lens=52)
def pic(f,aim):
    if aim: P.aim(50)
    else: g.run(50)
    g.draw(1)
    if aim: P.aim(6)
    else: g.run(6)
    g.shot(f,(320,240)); g.draw(0); return [round(x,1) for x in g.rd(g.addr('camera3_state')+36,'4f')]
def camset(out,sets):
    os.makedirs(out,exist_ok=True); g.snap('cs')
    for i,s in enumerate(sets):
        for aim in (0,1):
            g.back('cs'); P.on3(); put(**{**NORMAL,**s}); print(s,'aim' if aim else 'walk',pic('%s/%02d_%d.png'%(out,i,aim),aim))
    g.back('cs')
def frozen(n=300):
    look=lambda: [(t['kind'],t['hp'],[round(c,2) for c in t['pos']]) for t in P.things()]+[P.pos(),P.act(),P.hp(),g.rd(g.addr('D_0048BF60')+0x18,'I')]
    g.run(10); a=look(); g.call('camera3_preview',1,0); g.run(4); a=look(); put(camera_height=40); v=g.vb; g.run(n,'CIRCLE','UP'); b=look(); eye=g.rd(g.addr('camera3_state')+64+4,'f'); print('in',g.vb-v,'v-blanks: the same' if a==b else 'moved: %s'%[(x,y) for x,y in zip(a,b) if x!=y],'camera height',eye)
    g.call('camera3_preview',0,0); g.run(60); c=look(); print('after it goes on:','goes on' if c!=b else 'STANDS STILL', c[-3:])
