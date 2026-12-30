# f2n2.sh main [game ...]: takes in what changed in these parts, then the loop (next_f2.sh)
cd /home/claude/outbreak-decomp; for t in ${@:-main}; do python3 -I tools/share.py $t | tail -1 | cut -c1-130; python3 -I tools/f2use.py $t | tail -1; done; sh /home/claude/outbreak-pc/tools/dev/next_f2.sh
