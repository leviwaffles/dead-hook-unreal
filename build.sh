#!/bin/bash
# Compile the project. -WaitMutex: wait in line if another Unreal project on this PC is compiling.
cd "$(dirname "$0")"; P=$(pwd -W)
"/c/Users/levi/Epic Games/UE_5.9/Engine/Binaries/ThirdParty/DotNet/"*/win-x64/dotnet.exe "C:/Users/levi/Epic Games/UE_5.9/Engine/Binaries/DotNET/UnrealBuildTool/UnrealBuildTool.dll" ${T:-DeadHookEditor} Win64 ${C:-Development} -Project="$P/DeadHook.uproject" -WaitMutex -NoHotReload -NoUBA -MaxParallelActions=${J:-8} "$@"
