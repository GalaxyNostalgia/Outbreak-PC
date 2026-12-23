import random,sys
random.seed(int(sys.argv[1])); t=int(sys.argv[2]); end=int(sys.argv[3]); s=['START@%d'%(t-50)]
while t<end:
    d=random.choice(['UP','UP','UP','LEFT','RIGHT','DOWN'])
    n={'UP':random.randint(150,500),'DOWN':80}.get(d,random.randint(20,70))
    s.append(f'{d}@{t}+{n}'); t+=n+10
    if random.random()<.5: s.append(f'CIRCLE@{t}'); t+=40
print(','+','.join(s))
