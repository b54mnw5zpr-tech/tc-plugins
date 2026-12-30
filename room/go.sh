# go.sh navi|cobalt|green scale samples out.png
cd "$(dirname "$(readlink -f "$0")")"; B=${BPY:-/tmp/claude-0/s/136149644567/scratchpad/bl/e/bin/python}
case $1 in navi) export AX=-.95;a="studio2.py navi";p="7 19.5 18.2 1.05 .3 e";; cobalt) a="studio2.py cobalt";p="-7 19.5 17.5 .72 .3 d";; green) a="green3.py green";p="0 17 18.4 1.62 .3 f";; esac
$B $a $2 $3 "$4" rack $p 2>&1 | grep -E "Error|line |TIPPX"
