import sys,re
def n(x):
    x=x.strip()
    x=re.sub(r"\(0x[0-9A-Fa-f]+ & 0xFFFF\)|-?\d+(?=\((at|gp)\))","N",x); x=re.sub(r"/\*.*","",x)
    x=re.sub(r",\.L\w+$|,[0-9a-f]+$","",x) if re.match(r"b\w+ ",x) else x
    x=re.sub(r"^lui (\w+),.*",r"lui \1",x)
    x=re.sub(r"(addiu \w+,\w+),0$|(addiu \w+,\w+),\d+$",lambda m:(m[1] or m[2]) ,x) if False else x
    return x.strip()
for i,l in enumerate(sys.stdin):
    l=l.rstrip("\n")
    m=re.match(r"^(.{0,39}?)\s*([|<>])\s?(.*)$",l.expandtabs(8)) if re.search(r"[|<>]",l) else None
    if not m: continue
    a,b=m[1],m[3]
    if n(a)==n(b) or (n(a) in("...","nop","") and n(b) in ("nop","","...")): continue
    print(f"{i+1}: {a:34s}{m[2]} {b}")
