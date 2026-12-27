#!/bin/bash
# Close this project's windowless editor (only the one listening on our port)
cd "$(dirname "$0")"; id=$(netstat -ano | grep "127.0.0.1:${PORT:-8017} .*LISTEN" | awk '{print $NF}' | head -1); [ -z "$id" ] && { echo "not running"; exit; }
. .cache/env; timeout 6 "$PY" tools/ue.py run tools/editor/quit.py > /dev/null 2>&1; for i in $(seq 15); do tasklist //FI "PID eq $id" | grep -q "$id" || { echo closed; exit; }; sleep 1; done
wmic process where "ProcessId=$id" get CommandLine | grep -q DeadHookUnreal && taskkill //PID $id //F
