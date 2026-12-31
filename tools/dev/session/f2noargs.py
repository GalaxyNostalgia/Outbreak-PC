"""f2noargs.py: functions called through a table with nothing between the brackets, inside a function that has a parameter: m2c loses the first argument
when it just stays in its register (the original's jalr follows with a0 untouched). Look at each in the asm."""
import re,glob
S='/home/claude/outbreak-decomp/src/SLPM_654.28/'
for f in sorted(glob.glob(S+'*/*.c')):
    fn=''
    for i,l in enumerate(open(f)):
        m=re.match(r'^[A-Za-z_].*?\b(\w*func_[0-9A-F]{8})\((.*)\)\s*\{',l)
        if m: fn=m[1]+'('+m[2]+')'
        if re.search(r'\]\)?\(\)',l) and '(void)' not in fn: print(f[len(S):],i+1,fn,l.strip()[:150])
