# args.py ovl root...: the functions a kind of enemy has that aren't in C: which argument registers each reads, its callers, whether tables hold it, what it leaves in v0/f0
import re,sys,glob,subprocess
ov=sys.argv[1]; R='/home/claude/outbreak-decomp/'
F=[]
for r in sys.argv[2:]:
    o=subprocess.run(['python3','/tmp/claude-0/tree.py',ov,r],capture_output=True,text=True).stdout
    F+=[x for x in re.findall(r'(00[0-9A-F]{6}):',o) if x not in F]
s=open(R+'asm/SLPM_654.28/%s/text.s'%ov).read()
data=''.join(open(f).read() for o in(ov,'main') for f in glob.glob(R+'asm/SLPM_654.28/%s/data/*.s'%o))
for f in F:
    m=re.search(r'glabel func_%s\n(.*?)endlabel func_%s'%(f,f),s,re.S)
    if not m: continue
    b=[re.sub(r'\s+',' ',re.sub(r'/\*.*?\*/','',l)).strip() for l in m[1].splitlines()]; b=[l for l in b if l and l!='nop']
    seen=set();rd=[]
    for l in b[:60]:
        ops=re.findall(r'\$(\w+)',l); op=l.split()[0]
        st=(op[0]=='s' and op in('sw','sh','sb','sd','sq','swc1')) or op[0]=='b' or op in('mtc1',) or op.startswith('c.')
        for r in (ops if st and op!='mtc1' else ops[:1] if op=='mtc1' else ops[1:]):
            if re.match(r'a\d|t[01]$|f1[234]$',r) and r not in seen and r not in rd: rd.append(r)
        if ops and not st: seen.add(ops[0])
        if op=='mtc1': seen.add(ops[1])
        if op=='jal': 
            break
    print(f,len(b),'args',' '.join(rd),'| calls',len(re.findall(r'(?:jal|j) +func_%s\b'%f,s)),'table',len(re.findall(r'\.word func_%s'%f,data)),'| v0:',' ; '.join([l for l in b if re.match(r'\S+ \$v0,|\S+ \$f0,',l)][-2:]))
