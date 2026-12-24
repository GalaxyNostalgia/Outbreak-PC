# sheetd.sh dir frames...: contact sheet of that run's frames, brightened with B=1.8
rm -f /tmp/claude-0/m.png; cd $1/frames || exit 1; shift; python3 - "$@" <<'P'
import glob,re,sys,os
from PIL import Image,ImageDraw
n=[(int(re.findall(r'(\d+)',f)[0]),f) for f in sorted(glob.glob('*.ppm'))]
want=list(map(int,sys.argv[1:])); r=(len(want)+3)//4; b=float(os.environ.get('B','1'))
s=Image.new('RGB',(1600,350*r))
for i,w in enumerate(want):
    k,f=min(n,key=lambda t:abs(t[0]-w)); im=Image.open(f).convert('RGB').resize((400,350)).point(lambda v:min(255,int(v*b)))
    ImageDraw.Draw(im).text((5,5),str(k),fill=(255,255,0)); s.paste(im,((i%4)*400,(i//4)*350))
s.save('/tmp/claude-0/m.png')
P
