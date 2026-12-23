# norm.py in.c out.c: an autodraft of a thing's functions with the project's names and macros
import re,sys
s=open(sys.argv[1]).read()
s=s[re.search(r'^\w+ \**func_',s,re.M).start():]
s=re.sub(r'typedef struct \{[^}]*\} \w+;\n','',s); s=re.sub(r'\n\n+','\n',s)
s=re.sub(r'\((DrawObjFull|u8) \*\) t\b','t',s)
s=re.sub(r't->color\[2\] = 0xFF;\n\s*t->color\[1\] = 0xFF;\n\s*t->color\[0\] = 0xFF;\n(\s*)(\w+) = func_00578820\(t\);\n\s*t->scale\[2\] = \2;\n\s*t->scale\[1\] = \2;\n\s*t->scale\[0\] = \2;',r'WHOLE(t)',s)
for off,name in ((0x5A,'unk2A'),(0x5E,'unk2E'),(0x75,'unk45'),(0x52,'room')):
    s=s.replace('*(&D_0071A0%02X + (t->set * 0x60))'%off,'D_0071A030[t->set].'+name)
s=re.sub(r't->unkC2B = (\w+);\n(\s*)D_0071A030\[t->set\]\.unk2A = \1;\n\s*func_00576690\(t, 0x32\);',r'KEPT_AS(t, \1)',s)
s=s.replace('t->parts[0x21]','HURT(t)').replace('FIELD(t, f32, 0x4E8)','RISE(t)')
s=re.sub(r'FIELD\(t, f32, 0xD0([048])\)',lambda m:'VEL(t)[%d]'%(int(m[1])//4),s)
s=re.sub(r'\(Vec3 \*\) ','',s).replace('&t->pushA.unk2[6]','VEL(t)').replace('&t->padCD0[8]','t->pushA')
s=re.sub(r'if \(\(s32\)D_0023BF7C >= 0\) \{\s*(\w+) = \(f32\)D_0023BF7C;\s*\} else \{\s*\1 = 2\.0f[^\n]*\n\s*\}',r'\1 = D_0023BF7C;',s)
s=re.sub(r't->act\[0\] = ([^;]+);\n\s*t->act\[1\] = ([^;]+);\n\s*t->act\[2\] = 0;\n\s*t->act\[3\] = 0;',r'ACT(t, \1, \2)',s)
s=re.sub(r't->unkBE8\[0\] = t->act\[0\];\n\s*t->unkBE8\[1\] = t->act\[1\];','ACT_WAS(t)',s)
s=re.sub(r'\*\(&D_006F4DC([048]) \+ \(t->unkBA1 \* 0xC\)\)',lambda m:'D_006F4DC0[t->unkBA1][%d]'%(int(m[1])//4),s)
s=re.sub(r'\*D_006F4DC0\[t->unkBA1\]','D_006F4DC0[t->unkBA1][0]',s)
s=re.sub(r'\*\(&(D_\w+) \+ \(([^()]+) \* 4\)\)\(t',r'\1[\2](t',s)
s=re.sub(r'(\s)t->unkE--;\n\s*if \(t->unkE < 0\)',r'\1if (--t->unkE < 0)',s)
s=re.sub(r't->act\[2\] = temp_\w+ \+ 1;|t->act\[2\] \+= 1;','t->act[2]++;',s)
s=re.sub(r'\(s32\)(t->rot)',r'\1',s); s=s.replace('(s32)t->scenario','t->scenario').replace('(s32)t->unkC36','t->unkC36')
s=re.sub(r'\n\s*(f32|s32|u8|s8|s16|u16|s64|void \*)\s*\*?(temp|var)_\w+;','',s) if len(sys.argv)>3 else s
s=s.replace('    ','  ')
open(sys.argv[2],'w').write(s); print(len(s),s.count('\n'))
