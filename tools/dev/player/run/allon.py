# allon.py: every enemy group switched on (script op 0x164's bits) whenever a snapshot comes back and after each room
exec(open('/tmp/w/exact.py').read(),globals())
GROUPS=[range(99)]            # (99: something else)
def groups():
    m=[0]*4
    for n in GROUPS[0]: m[n>>5]|=1<<(n&31)
    g.w('D_0048BBC0','4I',*m)
_back=g.back
def back(*a,**k): r=_back(*a,**k); groups(); return r
g.back=back; _rooms=rooms
def rooms(k):
    groups()
    for r in _rooms(k): groups(); yield r
def scout(k):
    for r in rooms(k):
        g.run(40); v=[(('%02x'%x['kind']),x['hp'],x['vis'],x['act'][:2],int(x['pos'][1]-P.pos()[1])) for x in P.things() if x['kind']<0x3C and x['kind']!=1]
        if v: print(k,'room',r,v,flush=True)
