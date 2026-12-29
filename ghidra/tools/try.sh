#!/bin/bash
# Fast check of your maps edits for one address range; the project itself is not changed.
# usage: tools/try.sh <outDir> <PROGRAM key> <lo> <hi>      writes <outDir>/<PROG>.c/.asm, prints errors for that range
# Runs on one of three private copies of the project (work/slot1..3, refreshed after every build), so three checks can run at once.
cd "$(dirname "$0")/.."
S=
for i in $(seq 280); do
  for k in 1 2 3; do
    L=work/slot$k.lock
    if [ -d $L ] && ! kill -0 "$(cat $L/pid 2>/dev/null)" 2>/dev/null && [ -n "$(find $L -maxdepth 0 -mmin +4)" ]; then rm -rf $L; fi
    if mkdir $L 2>/dev/null; then echo $$ > $L/pid; S=$k; break 2; fi
  done
  sleep 1
done
[ -z "$S" ] && { echo "all slots busy, try again"; exit 1; }
trap 'rm -rf work/slot'$S'.lock' EXIT
if [ ! -e work/slot$S/trazere.gpr ] || [ out/build.log -nt work/slot$S/trazere.gpr ]; then
  rm -rf work/slot$S; mkdir -p work/slot$S; cp -r trazere.gpr trazere.rep work/slot$S/; touch work/slot$S/trazere.gpr
fi
P=$(awk -v k=$2 '$2==k{print $1}' maps/programs.txt); mkdir -p "$1"
PROJ=work/slot$S ./run.sh -process "$P" -readOnly -noanalysis -scriptPath scripts -postScript BuildMap.java maps names -postScript Symbols.java maps $3 $4 -postScript Dump.java "$1" $3 $4 > "$1/log.txt" 2>&1
[ -e maps/$2.expr ] && python tools/constnames.py "$1" $2 >> "$1/log.txt" 2>&1
grep -E "MERGED|SYMBOLS|NOVAR|NOTYPE|ERR |Traceback|SCRIPT ERROR|ERROR|Exception" "$1/log.txt" | sed "s/^INFO  //;s/ (GhidraScript)//" | cut -c1-220 | head -80
echo "try: $(grep -c '^/\* .* @1000:' "$1"/*.c | tail -1) functions written"
