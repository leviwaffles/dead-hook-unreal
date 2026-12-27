#!/bin/bash
# How fast it really runs: speed.sh <script> <quality 0-2> [args]. Only true with nothing else on the graphics card.
cd "$(dirname "$0")"; P=$(pwd -W); export MSYS_NO_PATHCONV=1; L=speed_$1_$2
timeout ${T:-200} "/c/Users/levi/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$P/DeadHook.uproject" /Game/Maps/City -game -RenderOffscreen -ResX=${W:-1920} -ResY=${H:-1080} -ForceRes -unattended -nosplash -nosound -ModelContextProtocolPort=8024 -Act=$1 -Quality=$2 -csvCategories=Basic -ExecCmds="csvprofile frames=${F:-4000}" -csvStatNames -abslog="$P/.cache/$L.log" "${@:3}" > /dev/null 2>&1
C=$(ls -t Saved/Profiling/CSV/*.csv | head -1); . .cache/env; $PY - "$C" <<'Z'
import csv,sys,numpy as np
r=list(csv.reader(open(sys.argv[1],errors='replace'))); h=r[-2]; g=r[1:-2]
for n in ('FrameTime','GameThreadTime','RenderThreadTime','GPUTime','RHI/DrawCalls','PhysicalUsedMB'):
    if n in h:
        i=h.index(n); a=np.array([float(x[i]) for x in g if len(x)>i and x[i]][400:]); print(n,'mean %.1f  median %.1f  95%% %.1f  99%% %.1f  max %.0f  (%d)'%(a.mean(),np.median(a),np.percentile(a,95),np.percentile(a,99),a.max(),len(a)))
Z
