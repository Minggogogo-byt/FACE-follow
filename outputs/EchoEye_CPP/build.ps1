$ErrorActionPreference = 'Stop'
$projectRoot = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$compiler = 'D:\Dev-Cpp\MinGW64\bin\g++.exe'
$runtime = Join-Path $projectRoot 'work\compiler-runtime'
$opencv = Join-Path $projectRoot 'work\opencv-mingw-4.5.5'
$oldPath = $env:Path
$oldTemp = $env:TEMP
$oldTmp = $env:TMP
try {
    $env:Path = "$runtime;D:\Dev-Cpp\MinGW64\bin;$oldPath"
    $env:TEMP = Join-Path $projectRoot 'work'
    $env:TMP = $env:TEMP
    $arguments = @(
        "-B$runtime/", '-std=c++17', '-O2', '-Wall', '-Wextra',
        (Join-Path $PSScriptRoot 'main.cpp'),
        "-I$opencv\include", "-L$opencv\x64\mingw\lib",
        '-lopencv_objdetect455', '-lopencv_highgui455',
        '-lopencv_videoio455', '-lopencv_imgproc455', '-lopencv_core455',
        '-o', (Join-Path $PSScriptRoot 'echoeye.exe')
    )
    & $compiler @arguments
    if ($LASTEXITCODE -ne 0) { throw 'Compilation failed.' }
    & (Join-Path $PSScriptRoot 'echoeye.exe') --self-test
    if ($LASTEXITCODE -ne 0) { throw 'Geometry tests failed.' }
} finally {
    $env:Path = $oldPath
    $env:TEMP = $oldTemp
    $env:TMP = $oldTmp
}
