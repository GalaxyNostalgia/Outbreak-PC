#!/bin/sh
# resume_join.sh DIR: after resume_unpack.sh, put NETBIO00.DAT and NETBIO01.DAT together from their 250 MB
# parts in DIR (the user's _decomp_input/stage/full) and the end of the second that the pack has.
WORK=${OUTBREAK_WORK:-$HOME/outbreak-work}
D=$WORK/f1disc
cat "$1"/NETBIO00.DAT.00[0-3] > "$D/NETBIO00.DAT"
cat "$1"/NETBIO01.DAT.00[0-4] "$WORK/NETBIO01.tail" > "$D/NETBIO01.DAT"
for f in "NETBIO00.DAT 904636416" "NETBIO01.DAT 1379147776"; do
    set -- $f
    [ "$(stat -c %s "$D/$1")" = "$2" ] && echo "$1 ok" || echo "$1 has the wrong size: a part is missing or cut short"
done
