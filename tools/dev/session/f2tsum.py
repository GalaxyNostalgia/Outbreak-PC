import json,collections,sys
left={(q[0],q[1],q[2]) for q in (l.split() for l in open('/home/claude/outbreak-pc/build/f2/gen/f2src_report.txt')) if len(q)==3}
mp={}
for t in ('main','submain','demo','game','single'):
    for l in open(f'/home/claude/outbreak-decomp/config/SLPM_656.92/{t}.map.txt'):
        q=l.split()
        if len(q)>1 and q[0].startswith('func_') and q[1].startswith('func_'): mp[t,q[0]]=q[1]
left={(t,c,mp.get((t,f),f)) for t,c,f in left}
for t in sys.argv[1:]:
    r=json.load(open(f'/tmp/w/tall_{t}.json')); c=collections.Counter(x[1][2] for x in r); d={}
    for f,x in r:
        if x[2]!='DIFF' or (t,f,x[1]) in left: continue
        i=x[3]; bad=sum(v for k,v in i['bad'].items() if not k.startswith('x') and k!='unset'); d[x[1]]=(bad,i['ok'],f,x[1],i['bad'],i['cov'])
    d=sorted(d.values(),reverse=True); print(t,dict(c)); d=[x for x in d if (t,x[2],x[3]) not in left]; json.dump(d,open(f'/tmp/w/tdiff_{t}.json','w'))
    print('  '+' '.join(f"{x[2][:-2]}:{x[3][7:]}:{x[0]}/{x[1]}" for x in d))
