# f2bt.sh: who called the function that is missing
gdb -batch -ex "break pc_unimplemented" -ex run -ex "bt 8" --args /home/claude/outbreak-pc/build/f2/outbreak-f2 $ARGS --saves /root/outbreak-work/f2/saves /root/outbreak-work/f2disc 2>&1 | grep "^#" | sed 's/ at .*src./ /' | cut -c1-150
