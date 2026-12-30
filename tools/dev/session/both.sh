# both.sh "decomp message" "port message": checks, commits and pushes both
cd /home/claude/outbreak-decomp; python3 -I tools/firewall.py | tail -1
for f in $(git status --short src | awk '{print $2}'); do case $f in *.c) o=$(basename $(dirname $f)); python3 /tmp/claude-0/guards.py $f $o >/dev/null 2>&1;; esac; done
sh /tmp/claude-0/ci.sh "$1"
cd /home/claude/outbreak-pc; git add -A src config tools docs CMakeLists.txt decomp README.md CLAUDE.md
git -c user.name=Claude -c user.email=noreply@anthropic.com commit -q -m "$2

Co-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>
Claude-Session: $SESSION_URL"; git push -q 2>&1 | grep -v "remote:"; git log --oneline -1; git status -sb | head -1
