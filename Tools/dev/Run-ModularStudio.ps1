param([switch]$Shots)
$ErrorActionPreference = 'Stop'
$ptRoot = (Resolve-Path (Join-Path $PSScriptRoot '../..')).Path
$ptEditor = 'C:/Program Files/Epic Games/UE_5.8/Engine/Binaries/Win64/UnrealEditor.exe'
if (-not (Test-Path (Join-Path $ptRoot 'Content/_LocalModularCharacter/DA_DevelopmentCatalog.uasset'))) {
    throw 'Local studio catalog absent. Run Tools/unreal/build_modular_studio_assets.py after compiling.'
}
$ptArgs = @(('"' + (Join-Path $ptRoot 'TamerOnline.uproject') + '"'), '/Game/TamerOnline/Maps/L_Dev', '-game', '-PTModularCatalog', '-PTModularStudio', '-PTCulture=pt-BR', '-windowed', '-ResX=1600', '-ResY=900', '-NoSplash', '"-LogCmds=LogPTGameplay Verbose"')
if ($Shots) { $ptArgs += @('-PTModularShots', '-unattended', '-DisablePlugins=XInputDevice') }
$ptLog = Join-Path $ptRoot ('Saved/Logs/modular-studio-' + (Get-Date -Format yyyyMMdd-HHmmss) + '.log')
$ptArgs += ('"-abslog=' + $ptLog + '"')
# Interactive game window is intentional for the user's visual test. Automation owns its returned PID.
$ptProcess = Start-Process $ptEditor -ArgumentList $ptArgs -PassThru -WindowStyle $(if ($Shots) {'Hidden'} else {'Normal'})
Write-Output ('Studio PID: ' + $ptProcess.Id + '; log: ' + $ptLog)
if ($Shots) { $ptProcess.WaitForExit(); exit $ptProcess.ExitCode }
