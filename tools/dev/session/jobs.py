# jobs.py: rooms.py, and says each step of the scenario's jobs (JOB: the function that runs them) and every flag that changes;
# AT="82+100:s52;78+100:e7;78+200:p3400,0,9200,-32768": at a room's tick sets scene bit 52, event flag 7 (S, E clear them), or puts
# our player there; j1+a4=2:65535 writes 65535 in job 1's 2 bytes at 0xA4; SAY=1 also his action every EVERY ticks
src=open('/tmp/claude-0/rooms.py').read()
src=src.replace('''        if PUT and room==PUT[0]''','''        while ATS and ATS[0][0]=='%d+%d'%(room,self.n):
            for c in ATS.pop(0)[1].split('/'):
                if c[0]=='p':
                    q=[float(v) for v in c[1:].split(',')]; w(P+0x38,'<3f',*q[:3]); w(P+0x44,'<3f',*q[:3]); q[3:] and (w(P+0x92,'<h',int(q[3])),w(P+0xC4C,'<h',int(q[3])))
                elif c[0]=='x': gdb.execute(c[1:].replace('@',':'),to_string=True)   # xset var ...: any gdb command
                elif c[0]=='j':   # j1+a4=2:65535: job 1's byte 0xA4 on, 2 bytes, = 65535
                    k,r=c[1:].split('+'); of,r=r.split('='); n,v=r.split(':'); a=int(gdb.parse_and_eval('(unsigned)&D_00387670[0][%s]'%k))+int(of,16); w(a,{'1':'<B','2':'<H','4':'<I'}[n],int(v,0))
                else:
                    b=int(c[1:]); a=(BITS if c[0] in 'sS' else EVS)+(b>>5)*4; v=rd(a,'<I')[0]; w(a,'<I',v|1<<(b&31) if c[0] in 'se' else v&~(1<<(b&31)))
                print('AT',room,self.n,c,'vb',vb,flush=True)
        now=rd(EVS,'<16I')+rd(BITS,'<16I')
        if now!=OLD[0]:
            if OLD[0]: print('  BITS vb',vb,' '.join('%s%s%d'%('+' if now[i]>>b&1 else '-','e' if i<16 else 's',(i&15)*32+b) for i in range(32) for b in range(32) if (now[i]^OLD[0][i])>>b&1)[:200],flush=True)
            OLD[0]=now
        if PUT and room==PUT[0]''',1)
src=src.replace('gdb.execute("run")\n','''
ATS=[x.split(':',1) for x in os.environ.get('AT','').split(';') if x]; OLD=[None]
BITS=int(gdb.parse_and_eval('(unsigned)&D_0048AC10')); EVS=int(gdb.parse_and_eval('(unsigned)&D_0048AD90'))
class J(gdb.Breakpoint):
    seen={}
    def stop(self):
        beat[0]=time.time()
        j=rd(int(gdb.parse_and_eval('$esp'))+4,'<I')[0]; b=rd(j,'<8b'); s=(b[2],b[4])
        if self.seen.get(j)!=s: print('JOB %X'%b[2],'step',b[4],'args',rd(j+0x60,'<5i'),'vb',int(gdb.parse_and_eval(VB)),flush=True)
        self.seen[j]=s
        return False
J("*"+os.environ.get('JOB','game__func_006C7740'))
gdb.execute("run")
''',1)
exec(src)
