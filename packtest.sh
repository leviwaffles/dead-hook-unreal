#!/bin/bash
# Check the packed game with scripted runs, each only when the graphics card is free: packtest.sh ; pictures in .cache/packshots
cd "$(dirname "$0")"; export MSYS_NO_PATHCONV=1; O=.cache/packshots; rm -rf $O; mkdir -p $O
free() { n=0; for i in $(seq 1 700); do u=$(nvidia-smi --query-gpu=memory.used --format=csv,noheader,nounits); if [ "$u" -lt 1800 ] && ! tasklist | grep -qiE "DeadHook|UnrealEditor|TerminalGrade"; then n=$((n+1)); [ $n -ge 3 ] && return 0; else n=0; fi; sleep 3; done; return 1; }
while read -r s snaps rest; do
	free || { echo "$s: the card never got free"; continue; }
	touch .cache/mark; timeout 260 Pack/Windows/DeadHook/Binaries/Win64/DeadHook-Win64-Shipping.exe /Game/Maps/City -RenderOffscreen -ResX=1920 -ResY=1080 -ForceRes -unattended -nosplash -nosound -BelowNormal -UseFixedTimeStep -FPS=30 -Act=$s -Snap=$snaps $rest > /dev/null 2>&1 < /dev/null; echo "$s exit $?"
	find Pack "$LOCALAPPDATA/DeadHook" -newer .cache/mark -name "*.png" -exec mv {} $O/ \; 
done <<'L'
docks 4,12,23 -Cash=5000
keep 20,40,60 -Own -Cash=90000
money 15,30,45,60 -Auto -Night=0 -Job=money -Own -Test
L
ls $O; find Pack "$LOCALAPPDATA/DeadHook" -newer .cache/packshots -type f | head
