# The save test of M5 against the development backend: a real server and a real client, three sessions.
#
#   1. The player joins with a ticket, gets a creature (a staff command); the server saves it at once; THE SERVER IS KILLED.
#   2. A new server: the creature is there. The player gets money and items and quits; the server saves on leaving.
#   3. A third session finds the creature, the items and the money.
#
# It needs a development account in environment variables (never in a file of the repository):
#   $env:PT_LOGIN_EMAIL, $env:PT_LOGIN_PASSWORD, $env:PT_LOGIN_CHARACTER (3 to 16 letters; created if missing)
# The account's e-mail must be confirmed. Editor closed. Usage:
#   powershell -ExecutionPolicy Bypass -File Tools\test\Run-OnlineSave.ps1
param(
    [string]$Engine = "C:\Program Files\Epic Games\UE_5.8",
    [string]$Project = (Resolve-Path (Join-Path $PSScriptRoot "..\..\TamerOnline.uproject")).Path,
    [string]$Map = "/Game/TamerOnline/Maps/L_Dev",
    [int]$Port = 7797,
    [int]$WaitSeconds = 240
)
$ErrorActionPreference = "Stop"
$exe = Join-Path $Engine "Engine\Binaries\Win64\UnrealEditor.exe"
foreach ($name in "PT_LOGIN_EMAIL", "PT_LOGIN_PASSWORD", "PT_LOGIN_CHARACTER") {
    if (-not [Environment]::GetEnvironmentVariable($name)) { Write-Host "RESULT: FAILED (set `$env:$name first)"; exit 2 }
}
$who = $env:PT_LOGIN_CHARACTER
$out = Join-Path (Split-Path $Project) ("Saved\Automation\PTOnline\" + (Get-Date -Format "yyyyMMdd-HHmmss"))
New-Item -ItemType Directory -Force $out | Out-Null
$script:procs = @()
$script:failed = @()
$script:passed = 0

function Start-Game([string]$Name, [string[]]$GameArgs) {
    $log = Join-Path $out "$Name.log"
    $all = @("`"$Project`"") + $GameArgs + @("-unattended", "-nosplash", "-nullrhi", "-nosound", "-DisablePlugins=XInputDevice", "`"-abslog=$log`"")
    $p = Start-Process -FilePath $exe -ArgumentList $all -PassThru -WindowStyle Hidden
    $script:procs += $p
    return @{ Process = $p; Log = $log }
}
function Wait-Line([string]$Log, [string]$Pattern, [int]$Seconds = $WaitSeconds) {
    $until = (Get-Date).AddSeconds($Seconds)
    while ((Get-Date) -lt $until) {
        if (Test-Path $Log) {
            $hit = Select-String -Path $Log -Pattern $Pattern -ErrorAction SilentlyContinue | Select-Object -Last 1
            if ($hit) { return $hit.Line }
        }
        Start-Sleep -Milliseconds 500
    }
    return $null
}
function Check([string]$What, $Line) {
    if ($Line) { $script:passed++; Write-Host "  ok    $What" }
    else { $script:failed += $What; Write-Host "  FAIL  $What" }
}
function Stop-All { foreach ($p in $script:procs) { if (-not $p.HasExited) { try { $p.Kill() } catch {} } }; $script:procs = @() }
function Start-Server([string]$Name) {
    $s = Start-Game $Name @($Map, "-server", "-port=$Port", "-PTBackend", "-PTDevStaffRole=GOD")
    $line = Wait-Line $s.Log "Server registered in the backend as" 120
    Check "$Name registered in the backend" $line
    if (-not $line) { throw "the server did not register: see $($s.Log)" }
    return $s
}
function Start-Client([string]$Name, [string]$Cmds) {
    $a = @("-game", "-PTAutoLogin")
    if ($Cmds) { $a += "`"-PTJoinCmds=$Cmds`"" }
    return Start-Game $Name $a
}

try {
    Write-Host "Session 1: a creature, then the server is killed"
    $server = Start-Server "server1"
    $client = Start-Client "client1" "PTGiveCreature 4"
    $loaded = Wait-Line $server.Log "Character $who loaded: "
    Check "the server redeemed the ticket and loaded $who" $loaded
    $before = 0
    if ($loaded -match "(\d+) creature\(s\) in the team") { $before = [int]$Matches[1] }
    Check "the creature was saved at once (no autosave needed)" (Wait-Line $server.Log "Character $who saved \(version" 90)
    Stop-All   # the server dies without a goodbye

    Write-Host "Session 2: the creature survived; money and items, then the player quits"
    $server = Start-Server "server2"
    $client = Start-Client "client2" "PTGiveMoney 300,PTGiveItem 10 5,quit"
    $loaded = Wait-Line $server.Log "Character $who loaded: "
    $now = -1
    if ($loaded -match "(\d+) creature\(s\) in the team") { $now = [int]$Matches[1] }
    Check "the creature given before the crash is there ($before -> $now in the team)" ($now -eq ($before + 1))
    $money2 = 0
    if ($loaded -match "money (\d+)") { $money2 = [long]$Matches[1] }
    Check "the player left and the server saved it" (Wait-Line $server.Log "Character $who left \(version")
    Stop-All

    Write-Host "Session 3: everything is there"
    $server = Start-Server "server3"
    $client = Start-Client "client3" ""
    $loaded = Wait-Line $server.Log "Character $who loaded: "
    $money3 = -1; $team3 = -1; $items3 = 0
    if ($loaded -match "money (\d+)") { $money3 = [long]$Matches[1] }
    if ($loaded -match "(\d+) creature\(s\) in the team") { $team3 = [int]$Matches[1] }
    if ($loaded -match "(\d+) item stack\(s\)") { $items3 = [int]$Matches[1] }
    Check "the money came back ($money2 + 300 = $money3)" ($money3 -eq ($money2 + 300))
    Check "the items came back ($items3 stack(s))" ($items3 -ge 1)
    Check "the team is still the same ($team3)" ($team3 -eq $now)
    Check "the body has the character's name" (Wait-Line $server.Log "Join succeeded: $who" 60)

    Stop-All

    Write-Host "Session 4: the same account comes in a second time (one session per account)"
    $server = Start-Server "server4"
    $first = Start-Client "client4a" ""
    Check "the first copy is in" (Wait-Line $server.Log "Join succeeded: $who" 120)
    $second = Start-Client "client4b" "PTGiveMoney 7"
    Check "the server saves and ends the earlier session before loading the new one" (Wait-Line $server.Log "Character $who came in again" 120)
    Check "the earlier copy was told why it was sent away" (Wait-Line $first.Log "Sent away by the server: " 60)
    Check "the earlier copy left as replaced (its session row was kept for the new one)" (Wait-Line $server.Log "Character $who left \(version \d+\): replaced by its new session" 60)
    $loads = 0
    $until = (Get-Date).AddSeconds(90)
    while ((Get-Date) -lt $until -and $loads -lt 2) { $loads = @(Select-String -Path $server.Log -Pattern "Character $who loaded: ").Count; Start-Sleep -Milliseconds 500 }
    Check "the new copy loaded after that ($loads loads)" ($loads -eq 2)
    $last = (Select-String -Path $server.Log -Pattern "Character $who loaded: " | Select-Object -Last 1).Line
    $money4 = -1
    if ($last -match "money (\d+)") { $money4 = [long]$Matches[1] }
    Check "nothing was duplicated or lost in the hand-over (money $money3 -> $money4)" ($money4 -eq $money3)
    Check "the new copy plays and is saved (the staff command landed)" (Wait-Line $server.Log "Character $who saved \(version" 120)
}
finally {
    Stop-All
}
Write-Host "Logs: $out"
if ($script:failed.Count -eq 0) { Write-Host "RESULT: OK ($($script:passed) checks)"; exit 0 }
Write-Host "RESULT: FAILED ($($script:failed.Count) of $($script:passed + $script:failed.Count)): $($script:failed -join '; ')"
exit 1
