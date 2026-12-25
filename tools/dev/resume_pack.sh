#!/bin/sh
# resume_pack.sh: pack what a new session can't get from git (your disc's extracted files in
# the decomp's orig/, its tools/compilers, the sparse disc and saves in $WORK) into
# $WORK/pack/resume.tar.gz.partNN (25 MB parts), without NETBIO00.DAT and
# all but the end of NETBIO01.DAT, which the user's stage/full has (resume_join.sh). These contain game data: they stay on your machine.
PC=$(cd "$(dirname "$0")/../.." && pwd)
WORK=${OUTBREAK_WORK:-$HOME/outbreak-work}
DECOMP=${OUTBREAK_DECOMP:-$(grep -s "^OUTBREAK_DECOMP_DIR" "$PC/build/linux32/CMakeCache.txt" | cut -d= -f2)}
DECOMP=${DECOMP:-$PC/decomp}
rm -rf "$WORK/pack"; mkdir -p "$WORK/pack"
T=1310720000                        # where the parts of NETBIO01.DAT in stage/full end
tail -c +$((T + 1)) "$WORK/f1disc/NETBIO01.DAT" > "$WORK/NETBIO01.tail"
tar -C / --exclude='f1disc/NETBIO00.DAT' --exclude='f1disc/NETBIO01.DAT' -cSf - "${WORK#/}/NETBIO01.tail" "${DECOMP#/}/orig" "${DECOMP#/}/tools/compilers" \
    "${WORK#/}/f1disc" "${WORK#/}/f1disc.have.json" "${WORK#/}/saves" $(for s in "$WORK"/save_s* "$WORK"/save_c* "$WORK/maps" "$WORK/roomscripts"; do [ -d "$s" ] && echo "${s#/}"; done) \
    | gzip -1 | split -b 25M -d - "$WORK/pack/resume.tar.gz.part"
rm "$WORK/NETBIO01.tail"
ls -la "$WORK/pack"
