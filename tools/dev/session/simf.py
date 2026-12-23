# group functions with the same code shape (symbols and constants out)
import subprocess,re,sys
fs=sys.argv[1:]
g={}
for f in fs:
    t=subprocess.run(['sh','/tmp/claude-0/ss.sh','game','func_'+f],capture_output=True,text=True).stdout
    n=re.sub(r'(func_|D_|jtbl_)\w+',r'\1',t); n=re.sub(r'\.L\w+','L',n)
    k=n.replace(f,'')
    g.setdefault(k,[]).append((f,t.count('\n')))
for k,v in g.items(): print(v[0][1],' '.join(x[0] for x in v))
