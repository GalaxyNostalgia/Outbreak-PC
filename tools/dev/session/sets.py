exec(open('/tmp/claude-0/rooms.py').read().split('S("*game__func_005CD660")')[0])
class T(gdb.Breakpoint):
    n=0
    def stop(self):
        self.n+=1
        if self.n!=40: return False
        a=A('D_0071A030'); 
        for i in range(0x80):
            b=rd(a+i*0x60,'<96B')
            if b[2] or b[0x22] or b[1]: print("SET",i,"obj %02x type %02x var %d flag %d room %d b27 %s unk2A %d pos %s hp %d"%(b[1],b[2],b[3],b[4],b[0x22],b[5:8],b[0x2A],rd(a+i*0x60+0x10,'<3i'),rd(a+i*0x60+0x1c,'<h')[0]))
        return True
T("*game__func_005CD660"); gdb.execute("run")
