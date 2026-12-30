# f2dis.sh main 001C2A50 ...: File 2 functions, their assembly without the noise
cd /home/claude/outbreak-decomp; t=$1; shift; for f in $@; do awk "/glabel func_$f\$/{p=1} p{print} /endlabel func_$f/{exit}" asm/SLPM_656.92/$t/text.s | sed 's/^[^*]*\*[^*]*\*\/ *//; s/  */ /g; s/%hi(\([^)]*\))/\1/; s/%lo(\([^)]*\))/\1/; s/%gp_rel(\([^)]*\))/\1/;s/\/\*.*//'; done
