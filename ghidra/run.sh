#!/bin/bash
# usage: run.sh <analyzeHeadless args after project>   (project: ghidra/trazere)
cd "$(dirname "$0")"
export JAVA_HOME=/c/soft/jdk-21
P=$(cygpath -w "$PWD${PROJ:+/$PROJ}")
exec cmd //c "C:\\soft\\ghidra_12.1.3_PUBLIC\\support\\analyzeHeadless.bat" "$P" trazere "$@"
