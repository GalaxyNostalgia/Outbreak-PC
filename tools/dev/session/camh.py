# camh.py: rooms.py, and which of each room's fixed cameras hide our player (bit 0 of unk190), the others (1), shadows (2, 3)
src=open('/tmp/claude-0/rooms.py').read()
src=src.replace("        if PUT and room==PUT[0]","""        if self.n==25:
            n=int(gdb.parse_and_eval("(int)((RoomCams*)&D_003AEF50)->count")) if 0 else rd(int(gdb.parse_and_eval('(unsigned)&D_003AEF50'))+CNT,'<B')[0]
            b=int(gdb.parse_and_eval('(unsigned)&D_003AEF50'))+CAMS; print('CAMS',room,n,[(i,rd(b+i*0x198+0x190,'<B')[0]) for i in range(n) if rd(b+i*0x198+0x190,'<B')[0]],flush=True)
        if PUT and room==PUT[0]""",1)
src=src.replace('gdb.execute("run")\n',"CNT=int(os.environ['CNT'],0); CAMS=int(os.environ['CAMS'],0)\ngdb.execute(\"run\")\n",1)
exec(src)
