<#
.SYNOPSIS
    The Windows game for friends (docs/pipeline/server-linux.md): build, cook, pak and copy to Saved\Builds\Windows.
    Works with the Launcher engine. The game finds the server through the backend (login, then Play): the server
    registers its own public address, so nothing in this package names a server.

        powershell -ExecutionPolicy Bypass -File Tools\dev\Package-Windows.ps1

    Takes about 30 to 90 minutes the first time (the cook), much less after. Close the editor first.
.PARAMETER Maps
    The maps to cook, '+' between them. L_World01 and L_Pirate are local to this PC (never in git) but may go in a
    local build.
.PARAMETER LocalArt
    A build for THIS PC only (never to share): the local creature models and the modular character pack, which the
    project never cooks (DefaultGame.ini DirectoriesToNeverCook), are cooked in. DefaultGame.ini is changed for the cook
    and put back afterwards, even when the cook fails.
.PARAMETER Out
    Where the game goes (default Saved\Builds\Windows).
#>
[CmdletBinding()]
param(
    [string]$Engine = "C:\Program Files\Epic Games\UE_5.8",
    [string]$Maps = "/Game/TamerOnline/Maps/L_Starter+/Game/_LocalWorld01/L_World01",
    [ValidateSet("Development", "Shipping")][string]$Config = "Development",
    [switch]$LocalArt,
    [string]$Out = ""
)
$ErrorActionPreference = "Stop"
$Project = Resolve-Path (Join-Path $PSScriptRoot "..\..\TamerOnline.uproject")
if (-not $Out) { $Out = Join-Path (Split-Path $Project) "Saved\Builds\Windows" }
$Uat = Join-Path $Engine "Engine\Build\BatchFiles\RunUAT.bat"
if (-not (Test-Path $Uat)) { throw "RunUAT not found under $Engine" }

$GameIni = Join-Path (Split-Path $Project) "Config\DefaultGame.ini"
$Original = $null
if ($LocalArt) {
    # Read and written as UTF-8 bytes (the file has accented names; PowerShell 5 would read it as ANSI).
    $Original = [System.IO.File]::ReadAllText($GameIni, [System.Text.Encoding]::UTF8)
    $Local = $Original
    foreach ($Dir in @("/Game/_LocalPlaceholder", "/Game/_LocalModularCharacter")) {
        $Local = $Local.Replace("+DirectoriesToNeverCook=(Path=""$Dir"")", "+DirectoriesToAlwaysCook=(Path=""$Dir"")")
    }
    [System.IO.File]::WriteAllText($GameIni, $Local, (New-Object System.Text.UTF8Encoding($false)))
    Write-Host "Local art cooked in (this build is for this PC only)."
}
try {
    & $Uat BuildCookRun "-project=$Project" -platform=Win64 "-clientconfig=$Config" -build -cook -stage -pak -archive `
        "-archivedirectory=$Out" "-map=$Maps" -nop4 -utf8output -unattended
    if ($LASTEXITCODE -ne 0) { throw "BuildCookRun failed ($LASTEXITCODE)" }
}
finally {
    if ($null -ne $Original) {
        [System.IO.File]::WriteAllText($GameIni, $Original, (New-Object System.Text.UTF8Encoding($false)))
        Write-Host "DefaultGame.ini put back."
    }
}
Write-Host "Done: $Out\Windows (zip that folder and send it; TamerOnline.exe starts the game)."
