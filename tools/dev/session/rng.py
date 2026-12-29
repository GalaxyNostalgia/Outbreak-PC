import sys
r=[(int(x.split('-')[0],16),int(x.split('-')[1],16)) for x in sys.argv[1:]]
s=0;o=[]
for l in open('/tmp/claude-0/sm.txt'):
    import re
    if not re.match(r"func_00[0-9A-F]{6} ", l): continue
    f,n=l.split()[:2]; a=int(f[5:],16)
    if any(x<=a<y for x,y in r): o.append(f); s+=int(n)
print(' '.join(o)); print(len(o),s,file=sys.stderr)
