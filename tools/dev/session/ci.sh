#!/bin/sh
# commit+push decomp (msg $1) if 27 OK, move the submodule; no loop run
cd /home/claude/outbreak-decomp || exit 1
python3 -I tools/build.py > /tmp/claude-0/build.txt 2>&1; n=$(grep -c " OK " /tmp/claude-0/build.txt); echo "OK=$n"
[ "$n" = 27 ] || { grep -v " OK " /tmp/claude-0/build.txt | tail -8; exit 1; }
git add -A src include config tools docs README.md && git -c user.name=Claude -c user.email=noreply@anthropic.com commit -q -m "$1

Co-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>
Claude-Session: ${SESSION_URL:?set SESSION_URL to this session}" && git push -q 2>&1 | grep -v "moved\|new location\|GalaxyNost"
cd ../outbreak-pc/decomp && git fetch -q && git checkout -q origin/main && git log --oneline -1
