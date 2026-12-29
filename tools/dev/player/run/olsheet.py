import numpy as np,glob,sys
from PIL import Image,ImageDraw
f=sys.argv[1:] or sorted(glob.glob('/tmp/w/ol_*.npy')); W=3; im=Image.new('RGB',(W*430,((len(f)+W-1)//W)*330))
for i,n in enumerate(f):
    z=np.load(n,allow_pickle=True).item(); m=z['mask']; ys,xs=np.nonzero(m); p=Image.fromarray(np.clip(z['pic'].astype(int)*3,0,255).astype(np.uint8)); d=ImageDraw.Draw(p)
    x0,x1,y0,y1=np.percentile(xs,1)-25,np.percentile(xs,99)+25,np.percentile(ys,1)-25,np.percentile(ys,99)+25; w=max(x1-x0,(y1-y0)*430/330); cx,cy=(x0+x1)/2,(y0+y1)/2; box=[int(cx-w/2),int(cy-w*330/860),int(cx+w/2),int(cy+w*330/860)]; r=max(1.5,w/140)
    for x,y in z['all']: q=(x,y) in z['miss']; d.ellipse((x-r,y-r,x+r,y+r),fill=(255,40,40) if q else (60,255,60))
    im.paste(p.crop(box).resize((430,330)),(i%W*430,i//W*330)); ImageDraw.Draw(im).text((i%W*430+4,i//W*330+4),n.split('/')[-1][3:-4],fill=(255,255,0))
im.save('/tmp/w/x.png')
