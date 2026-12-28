# cammenu.sh STOP: the Windows build in a window, scenario 4, third person; drive it with xdotool
k=4; R=""; at=2540; i=1; while [ $i -lt $k ]; do R="$R,RIGHT@$at+4"; at=$((at+54)); i=$((i+1)); done; o=162
IN="START@1950,CIRCLE@2150,CIRCLE@2350$R,CIRCLE@$((2550+o)),CIRCLE@$((2750+o)),CIRCLE@$((2950+o)),START@$((3150+o)),START@$((3200+o)),START@$((3250+o))"
rm -rf /tmp/w/ws_m; cp -r ~/outbreak-work/save_c5 /tmp/w/ws_m; printf 'third person = 1\n' > /tmp/w/win/settings.txt; cd /tmp/w/win
OUTBREAK_STOP=$1 WV="SDL_AUDIODRIVER=dummy OUTBREAK_SKIP=3720" timeout 3000 sh /tmp/claude-0/wine.sh outbreak-f1.exe --keep-going --input $IN --saves "Z:\\tmp\\w\\ws_m" /root/outbreak-work/f1disc > /tmp/w/wine_m.log 2>&1; echo "exit $?" >> /tmp/w/wine_m.log
