#!/bin/bash
# Pictures of screens: ui.sh <name> <seconds,seconds> [args such as -Menu -Page=settings]
cd "$(dirname "$0")"; P=$(pwd -W); export MSYS_NO_PATHCONV=1
# never next to the real game: the card has room for one
tasklist | grep -qi "DeadHook-Win64" && { echo "THE GAME IS OPEN: no pictures now"; exit 9; }
( while sleep 1; do tasklist | grep -qi "DeadHook-Win64" && { powershell -NoProfile -Command "Get-CimInstance Win32_Process | ? { \$_.CommandLine -like '*-ModelContextProtocolPort=${PORT:-8018} *' -and \$_.Name -like 'UnrealEditor*' } | % { Stop-Process -Id \$_.ProcessId -Force }"; break; }; done ) & W8=$!; trap "kill $W8 2>/dev/null" EXIT
timeout ${T:-120} "/c/Users/levi/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$P/DeadHook.uproject" /Game/Maps/City -game ${RHI:--RenderOffscreen} -ResX=${W:-1600} -ResY=${H:-900} -ForceRes -unattended -nosplash -nosound -ModelContextProtocolPort=${PORT:-8018} -BelowNormal ${FIX--UseFixedTimeStep -FPS=30} -Act=$1 -Snap=$2 -abslog="$P/.cache/act_$1${LOGTAG}.log" "${@:3}" > /dev/null 2>&1; echo "$1 exit $?"; ls .cache/shots/$1_*.png
