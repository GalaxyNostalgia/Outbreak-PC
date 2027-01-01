# f2script.py: script(out) keeps the scenario's script (File 2) for session/rscr.py: GAME=f2 RS=out python3 rscr.py <room>. Game data: keep it out of the repos.
import os, struct
def script(out):
    s=g.rd(g.addr('D_003137A0')+0x74,'I'); lo=s-0x18000; d=b''
    for a in range(lo,s+0x18000,0x101c):
        try: d+=g.bytes(a,0x101c).ljust(0x101c,b'\0')
        except Exception: d+=bytes(0x101c)
    os.makedirs(out,exist_ok=True); open('%s/room_%d.bin'%(out,P.room()),'wb').write(struct.pack('<2I',s,lo)+d)
