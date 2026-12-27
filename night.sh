#!/bin/bash
# Let the robot play one night (or a Free Roam job) without a window: night.sh <night> [extra args]
cd "$(dirname "$0")"; P=$(pwd -W); export MSYS_NO_PATHCONV=1; L=.cache/night_${TAG:-$1}.log
timeout ${T:-260} "/c/Users/levi/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$P/DeadHook.uproject" /Game/Maps/City -game ${RHI:--RenderOffscreen} -ResX=${W:-320} -ResY=${H:-180} -ForceRes -unattended -nosplash -nosound -ModelContextProtocolPort=$((8019 + ${SLOT:-0})) -BelowNormal -UseFixedTimeStep -FPS=${FPS:-15} -Quality=0 -Test -Auto -Night=$1 -abslog="$P/$L" "${@:2}" > /dev/null 2>&1
echo "night ${TAG:-$1} exit $?: $(grep -cE 'STORY night [0-9]+ step' $L) steps, $(grep -oE 'STORY (night [0-9]+|job [a-z]+) done.*' $L | tail -1)"; grep -E "STORY (STUCK|FAILED|no|nobody)|Fatal|Ensure|Assertion|LogTemp: Error: |Unhandled|\[Callstack\].*DeadHook" $L | cut -c1-230 | sed 's/^\[[^]]*\]\[[^]]*\]//' | sort | uniq -c | head -${N:-12}
