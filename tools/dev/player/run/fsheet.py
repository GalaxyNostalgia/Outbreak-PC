import sys,glob
from PIL import Image
f=[f'/tmp/w/p{i}.png' for i in range(12)]; import os; f=[x for x in f if os.path.exists(x)]
if not f: print('no pictures'); sys.exit()
W=Image.new('RGB',(480*min(3,len(f)),360*((len(f)+2)//3)))
for i,x in enumerate(f): W.paste(Image.open(x).resize((480,360)),(480*(i%3),360*(i//3)))
W.save('/tmp/w/ps.png'); print(len(f))
