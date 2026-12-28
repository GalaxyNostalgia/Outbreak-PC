(for k in 1 3 5; do sh /tmp/claude-0/wrun.sh t$k $k 8000 $k --headless; done) & (for k in 2 4; do sh /tmp/claude-0/wrun.sh t$k $k 8000 $k --headless; done); wait; echo done > /tmp/w/winall.done
