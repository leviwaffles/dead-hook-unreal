#!/bin/bash
# A scripted run without the graphics card (somebody may be playing): logic.sh <name> [args]   env T, PORT, LOGTAG, FIX
cd "$(dirname "$0")"; P=$(pwd -W); export MSYS_NO_PATHCONV=1; L=.cache/act_$1${LOGTAG}.log
timeout ${T:-200} "/c/Users/levi/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$P/DeadHook.uproject" /Game/Maps/City -game -nullrhi -unattended -nosplash ${SND--nosound} -ModelContextProtocolPort=${PORT:-8022} -BelowNormal ${FIX--UseFixedTimeStep -FPS=30} -Act=$1 -Night=0 -Test -Quality=0 -abslog="$P/$L" "${@:2}" > /dev/null 2>&1; echo "$1$LOGTAG exit $?"
grep -E "ACT [a-z]+ stage|ROOF|DOCK|BADGE|DOG|KEEP|SHARE |HELP|NET|STORY|LogTemp: Error: |Ensure|Assertion|Unhandled|\[Callstack\].*DeadHook" $L | sed 's/^\[[^]]*\]\[[^]]*\]LogTemp: Display: //' | cut -c1-${C:-260} | head -${N:-70}
