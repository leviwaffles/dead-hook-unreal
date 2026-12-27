$P = Split-Path $PSScriptRoot
& "C:\Users\levi\Epic Games\UE_5.9\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun "-project=$P\DeadHook.uproject" -noP4 -platform=Win64 -clientconfig=Shipping -build -cook -stage -pak -iostore -compressed -archive "-archivedirectory=$P\Pack" -utf8output -nodebuginfo "-ubtargs=-NoUBA -MaxParallelActions=6" "-AdditionalCookerOptions=-BelowNormal -ModelContextProtocolPort=8026"
exit $LASTEXITCODE
