# calls.py ovl callee,... func...: each call of those in the functions, with what the argument registers were set to just before
import sys,re,subprocess
ov=sys.argv[1]; C=sys.argv[2].split(','); 
for f in sys.argv[3:]:
    t=subprocess.run(['sh','/tmp/claude-0/ss.sh',ov,'func_'+f],capture_output=True,text=True).stdout.split('\n')
    st={}; out=[]
    i=0
    while i<len(t):
        l=t[i].strip()
        m=re.match(r'jal\s+func_0*(\w+)',l)
        if m:
            d=t[i+1].strip() if i+1<len(t) else ''
            x=re.match(r'\S+\s+(\w+),\s*(.*)',d)
            if x and (x[1][0] in 'at' or x[1].startswith('f1')) and not re.match(r'(sw|sh|sb|swc1|sd|sq)\b',d): st[x[1]]=d
            if any(m[1].endswith(c.lstrip('0')) for c in C): out.append((i,m[1],{k:v for k,v in st.items()}))
            st={}
            i+=2; continue
        if l.startswith('.L'): st={k:v+' (before label)' for k,v in st.items()} ; out.append((i,l,None))
        else:
            x=re.match(r'(\S+)\s+(\w+),\s*(.*)',l)
            if x and (x[2] in('a0','a1','a2','a3','t0','t1','t2','t3','at','v1','v0') or x[2] in('f12','f13','f14')) and not re.match(r'(sw|sh|sb|swc1|sd|sq|b\w+)$',x[1]): st[x[2]]=l
        i+=1
    print('==',f)
    for i,c,s in out:
        if s is not None: print('  ',c,' | '.join(v for k,v in sorted(s.items()) if k[0] in 'atf' and k not in('at',)))
