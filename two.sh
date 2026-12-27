#!/bin/bash
# Two games on this PC, playing together without the graphics card: two.sh <script a> <script b> [args]
cd "$(dirname "$0")"; (PORT=8024 FIX= LOGTAG=a ./logic.sh $1 -Host -Name=ANNA "${@:3}" > .cache/l_a.txt) & (sleep 6; PORT=8025 FIX= LOGTAG=b ./logic.sh $2 -Join=127.0.0.1 -Name=BEN "${@:3}" > .cache/l_b.txt) & wait
for X in a:$1 b:$2; do echo "== $X"; grep -vE "ACT [a-z]+ t |is mine now|give from|SHARED" .cache/act_${X#*:}${X%:*}.log | grep -E "ACT |HELP|SHARE|NET |STORY|KEEP|BADGE|Error: |Ensure|Assertion|Unhandled|\[Callstack\].*DeadHook" | sed 's/^\[[^]]*\]\[[^]]*\]LogTemp: Display: //' | cut -c1-230 | head -${N:-60}; echo "handed over $(grep -c 'give from' .cache/act_${X#*:}${X%:*}.log)"; done
