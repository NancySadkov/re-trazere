#!/bin/bash
# Create the Ghidra project from scratch (moves nothing: refuses if it exists), and build it twice (the second pass settles analysis results)
cd "$(dirname "$0")"
[ -e trazere.gpr ] && { echo "trazere.gpr exists"; exit 1; }
./run.sh -import bin/INTRO.unp.exe bin/LBOOT.exe bin/LEGPIC.unp.exe bin/SELECT.unp.exe bin/LEGGO.unp.exe bin/SETUP.unp.exe -noanalysis > out/import.log 2>&1
./run.sh -import ../game/PACS/S00.BIN ../game/PACS/R42.BIN -processor "x86:LE:16:Real Mode" -cspec default -loader BinaryLoader -loader-baseAddr 1000:0000 -noanalysis >> out/import.log 2>&1
grep -c "Import succeeded" out/import.log
./build.sh > out/build1.txt && ./build.sh
