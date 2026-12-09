# Opens the character creation screen (ui.md 1.4) by itself over L_Dev, to look at it: nothing is sent to the backend.
#   -Shots   takes three pictures into Saved\Screenshots\TamerOnline_Local\CharCreate and closes (local only, never committed)
#   -Gray    the project's own trainer instead of the local character pack
param([switch]$Shots, [switch]$Gray, [string]$Size = '1600x900')
$ErrorActionPreference = 'Stop'
$ptRoot = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
$ptEditor = 'C:/Program Files/Epic Games/UE_5.8/Engine/Binaries/Win64/UnrealEditor.exe'
$ptW, $ptH = $Size -split 'x'
$ptArgs = @(('"' + (Join-Path $ptRoot 'TamerOnline.uproject') + '"'), '/Game/TamerOnline/Maps/L_Dev', '-game', '-PTCreateScreen', '-PTCulture=pt-BR',
    '-windowed', "-ResX=$ptW", "-ResY=$ptH", '-NoSplash')
$ptArgs += $(if ($Gray) { '-PTGrayTrainer' } else { '-PTModularCatalog' })
if ($Shots) { $ptArgs += @('-PTCreateShots', '-unattended', '-DisablePlugins=XInputDevice') }
$ptLog = Join-Path $ptRoot ('Saved/Logs/create-screen-' + (Get-Date -Format yyyyMMdd-HHmmss) + '.log')
$ptArgs += ('"-abslog=' + $ptLog + '"')
$ptProcess = Start-Process $ptEditor -ArgumentList $ptArgs -PassThru
Write-Output ('Creation screen PID: ' + $ptProcess.Id + '; log: ' + $ptLog)
if ($Shots) { $ptProcess.WaitForExit(); exit $ptProcess.ExitCode }
