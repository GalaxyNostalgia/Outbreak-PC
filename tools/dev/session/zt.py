# zt.py: rooms.py, and in each room our player is put into every zone (but the doors') in turn, DWELL ticks each, while the
# input presses CIRCLE: what jobs (func JOB: kind, arguments) each one starts, and which put up a message
DWELL=int(__import__('os').environ.get('DWELL','90'))
src=open('/tmp/claude-0/rooms.py').read()
src=src.replace('''        if PUT and room==PUT[0]''','''        if self.n==1: self.zt=None
        if self.n==100 and vb>=FROM and self.warps:
            z=rd(A('D_0023BD90'),'<I')[0]; self.zt=[]; k=0
            while z and k<200:
                c=rd(z,'<10i'); kd=rd(z+0x30,'<B')[0]
                if kd not in (0,2) and (not ZKIND or kd in ZKIND): self.zt.append((z,kd,sum(c[0:8:2])/4.,sum(c[1:8:2])/4.,c[8],c[9]))
                z=rd(z+0x28,'<I')[0]; k+=1
            self.zi=-1; self.msg=set(); self.y=rd(P+0x3C,'<f')[0]
            print('ZONES',room,len(self.zt),flush=True); self.stay=100+DWELL*len(self.zt)+DWELL
        if self.zt is not None and self.n>=100 and self.warps:
            i=(self.n-100)//DWELL
            if i<len(self.zt):
                q=self.zt[i]; ACTZ[0]=(room,i,q)
                if i!=self.zi or (self.n-100)%DWELL in (1,30):
                    self.zi=i
                    y=q[5] if not(min(q[4],q[5])<=self.y<=max(q[4],q[5])) else self.y
                    if rd(P+8,'<B')[0]==1: w(P+0x38,'<3f',q[2],y,q[3]); w(P+0x44,'<3f',q[2],y,q[3])
                m=rd(g+0x39,'<b')[0]
                if m and i not in self.msg: self.msg.add(i); print('  MSG',room,'zone',i,'kind',hex(q[1]),[round(v) for v in q[2:]],'vb',vb,flush=True)
        if PUT and room==PUT[0]''')
src=src.replace("if self.n>=(STAY if self.warps>=NONLY else FIRST) and","if self.n>=(getattr(self,'stay',STAY) if self.warps else FIRST) and").replace("cur[0]=e[2]; self.n=0;","cur[0]=e[2]; self.n=0; self.zt=None;")
src=src.replace('gdb.execute("run")\n','''
ACTZ=[None]; ZKIND=[int(x,0) for x in os.environ.get('ZKIND','').split(',') if x]
class J(gdb.Breakpoint):
    seen={}
    def stop(self):
        beat[0]=time.time()
        j=int(gdb.parse_and_eval('*(unsigned*)($esp+4)')); k=int(gdb.parse_and_eval('((Job*)%d)->kind'%j)); s=int(gdb.parse_and_eval('((Job*)%d)->step'%j))
        a=[int(gdb.parse_and_eval('((Job*)%d)->args[%d]'%(j,i))) for i in range(6)]
        if self.seen.get(j)!=(k,s): print('JOB',hex(k),'step',s,'args',a,'zone',ACTZ[0],'vb',int(gdb.parse_and_eval(VB)),flush=True)
        self.seen[j]=(k,s)
        return False
J("*"+os.environ.get('JOB','game__func_006C7740'))
gdb.execute("run")
''',1)
exec(src)
