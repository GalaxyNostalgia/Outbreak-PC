# two.sh: runs /tmp/w/j1 and /tmp/w/j2 (shell files) at once after one build
cd /home/claude/outbreak-pc; ninja -C build/trace32 > /tmp/w/nj.log 2>&1 || { grep -E "error|undefined|isn't" /tmp/w/nj.log | cut -c1-300 | head; exit 1; }
sh /tmp/w/j1 2>&1 | cut -c1-${W:-300} > /tmp/w/o1 & sh -c "sleep 3; sh /tmp/w/j2" 2>&1 | cut -c1-${W:-300} > /tmp/w/o2; wait; cat /tmp/w/o1; echo =====; cat /tmp/w/o2
