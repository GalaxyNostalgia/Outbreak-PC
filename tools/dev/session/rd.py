# rd.py addr n...: bytes of the main executable
import struct,sys
main=open('/home/claude/outbreak-decomp/orig/SLPM_654.28/SLPM_654.28','rb').read()
ph=struct.unpack('<I',main[28:32])[0]; n=struct.unpack('<H',main[44:46])[0]
def rd(a,k):
    for i in range(n):
        ty,off,va,pa,fs,ms=struct.unpack('<6I',main[ph+32*i:ph+32*i+24])
        if va<=a<va+fs: return main[off+a-va:off+a-va+k]
for i in range(1,len(sys.argv),2):
    b=rd(int(sys.argv[i],16),int(sys.argv[i+1])); print(sys.argv[i],b.hex() if b else None)
