#!/bin/bash
# Unreal editor without a window, connector on 127.0.0.1:8017 (another project's editor must use another port)
cd "$(dirname "$0")"; P=$(pwd -W)
exec "/c/Users/levi/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$P/DeadHook.uproject" -RenderOffscreen -unattended -nosplash -nosound -ModelContextProtocolStartServer -ModelContextProtocolPort=${PORT:-8017} -BelowNormal -abslog="$P/.cache/editor.log" "$@" > .cache/editor.out 2>&1
