# rsdump.py: rooms.py, and keeps each room's script (its table and what that points to) in $OUT/room_N.bin for rscr.py
src=open('/tmp/claude-0/rooms.py').read()
src=src.replace('''        if PUT and room==PUT[0]''','''        if self.n==25:
            import pickle
            s=int(gdb.parse_and_eval('(unsigned)D_00306590.script'))
            lo=s-0x18000; b=b''
            for a in range(lo,s+0x18000,0x1000):
                try: b+=bytes(inf().read_memory(a,0x1000))
                except Exception: b+=bytes(0x1000)
            os.makedirs(os.environ.get('OUT','/tmp/w/rs'),exist_ok=True); open(os.environ.get('OUT','/tmp/w/rs')+'/room_%d.bin'%room,'wb').write(struct.pack('<2I',s,lo)+b); print('SCRIPT',room,hex(s),flush=True)
        if PUT and room==PUT[0]''',1)
exec(src)
