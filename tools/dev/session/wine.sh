#!/bin/sh
# clean environment for the 32-bit wine
exec env -i DISPLAY=:7 HOME=/root PATH=/usr/bin:/bin WINEPREFIX=/tmp/claude-0/wine3 WINEARCH=win32 WINEDEBUG=${WINEDEBUG:--all} OUTBREAK_STOP=$OUTBREAK_STOP OUTBREAK_GS_THREADS=$OUTBREAK_GS_THREADS ${WV} wine "$@"
