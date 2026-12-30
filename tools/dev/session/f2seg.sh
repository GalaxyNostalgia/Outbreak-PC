# f2seg.sh: where File 2 crashes
gdb -batch -ex run -ex "bt 8" -ex "x/3i \$pc" -ex "info registers eax ecx edx ebx" --args /home/claude/outbreak-pc/build/f2/outbreak-f2 $ARGS --saves /root/outbreak-work/f2/saves /root/outbreak-work/f2disc 2>&1 | grep -A14 "SIG" | sed 's/ at .*src./ /' | cut -c1-170
