import sys,glob,re
from PIL import Image,ImageDraw
n=sys.argv[1]; F=sorted(glob.glob('/tmp/w/scout_f2_%s/room_*.png'%n),key=lambda f:int(re.search(r'room_(\d+)',f)[1]))
W=240;H=180;C=7; s=Image.new('RGB',(W*C,H*((len(F)+C-1)//C)))
for i,f in enumerate(F):
    im=Image.open(f).convert('RGB').resize((W,H)).point(lambda v:min(255,int((v/255)**.7*255))); d=ImageDraw.Draw(im); d.text((4,4),re.search(r'room_(\d+)',f)[1],fill=(255,255,0)); s.paste(im,(W*(i%C),H*(i//C)))
s.save('/tmp/w/rooms%s.png'%n)
