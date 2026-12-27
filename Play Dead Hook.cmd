@echo off
rem Dead Hook in Unreal. The packed game (pack.sh makes it); without it, straight from the project.
if exist "%~dp0Pack\Windows\DeadHook.exe" ( start "" "%~dp0Pack\Windows\DeadHook.exe" & exit /b )
start "" "C:\Users\levi\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0DeadHook.uproject" /Game/Maps/City -game -fullscreen -ResX=1920 -ResY=1080 -nosplash -ModelContextProtocolPort=8018
