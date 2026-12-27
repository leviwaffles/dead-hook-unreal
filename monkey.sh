#!/bin/bash
# Random keys: monkey.sh <seed> <game seconds> [args]
cd "$(dirname "$0")"; W=480 H=270 T=${T:-560} bash ui.sh monkey 999 -Quality=0 -Seed=$1 -For=$2 "${@:3}" 2>/dev/null | head -1; L=.cache/monkey_$1.log; cp .cache/act_monkey.log $L; grep -aE "Fatal|Assert|Ensure|FELL|Error: |\[Callstack\].*DeadHook" $L | grep -v "Unified" | cut -c1-240 | sort | uniq -c | head -12; echo "pictures of the way:"; grep -a "ACT monkey t" $L | awk 'NR%20==0' | cut -c60-150 | tail -${N:-9}
