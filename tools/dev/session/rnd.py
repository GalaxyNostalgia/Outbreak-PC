import random,sys
r=random.Random(int(sys.argv[1])); t=3350; end=int(sys.argv[2]); o=[]
while t<end:
    k=r.random()
    if k<0.62:
        o.append('%s@%d+%d'%(r.choice(['UP','UP','UP','UP','LEFT','RIGHT','DOWN']),t,r.choice([20,40,60,150,300]))); 
        if r.random()<.35: o.append('CROSS@%d+%d'%(t,60))
        t+=r.choice([40,70,160,310])
    elif k<0.85: o.append('CIRCLE@%d'%t); t+=r.choice([30,70,120])
    elif k<0.9: o.append('SQUARE@%d'%t); t+=60
    elif k<0.92: o+=['SELECT@%d'%t,'UP@%d'%(t+70),'RIGHT@%d'%(t+110),'SELECT@%d'%(t+160)]; t+=230
    elif k<0.96: o+=['R1@%d+120'%t,'CIRCLE@%d'%(t+60)]; t+=150
    else: o+=['START@%d'%t,'DOWN@%d'%(t+80),'CIRCLE@%d'%(t+120),'CIRCLE@%d'%(t+180),'CROSS@%d'%(t+240),'CROSS@%d'%(t+300)]; t+=370
print(','.join(o))
