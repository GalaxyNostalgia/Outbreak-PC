#!/bin/sh
# sheet.sh frames...: contact sheet of t/frames nearest to those numbers
cd /tmp/claude-0/t/frames; python3 - "$@" <<'P'
import glob,re,sys
from PIL import Image
n=[(int(re.findall(r'(\d+)',f)[0]),f) for f in sorted(glob.glob('*.ppm'))]
want=list(map(int,sys.argv[1:])); r=(len(want)+3)//4
s=Image.new('RGB',(1600,350*r))
for i,w in enumerate(want):
    f=min(n,key=lambda t:abs(t[0]-w))[1]; s.paste(Image.open(f).convert('RGB').resize((400,350)),((i%4)*400,(i//4)*350))
s.save('/tmp/claude-0/m.png')
P
