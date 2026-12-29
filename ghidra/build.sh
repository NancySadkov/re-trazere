#!/bin/bash
# (Re)apply maps/ to every program (or $1) and dump asm + C into out/
cd "$(dirname "$0")"
T=${1:-*}
touch out/build.log
./run.sh -process "$T" -scriptPath scripts -preScript BuildMap.java maps code -postScript BuildMap.java maps names -postScript Symbols.java maps -postScript Coverage.java maps -postScript Dump.java out < /dev/null > out/build.new 2>&1
for f in maps/*.expr; do k=$(basename $f .expr); [ out/$k.c -nt out/build.log ] && python tools/constnames.py out $k; done >> out/build.new 2>&1   # names Ghidra cannot show
mv out/build.new out/build.log
grep -E "MERGED|BYHASH|NORETURN|STACKSEG|SYMBOLS|NOVAR|DSCHANGED|DEMOTED|CALLOVR|ASMCONV|OVERRIDES|VOLATILE|COVER|NAMES|MISSFN|NOFUNC|NOCODE|NOTYPE|ERR |Traceback|SCRIPT ERR|ERROR|Exception" out/build.log | sed "s/^INFO  //;s/ (GhidraScript)//" | cut -c1-900 | sort | uniq -c | head -200
