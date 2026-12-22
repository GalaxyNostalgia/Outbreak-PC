"""Every action of a character, one after the other, on our own player: finds the crashes and the missing
functions that normal play takes hours to reach. Run through gdb by force_actions.sh."""
import os
import gdb

ACTS = [int(x, 16) for x in os.environ["ACTS"].split(",")]
PER = int(os.environ.get("PER", "70"))      # ticks each

gdb.execute("set pagination off")
gdb.execute("set confirm off")


class Tick(gdb.Breakpoint):
    left, at, base = 0, -1, None

    def stop(self):
        o = int(gdb.parse_and_eval("*(unsigned*)($esp+4)"))
        if self.base is None:
            self.base = int(gdb.parse_and_eval("(unsigned)&D_00476DD0"))
        if o != self.base:
            return False
        if self.left == 0:
            if self.at >= 0:
                act = [int(gdb.parse_and_eval(f"*(unsigned char*){o + 8 + i}")) for i in range(4)]
                print(f"action {ACTS[self.at]:02X}: ended as {act}", flush=True)
            self.at += 1
            if self.at >= len(ACTS):
                print("all done", flush=True)
                return True
            for i, v in enumerate((1, ACTS[self.at], 0, 0)):
                gdb.execute(f"set var *(unsigned char*){o + 8 + i}={v}")
            print(f"action {ACTS[self.at]:02X}", flush=True)
            self.left = PER
        self.left -= 1
        return False


Tick("*game__func_00639DF0")
gdb.execute("run")
try:
    gdb.execute("bt 12")                    # (a crash's; or where the last one was stopped)
    gdb.execute("kill")
except gdb.error as e:
    print(e)
gdb.execute("quit")
