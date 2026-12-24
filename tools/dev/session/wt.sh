# wt.sh name save|- stop input [more options]: the Windows build under Wine
n=$1; sv=$2; st=$3; in=$4; shift 4; cd /tmp/w/win; rm -rf /tmp/w/ws_$n; if [ "$sv" = - ]; then mkdir -p /tmp/w/ws_$n; else cp -r ~/outbreak-work/$sv /tmp/w/ws_$n; fi
OUTBREAK_STOP=$st timeout 1500 sh /tmp/claude-0/wine.sh outbreak-f1.exe --keep-going --input $in --saves "Z:\\tmp\\w\\ws_$n" "$@" /root/outbreak-work/f1disc > /tmp/w/wine_$n.log 2>&1; echo "$n exit $?" >> /tmp/w/wine_$n.log
