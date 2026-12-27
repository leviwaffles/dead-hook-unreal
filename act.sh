#!/bin/bash
# Play a scripted test without a window: act.sh walk|drive [seconds for pictures, e.g. 3,6]
cd "$(dirname "$0")"; P=$(pwd -W); export MSYS_NO_PATHCONV=1
timeout ${T:-170} "/c/Users/levi/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$P/DeadHook.uproject" /Game/Maps/${MAP:-City} -game -RenderOffscreen -ResX=${W:-1280} -ResY=${H:-720} -ForceRes -unattended -nosplash -nosound -ModelContextProtocolPort=8019 -BelowNormal -UseFixedTimeStep -FPS=${FPS:-30} -Act=$1 -Snap=${2:-99} -abslog="$P/.cache/act_$1.log" "${@:3}" > /dev/null 2>&1; echo "$1 exit $?"
grep -E "ACT |Fatal|Ensure|error:|Assert" .cache/act_$1.log | cut -c1-200 | sed 's/.*Display: //' | head -40
