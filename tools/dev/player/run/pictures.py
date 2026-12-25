import sys; from PIL import Image; import glob
f=sorted(glob.glob(sys.argv[1])); w,h=(240,180) if len(f)>12 else (360,270); c=1440//w
im=Image.new('RGB',(1440,h*((len(f)+c-1)//c)))
for i,p in enumerate(f): im.paste(Image.open(p).resize((w,h)),((i%c)*w,(i//c)*h))
im.save('/tmp/w/ab.png')
