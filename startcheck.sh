#!/bin/bash
# Does the packed game start and keep running? No graphics card, no sound, a save of its own.
cd "$(dirname "$0")"; export MSYS_NO_PATHCONV=1; X=Pack/Windows/DeadHook/Binaries/Win64/DeadHook-Win64-Shipping.exe; S=$SECONDS
timeout ${T:-25} "$X" -nullrhi -unattended -nosound -nosplash -BelowNormal -Test -Save=startcheck > /dev/null 2>&1; R=$?
if [ $R = 124 ]; then echo "START OK: still running after $((SECONDS-S)) s"; else echo "START FAILED: exit $R after $((SECONDS-S)) s"; exit 1; fi
