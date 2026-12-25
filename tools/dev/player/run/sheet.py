from PIL import Image
import os,sys
c=Image.new('RGB',(1440,720))
for k in range(6): os.path.exists('/tmp/w/p%d.png'%k) and c.paste(Image.open('/tmp/w/p%d.png'%k).resize((480,360)),(480*(k%3),360*(k//3)))
c.save('/tmp/w/ab.png')
