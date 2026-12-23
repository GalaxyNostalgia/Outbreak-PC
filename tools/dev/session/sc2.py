import gdb,os,threading,time,signal,struct
gdb.execute("set pagination off");gdb.execute("set confirm off")
beat=[time.time()]
class S(gdb.Breakpoint):
    def stop(self): beat[0]=time.time(); return False
S("*game__func_005CD660")
def watch():
    time.sleep(float(os.environ.get('WARM','60'))); beat[0]=max(beat[0],time.time()-20)
    while True:
        time.sleep(2)
        pid=gdb.selected_inferior().pid
        if pid and time.time()-beat[0]>float(os.environ.get('HANG','25')): os.kill(pid,signal.SIGINT); return
threading.Thread(target=watch,daemon=True).start()
gdb.execute("run")
for c in ("bt 12",)+tuple(filter(None,os.environ.get('CMD','').split(';'))):
    try: gdb.execute(c)
    except Exception as e: print(c,e)
