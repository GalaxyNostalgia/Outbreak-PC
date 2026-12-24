# hits.py: rooms.py, and hits given to the enemies of one kind: HITS=vb:which:how hard (0-2):damage,... FN=its update (default the crows)
exec(open('/tmp/claude-0/rooms.py').read().replace('gdb.execute("run")\n','''
HITS=[tuple(int(x) for x in h.split(':')) for h in os.environ['HITS'].split(',')]   # vb:which:how hard:damage[:unk143]
KEEP=[(int(a),int(b,16),c,int(d)) for a,b,c,d in (x.split(':') for x in os.environ.get('KEEP','').split(',') if x)]   # vb:offset:format:value: kept in every one of them from then on
class C(gdb.Breakpoint):
    ids=[]; last={}
    def stop(self):
        beat[0]=time.time()
        vb=int(gdb.parse_and_eval(VB)); t=int(gdb.parse_and_eval('*(unsigned*)($esp+4)'))
        if t not in self.ids: self.ids.append(t)
        k=self.ids.index(t); a=rd(t+8,'<4B')
        s=(a[0],a[1],a[2],rd(t+0x544,'<h')[0])
        if a[0] in(3,4,5,7) and self.last.get(k)!=s: print('CROW',vb,k,s,[round(v) for v in rd(t+0x38,'<3f')],flush=True)
        self.last[k]=s
        for (v0,of,fm,val) in KEEP:
            if vb>=v0: w(t+of,fm,val)
        for h in HITS:
            if h[1]==k and vb>=h[0]:
                HITS.remove(h); w(t+0x116,'<3B',0,0,0); w(t+0x138,'<i',h[3]); w(t+0x13C,'<4B',0,0,0,1); w(t+0x140,'<2B',h[2],0); w(t+0x143,'<B',h[4] if len(h)>4 else 0); w(t+0x120,'<3f',*rd(t+0x38,'<3f')); print('HIT',vb,h,s,flush=True); break
        return False
C("*game__"+os.environ.get("FN","func_005AFE80"))
gdb.execute("run")
''',1))
