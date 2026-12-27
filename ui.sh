#!/bin/bash
# Pictures of screens: ui.sh <name> <seconds,seconds> [args such as -Menu -Page=settings]
cd "$(dirname "$0")"; P=$(pwd -W); export MSYS_NO_PATHCONV=1
timeout ${T:-120} "/c/Users/levi/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$P/DeadHook.uproject" /Game/Maps/City -game ${RHI:--RenderOffscreen} -ResX=${W:-1600} -ResY=${H:-900} -ForceRes -unattended -nosplash -nosound -ModelContextProtocolPort=${PORT:-8018} -BelowNormal ${FIX--UseFixedTimeStep -FPS=30} -Act=$1 -Snap=$2 -abslog="$P/.cache/act_$1${LOGTAG}.log" "${@:3}" > /dev/null 2>&1; echo "$1 exit $?"; ls .cache/shots/$1_*.png
