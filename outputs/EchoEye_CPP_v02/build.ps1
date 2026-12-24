$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$compiler = 'D:\Dev-Cpp\MinGW64\bin\g++.exe'
$runtime = Join-Path $root 'work\compiler-runtime'
$opencv = Join-Path $root 'work\opencv-mingw-4.5.5'
$oldPath = $env:Path
$oldTemp = $env:TEMP
$oldTmp = $env:TMP
try {
    $env:Path = "$runtime;D:\Dev-Cpp\MinGW64\bin;$oldPath"
    $env:TEMP = Join-Path $root 'work'; $env:TMP = $env:TEMP
    & $compiler "-B$runtime/" -std=c++17 -O2 -Wall -Wextra (Join-Path $PSScriptRoot 'main.cpp') "-I$opencv\include" "-L$opencv\x64\mingw\lib" -lopencv_objdetect455 -lopencv_highgui455 -lopencv_videoio455 -lopencv_imgproc455 -lopencv_core455 -o (Join-Path $PSScriptRoot 'echoeye_v02.exe')
    if ($LASTEXITCODE -ne 0) { throw 'Compilation failed.' }
    & (Join-Path $PSScriptRoot 'echoeye_v02.exe') --self-test
} finally { $env:Path = $oldPath; $env:TEMP = $oldTemp; $env:TMP = $oldTmp }
