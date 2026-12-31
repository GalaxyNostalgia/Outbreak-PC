import re,sys
# vfix.py file func offset : the Vec3 v of a drafted function goes back to its place in frame[]
p,fn,off=sys.argv[1],sys.argv[2],sys.argv[3]; s=open(p).read()
ms=[m for m in re.finditer(r'(?m)^[\w \*]*?\b%s\([^;{]*\) \{\n.*?^\}'%fn,s,re.S) if 'u8 frame[' in m[0] and 'Vec3 v;' in m[0]]
assert len(ms)==1,len(ms); m=ms[0]; b=m[0]; o=int(off,16)
b=b.replace('    Vec3 v;\n','',1); b=b.replace('&v.x','(f32 *)(frame + 0x%X)'%o)
b=re.sub(r'\bv\.([xyz])\b',lambda q:'FIELD(frame, f32, 0x%X)'%(o+4*'xyz'.index(q[1])),b); assert not re.search(r'\bv\b',b)
open(p,'w').write(s[:m.start()]+b+s[m.end():]); print(b[:900])
