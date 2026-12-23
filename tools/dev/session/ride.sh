cd /home/claude/outbreak-pc; cmake --build build/trace32 > /tmp/claude-0/cm.log 2>&1 || { grep 'error\|undefined' /tmp/claude-0/cm.log | cut -c1-300 | head -30; exit 1; }
FLAGLOG=1 GIVE=33,100,0x3207 PUT=${PUTV:-33,110,}5920,-800,3700 FIRST=60 STAY=90000 NOIN=",START@3800,CIRCLE@3900,CIRCLE@3960,CIRCLE@4020,CIRCLE@5100,LEFT@5170,CIRCLE@5220,LEFT@5290,CIRCLE@5340$X" TMO=${TMO:-900} sh /tmp/claude-0/sc3bg.sh use 33 ${1:-6500}
grep "left out\|SIG\|warn\|error\|^#\|FLAGS\|ROOM\|THINGS\|PUT" /tmp/claude-0/r_use/log | cut -c1-240| head -${H:-50}
F=$(ls /tmp/claude-0/r_use/frames | sed 's/frame_0*//;s/.ppm//' | awk "\$1>${2:-5000} && \$1<${4:-999999}" | awk "NR%${3:-30}==1" | head -24); B=1.6 sh /tmp/claude-0/sheetd.sh /tmp/claude-0/r_use $F
