param(
    [string]$DependencyRoot = 'C:\Users\zhang\Documents\Codex\2026-12-22\hi\work',
    [string]$Compiler = 'D:\Dev-Cpp\MinGW64\bin\g++.exe'
)
$ErrorActionPreference = 'Stop'
$runtime = Join-Path $DependencyRoot 'compiler-runtime'
$opencv = Join-Path $DependencyRoot 'opencv-mingw-4.5.5'
$build = Join-Path $PSScriptRoot 'build'
New-Item -ItemType Directory -Path $build -Force | Out-Null
$oldPath = $env:Path
$oldTemp = $env:TEMP
$oldTmp = $env:TMP
try {
    $env:Path = "$runtime;$(Split-Path $Compiler);$oldPath"
    $env:TEMP = $build
    $env:TMP = $build
    & $Compiler "-B$runtime/" -std=c++17 -O2 -Wall -Wextra (Join-Path $PSScriptRoot 'src\main.cpp') "-I$opencv\include" "-L$opencv\x64\mingw\lib" -lopencv_objdetect455 -lopencv_highgui455 -lopencv_videoio455 -lopencv_imgproc455 -lopencv_core455 -o (Join-Path $build 'echoeye.exe')
    if ($LASTEXITCODE -ne 0) { throw 'Compilation failed.' }
    Get-ChildItem (Join-Path $opencv 'x64\mingw\bin') -Filter '*.dll' | Copy-Item -Destination $build
    foreach ($name in @('libgcc_s_seh-1.dll','libstdc++-6.dll','libwinpthread-1.dll')) {
        $dll = Join-Path (Join-Path $DependencyRoot 'mingw64\bin') $name
        if (!(Test-Path $dll)) { $dll = Join-Path (Split-Path $Compiler) $name }
        Copy-Item -LiteralPath $dll -Destination $build
    }
    & (Join-Path $build 'echoeye.exe') --self-test
    if ($LASTEXITCODE -ne 0) { throw 'Self-tests failed.' }
} finally {
    $env:Path = $oldPath
    $env:TEMP = $oldTemp
    $env:TMP = $oldTmp
}

