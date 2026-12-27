#!/bin/bash
# Pictures of the street without a window: shots.sh <list file in .cache/shots> [extra options]
cd "$(dirname "$0")"; P=$(pwd -W); f=$1; shift
export MSYS_NO_PATHCONV=1; timeout ${T:-560} "/c/Users/levi/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$P/DeadHook.uproject" /Game/Maps/${MAP:-City} -game -RenderOffscreen -ResX=${W:-1600} -ResY=${H:-900} -ForceRes -unattended -nosplash -nosound -ModelContextProtocolPort=8019 -BelowNormal -Shots="$P/.cache/shots/$f" -Settle=${S:-150} -abslog="$P/.cache/shots.log" "$@" > /dev/null 2>&1; echo "exit $?"
grep -E "SHOT |Fatal|Ensure|error:|Failed to compile" .cache/shots.log | cut -c1-240 | sort -u | head -20
