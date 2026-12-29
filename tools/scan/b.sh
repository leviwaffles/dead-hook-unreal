KV=$(ls "/c/Program Files (x86)/Windows Kits/10/Include" | sort | tail -1)
M='C:/Program Files (x86)/Microsoft Visual Studio/18/BuildTools/VC/Tools/MSVC/14.50.35717'; K='C:/Program Files (x86)/Windows Kits/10'
export INCLUDE="$M/include;$K/Include/${KV:?}/ucrt;$K/Include/${KV:?}/um;$K/Include/${KV:?}/shared" LIB="$M/lib/x64;$K/Lib/${KV:?}/ucrt/x64;$K/Lib/${KV:?}/um/x64" MSYS_NO_PATHCONV=1
"/c/Program Files (x86)/Microsoft Visual Studio/18/BuildTools/VC/Tools/MSVC/14.50.35717/bin/Hostx64/x64/cl.exe" /nologo /O2 /EHsc /std:c++17 /D_CRT_SECURE_NO_WARNINGS scan.cpp /Fe:scan.exe 2>&1 | grep -i "error" | head
