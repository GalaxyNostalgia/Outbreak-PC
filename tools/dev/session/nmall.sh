# nmall.sh file: differ counts of guarded functions
cd /home/claude/outbreak-decomp; sed 's/^#ifdef NON_MATCHING.*/#if 1/' $1 > src/SLPM_654.28/game/_nm_tmp.c; python3 -I tools/try.py f1.game src/SLPM_654.28/game/_nm_tmp.c | grep -v "^OK\|  OK" | cut -c1-150; rm -f src/SLPM_654.28/game/_nm_tmp.c
