# sd.py addr n [w|h|b|f|x]: numbers from main's ELF (its .sdata: 0x0023xxxx) or, for addresses from 0x540000 on, GAME.BIN's data through ovd.py
import sys,struct
a=int(sys.argv[1],16);n=int(sys.argv[2]);k=sys.argv[3] if len(sys.argv)>3 else 'w'
d=open('/home/claude/outbreak-decomp/orig/SLPM_654.28/SLPM_654.28','rb').read() if __import__('os').path.isdir('/home/claude/outbreak-decomp/orig/SLPM_654.28') else open('/home/claude/outbreak-decomp/orig/SLPM_654.28','rb').read()
po=struct.unpack_from('<I',d,28)[0];num=struct.unpack_from('<H',d,44)[0]
for i in range(num):
    t,o,v,p,fs=struct.unpack_from('<5I',d,po+32*i)
    if v<=a<v+fs:
        s={'w':4,'x':4,'f':4,'h':2,'b':1,'u':1}[k];c={'w':'i','x':'I','f':'f','h':'h','b':'b','u':'B'}[k]
        r=struct.unpack_from('<%d%s'%(n,c),d,o+a-v); print([hex(x) for x in r] if k=='x' else list(round(x,5) if k=='f' else x for x in r))
