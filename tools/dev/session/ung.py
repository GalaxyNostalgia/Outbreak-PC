# ung.py file func...: take the NON_MATCHING guard off
import re,sys
p=sys.argv[1]; s=open(p).read()
for f in sys.argv[2:]:
    m=re.search(r'\n[^\n]*\bfunc_%s\([^\n]*\);\n#ifdef NON_MATCHING[^\n]*\n([^\n]*\bfunc_%s\()'%(f,f),s)
    if not m: print('no',f); continue
    e=s.index('\n#endif\n',m.end())
    s=s[:e+1]+s[e+8:]
    s=s[:m.start()+1]+s[m.start(1):]
open(p,'w').write(s)
