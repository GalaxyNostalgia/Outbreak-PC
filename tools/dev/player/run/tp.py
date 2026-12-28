# tp.py: third person in a test session: on(), look(yaw, pitch), shots
exec(open('/tmp/w/h.py').read(),globals())
SA=g.addr('settings'); C3=g.addr('camera3_state')
def third(v=1): g.w(SA+44,'i',v)
def look3(yaw=None,pitch=-.08):
    if yaw is None: yaw=P.head()*math.pi/32768
    g.w(C3+24,'2f',yaw,pitch)
def camst(): return g.rd(C3,'Ii3fi2f4f2ffi6f')
