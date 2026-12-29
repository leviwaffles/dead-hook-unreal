#!/bin/bash
# Make the stand-alone game in Pack/ : no editor needed to play it.
cd "$(dirname "$0")"; powershell -NoProfile -ExecutionPolicy Bypass -File tools/pack.ps1 > .cache/pack.log 2>&1; echo "pack exit $?"; grep -E "BUILD SUCCESSFUL|BUILD FAILED|Error:|ERROR" .cache/pack.log | sort -u | head -20; du -sh Pack
./startcheck.sh
