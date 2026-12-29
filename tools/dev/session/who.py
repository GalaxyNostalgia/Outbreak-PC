import sys; sys.path.insert(0,'/tmp/claude-0'); from need import *
na=[f for f in sz if where[f]=='netaq']; on=[f for f in sz if where[f]=='game' and re.match(r'func_00[0-9A-F]{6}$',f) and 0x5CE820<=int(f[5:],16)<0x5D2390]
for n,r in (('netaq',na),('states',on)):
    ext=collections.Counter(x for f in r for x in calls[f] if where.get(x)!=where[f] or (n=='states' and x not in r))
    print(n,[(x[5:] if x.startswith('func') else x,where.get(x),'C' if x in have else '-') for x in sorted(ext)])
print('into netaq:'); 
for f in sz:
    for x in calls[f]:
        if where.get(x)=='netaq' and where[f]!='netaq': print(' ',f,where[f],'->',x)
        if x in on and f not in on: print('  st',f,where[f],'->',x)
c7=[f for f in sz if where[f]=='main' and re.match(r'func_00[0-9A-F]{6}$',f) and 0x1C5430<=int(f[5:],16)<0x1CEE50]
print('into 1C7+:')
for f in sz:
    for x in calls[f]:
        if x in c7 and f not in c7: print('  ',f,where[f],'->',x)
