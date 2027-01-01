"""f2far.py: offsets above 0xFFFF inside records (lui + addu + a load) that differ between a File 1 function and its File 2 twin."""
import re,glob,collections
D='/home/claude/outbreak-decomp/'
def load(ver):
    r=collections.defaultdict(collections.Counter)
    for f in glob.glob(D+'asm/%s/*/*.s'%ver):
        if '/en/' in f: continue
        p=f.split('/')[-2]; fn=None
        for l in open(f):
            m=re.match(r'glabel (func_\w+)',l)
            if m: fn=(p,m[1]); continue
            for x in re.findall(r'\((0x[0-9A-Fa-f]+) & 0xFFFF\)',l):
                if 0x10000<=int(x,16)<0x100000: r[fn][int(x,16)]+=1
    return r
a,b=load('SLPM_654.28'),load('SLPM_656.92')
for p in ('main','submain','demo','game','single','demo'):
    for l in open(D+'config/SLPM_656.92/%s.map.txt'%p):
        q=l.split()
        if len(q)<3 or not q[0].startswith('func_') or q[1]=='=': continue
        x,y=a.get((p,q[0]),{}),b.get((p,q[1]),{})
        if set(x)!=set(y): print(p,q[0],q[1],q[2],[hex(k) for k in sorted(set(x)-set(y))],'->',[hex(k) for k in sorted(set(y)-set(x))])
