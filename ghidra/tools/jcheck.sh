#!/bin/bash
# fast compile check of the Ghidra scripts
cd "$(dirname "$0")/.."
CP=$(ls /c/soft/ghidra_12.1.3_PUBLIC/Ghidra/{Framework,Features/{Base,Decompiler}}/{,*/}lib/*.jar 2>/dev/null | while read f; do cygpath -m "$f"; done | tr '\n' ';')
mkdir -p out/cls; /c/soft/jdk-21/bin/javac -nowarn -proc:none -cp "$CP" -d out/cls scripts/*.java 2>&1 | grep -A3 error
