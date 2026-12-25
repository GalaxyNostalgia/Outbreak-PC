import sys,os
from PIL import Image
k=0; last=None; T=[]
for v in sys.argv[1:]:
    for i in range(1,9):
        f='/tmp/w/q%s_%d.png'%(v,i)
        if not os.path.exists(f): continue
        im=Image.open(f).convert('RGB'); s=im.size[0]/640; im=im.crop((int(110*s),int(110*s),int(530*s),int(390*s))).resize((480,300))
        h=im.resize((60,40)).convert('L'); d=list(h.getdata())
        if last and sum(abs(a-b) for a,b in zip(d,last))<2400*2.0: continue
        last=d; T.append(im)
S=Image.new('RGB',(3*480,max(1,(len(T)+2)//3)*300))
for k,im in enumerate(T): S.paste(im,(k%3*480,k//3*300))
S.save('/tmp/w/ab.png'); print(len(T))
