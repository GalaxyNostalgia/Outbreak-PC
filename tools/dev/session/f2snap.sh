# snapshot of the working trees for a build of its own (without the game part's drafts while they are being made: SNAPGAME=1 takes them too)
D=/home/claude/outbreak-decomp; W=/tmp/w/win
rsync -a --delete --exclude 'f2auto*' $D/include $D/config $D/tools $W/dec/ 2>/dev/null; for p in main submain demo single netaq netwk ${SNAPGAME:+game}; do rsync -a --delete --exclude 'f2auto*' $D/src/SLPM_654.28/$p/ $W/dec/src/SLPM_654.28/$p/; done
rsync -a --exclude build --exclude .git --exclude decomp /home/claude/outbreak-pc/ $W/pc/
