@echo off
rem Dead Hook in Unreal, straight from the project. Esc opens the menu.
start "" "C:\Users\levi\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor.exe" "%~dp0DeadHook.uproject" /Game/Maps/City -game -fullscreen -ResX=1920 -ResY=1080 -nosplash -ModelContextProtocolPort=8018
