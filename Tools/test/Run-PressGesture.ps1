param([string]$VcVars = "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat")
$ErrorActionPreference = 'Stop'
$projectRoot = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
$outputDir = Join-Path $projectRoot 'Saved/Tests/PressGesture'
New-Item -ItemType Directory -Force -Path $outputDir | Out-Null
if (-not (Test-Path -LiteralPath $VcVars)) { throw 'Existing MSVC vcvars64.bat required; pass -VcVars.' }
$source = Join-Path $PSScriptRoot 'press_gesture_test.cpp'
$object = Join-Path $outputDir 'press_gesture_test.obj'
$executable = Join-Path $outputDir 'press_gesture_test.exe'
$command = 'call "{0}" >nul && cl /nologo /W4 /WX /EHsc /std:c++17 "{1}" /Fo"{2}" /Fe"{3}" && "{3}"' -f $VcVars, $source, $object, $executable
& $env:ComSpec /d /c $command
if ($LASTEXITCODE -ne 0) { throw "Press gesture compile/test failed: $LASTEXITCODE" }
