# a.sh func : File 2 asm of a function, short
cd /home/claude/outbreak-decomp
F=$(find asm/SLPM_656.92 -name "func_$1.s" | head -1)
if [ -z "$F" ]; then F=$(grep -rl "glabel func_$1" asm/SLPM_656.92 | head -1); [ -z "$F" ] && { echo none; exit; }; awk "/glabel func_$1/{p=1} p{print} /endlabel func_$1/{exit}" $F; else cat $F; fi | sed -E 's#^ */\* *[0-9A-F]+ ([0-9A-F]+) [0-9A-F]+ \*/ *#\1 #; s/  +/ /g'
