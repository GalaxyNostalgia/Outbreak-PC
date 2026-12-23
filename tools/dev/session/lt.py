exec(open('/tmp/claude-0/rooms.py').read().replace('gdb.execute("set confirm off")','''gdb.execute("set confirm off")
class LT(gdb.Breakpoint):
    def stop(self):
        try:
            n=gdb.parse_and_eval('name'); print("LOAD",n.string() if int(n) else None, "D50", flush=True)
        except Exception as e: print("LOAD?",e)
        return False
class LM(gdb.Breakpoint):
    def stop(self):
        print("MODEL name",gdb.parse_and_eval('name'),"id",gdb.parse_and_eval('id'),flush=True)
        try: print("  obj", gdb.parse_and_eval('(char*)&D_00320F50').string())
        except Exception as e: print(e)
        return False
LT('func_001A9270'); LM('func_001A9DA0')
''',1))
