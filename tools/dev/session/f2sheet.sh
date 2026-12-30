# sheet.sh n from to : contact sheet of n pictures between v-blanks
python3 - $@ <<'P'
import glob,sys,os,re
from PIL import Image,ImageDraw
n,a,b=map(int,sys.argv[1:4]); D=os.environ.get('F',os.path.expanduser('~/outbreak-work/f2/frames/'))
fs=sorted((int(re.search(r'_(\d+)',f)[1]),f) for f in glob.glob(D+'*.ppm')); fs=[x for x in fs if a<=x[0]<=b]
st=max(1,len(fs)/n); fs=[fs[int(i*st)] for i in range(min(n,len(fs)))]
C=5; W=Image.new('RGB',(320*C,234*((len(fs)+C-1)//C)))
for i,(k,f) in enumerate(fs):
    im=Image.open(f).convert('RGB').resize((320,224)); ImageDraw.Draw(im).text((4,4),str(k),fill=(255,255,0)); W.paste(im,(320*(i%C),234*(i//C)))
W.save('/tmp/w/sheet.png'); print(len(fs),[k for k,_ in fs])
P
