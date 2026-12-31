"""f2locals.py [-w]: File 2's C writing or reading past the end of one of its own locals: FIELD(&v.x, u128, 0) where v is a Vec3 (the draft tool's
name for the first part of something longer on the stack). With -w a Vec3 is made as long as what is used of it."""
import re,glob,sys
S='/home/claude/outbreak-decomp/src/SLPM_654.28/'; SZ=dict(u128=16,s64=8,u64=8,f64=8,f32=4,s32=4,u32=4,s16=2,u16=2,s8=1,u8=1,Vec3=12); TY=dict(Vec3=12,f32=4,s32=4,u32=4,s16=2,u16=2,s8=1,u8=1)
n=0
for f in sorted(glob.glob(S+'*/*.c')):
    t=open(f).read(); o=t
    for m in reversed(list(re.finditer(r'(?m)^[A-Za-z_][\w \*]*?\b(\w*func_[0-9A-F]{8})\([^;{}]*\)\s*\{\n.*?^\}',t,re.S))):
        b=m[0]; ch=False
        for d in re.finditer(r'(?m)^ +(\w+) (\w+)((?:\[\w+\])*);',b):
            if d[1] not in TY or d[1] != 'Vec3' and not d[3] and not re.search(r'FIELD\(\(?&'+d[2]+r'\b',b): continue
            z=TY[d[1]]
            for x in re.findall(r'\[(\w+)\]',d[3]):
                try: z*=int(x,0)
                except ValueError: z=1<<20
            top=0
            for q in re.finditer(r'FIELD\(\(?&?%s(?:\.x|\[0\])?(?: \+ (0x\w+|\d+))?\)?, ([\w \*]+?), (0x\w+|\d+)\)'%d[2],b):
                add=int(q[1],0)*(TY[d[1]] if d[3] else 0) if q[1] else 0
                top=max(top,add+int(q[3],0)+(4 if '*' in q[2] else SZ.get(q[2].strip(),4)))
            if top>z:
                print(f[len(S):],m[1],d[0].strip(),'%#x used, has %#x'%(top,z)); n+=1
                if '-w' in sys.argv and d[1]=='Vec3' and not d[3]:
                    v=d[2]; k=-(-top//12); b=b.replace(d[0],'    Vec3 %s_[%d];'%(v,k),1); b=re.sub(r'(?<![\w.>])%s(?=\.[xyz]\b|\b(?!_|\w))'%v,v+'_[0]',b); ch=True
        if ch: t=t[:m.start()]+b+t[m.end():]
    if t!=o and '-w' in sys.argv: open(f,'w').write(t)
print(n)
