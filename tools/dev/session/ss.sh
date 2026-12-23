# ss.sh ovl func : compact asm
awk "/glabel $2\$/,/endlabel $2\$/" asm/SLPM_654.28/$1/text.s | sed 's/ \/\* Failed.*//; s/^ *\/\*[^*]*\*\/ //; s/\$//g; s/^   *\([a-z]\)/\1/; s/  */ /g'
