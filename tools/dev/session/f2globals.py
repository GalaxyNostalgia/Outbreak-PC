"""f2globals.py: the fields of the program's own records (extern Options D_00306590; ...) as File 2's headers place them, against the
maps (config/SLPM_656.92/<part>.map.txt, "D_X = 0xY"), which know where each single variable of File 1 lies in File 2."""
import re,glob,subprocess,sys,os
D='/home/claude/outbreak-decomp/'; F2='/home/claude/outbreak-pc/build/f2/gen/include'
M={}
for p in('main','submain','demo','game','single'):
    for l in open(D+'config/SLPM_656.92/%s.map.txt'%p):
        m=re.match(r'D_([0-9A-F]{8}) = 0x([0-9A-F]+)',l)
        if m: M.setdefault(int(m[1],16),set()).add(int(m[2],16))
heads={}
for h in sorted(os.listdir(D+'include')):
    t=open(D+'include/'+h).read()
    for m in re.finditer(r'(?m)^extern (?:const )?([A-Z]\w+) (D_[0-9A-F]{8})((?:\[[^\]]*\])*);',t): heads.setdefault(m[2],(m[1],h,m[3]))
for f in glob.glob(D+'src/SLPM_654.28/*/*.c'):
    if '/f2' in f: continue
def ptype(ty,h,f2):
    c='/tmp/w/gl.c'; open(c,'w').write('#include "common.h"\n#include "options.h"\n#include "object.h"\n#include "game.h"\n#include "%s"\n%s xx;\n'%(h,ty))
    i=['-I'+F2,'-DVERSION_F2'] if f2 else []
    r=subprocess.run(['gcc','-m32','-g','-c','-w','-DPLATFORM_PC','-DNON_MATCHING',*i,'-I'+D+'include',c,'-o','/tmp/w/gl.o'],capture_output=True,text=True)
    if r.returncode: return None
    t=subprocess.run(['gdb','-batch','-ex','ptype /ox xx','/tmp/w/gl.o'],capture_output=True,text=True).stdout; o={}
    for m in re.finditer(r'(?m)^/\* 0x([0-9a-f]+)(?::.*?)? +\| +0x([0-9a-f]+) \*/ {4}\S.*?\b(\w+)((?:\[\d+\])*)(?: : \d+)?;',t): o.setdefault(m[3],(int(m[1],16),int(m[2],16)))
    z=re.search(r'total size \(bytes\): +(\d+)',t); return o,int(z[1]) if z else 0
n=0
for g,(ty,h,dim) in sorted(heads.items()):
    a=int(g[2:],16)
    if a not in M or ty in('Vec3','Mat44','Vec4f'): continue
    x,y=ptype(ty,h,False),ptype(ty,h,True)
    if not x or not y or len(x[0])<3: continue
    for b in M[a]:
        for f,(o,z) in sorted(x[0].items(),key=lambda t:t[1]):
            if f not in y[0]: continue
            for k in range(o,o+z):
                if a+k in M and k-o<16:
                    w={v-b for v in M[a+k]}; e=y[0][f][0]+k-o
                    if e not in w and any(0<=v<y[1]+0x40 for v in w): print('%s %s.%s+%x: File 1 %x, header %x, map %s'%(g,ty,f,k-o,k,e,' '.join('%x'%v for v in w))); n+=1
print(n)

# the records that a .c file declares for itself
G='/home/claude/outbreak-pc/build/f2/gen/src/'
def types(c,names,inc):
    o='/tmp/w/gl.o'; r=subprocess.run(['gcc','-m32','-g','-c','-w','-DPLATFORM_PC','-DNON_MATCHING',*inc,'-I'+D+'include',c,'-o',o],capture_output=True,text=True)
    if r.returncode: return {}
    out={}
    for n in names:
        t=subprocess.run(['gdb','-batch','-ex','ptype /ox '+n,o],capture_output=True,text=True).stdout; q={}
        for m in re.finditer(r'(?m)^/\* 0x([0-9a-f]+)(?::.*?)? +\| +0x([0-9a-f]+) \*/ {4}\S.*?\b(\w+)((?:\[\d+\])*)(?: : \d+)?;',t): q.setdefault(m[3],(int(m[1],16),int(m[2],16)))
        z=re.search(r'total size \(bytes\): +(\d+)',t); out[n]=(q,int(z[1]) if z else 0)
    return out
n=0
for f in sorted(glob.glob(D+'src/SLPM_654.28/*/*.c')):
    part=f.split('/')[-2]
    if '/f2' in f or part not in('main','submain','demo','game','single'): continue
    t=open(f).read(); loc=set(re.findall(r'(?m)^\} (\w+);',t))
    ex=[(m[2],m[1]) for m in re.finditer(r'(?m)^extern (?:const )?([A-Z]\w+) (D_[0-9A-F]{8})((?:\[[^\]]*\])*);',t) if m[1] in loc and int(m[2][2:],16) in M]
    if not ex: continue
    ty={b for a,b in ex}; x=types(f,ty,[]); y=types(f.replace(D+'src/SLPM_654.28/',G),ty,['-I'+F2,'-DVERSION_F2'])
    for g,T in ex:
        if T not in x or T not in y or len(x[T][0])<2: continue
        a=int(g[2:],16)
        for b in M[a]:
            for fl,(o,z) in sorted(x[T][0].items(),key=lambda t:t[1]):
                if fl not in y[T][0]: continue
                for k in range(o,o+z):
                    if a+k in M and k-o<16:
                        w={v-b for v in M[a+k]}; e=y[T][0][fl][0]+k-o
                        if e not in w and any(0<=v<y[T][1]+0x40 for v in w): print('%s/%s %s %s.%s+%x: File 1 %x, here %x, map %s'%(part,f.split('/')[-1],g,T,fl,k-o,k,e,' '.join('%x'%v for v in w))); n+=1
print(n)
