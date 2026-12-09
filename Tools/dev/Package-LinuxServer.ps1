<#
.SYNOPSIS
    The Linux dedicated server (docs/pipeline/server-linux.md): build TamerOnlineServer for Linux from Windows, cook, pak
    and copy to Saved\Builds\LinuxServer, with Tools\dev\linux\start-server.sh beside it.

        powershell -ExecutionPolicy Bypass -File Tools\dev\Package-LinuxServer.ps1 -Engine D:\UnrealEngine

    Needs an engine compiled FROM SOURCE (the Launcher engine has no server binaries and no Linux libraries) and the
    Linux cross-compile toolchain v26_clang-20.1.8-rockylinux8 (LINUX_MULTIARCH_ROOT set). The first run builds the
    engine's server modules for Linux: plan 1 to 3 hours.
#>
[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][string]$Engine,
    [string]$Maps = "/Game/TamerOnline/Maps/L_Starter+/Game/_LocalWorld01/L_World01",
    [ValidateSet("Development", "Shipping")][string]$Config = "Development"
)
$ErrorActionPreference = "Stop"
$Project = Resolve-Path (Join-Path $PSScriptRoot "..\..\TamerOnline.uproject")
$Out = Join-Path (Split-Path $Project) "Saved\Builds\LinuxServer"
$Uat = Join-Path $Engine "Engine\Build\BatchFiles\RunUAT.bat"
if (-not (Test-Path $Uat)) { throw "RunUAT not found under $Engine" }
if (Test-Path (Join-Path $Engine "Engine\Build\InstalledBuild.txt")) {
    throw "$Engine is an installed (Launcher) engine: a dedicated server needs an engine compiled from source"
}
if (-not $env:LINUX_MULTIARCH_ROOT -or -not (Test-Path $env:LINUX_MULTIARCH_ROOT)) {
    throw "LINUX_MULTIARCH_ROOT is not set: install the toolchain v26_clang-20.1.8-rockylinux8 first"
}

& $Uat BuildCookRun "-project=$Project" -server -noclient -serverplatform=Linux "-serverconfig=$Config" `
    -build -cook -stage -pak -archive "-archivedirectory=$Out" "-map=$Maps" -nop4 -utf8output -unattended
if ($LASTEXITCODE -ne 0) { throw "BuildCookRun failed ($LASTEXITCODE)" }
Copy-Item (Join-Path $PSScriptRoot "linux\start-server.sh") (Join-Path $Out "LinuxServer\start-server.sh") -Force
Write-Host "Done: $Out\LinuxServer (copy that folder to the Ubuntu machine; see docs/pipeline/server-linux.md)."
