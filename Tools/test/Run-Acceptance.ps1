<#
.SYNOPSIS
    TamerOnline acceptance battery: build, unit tests, the multiplayer scenario (and, from step 2, the performance capture).
    Docs: docs/pipeline/acceptance-battery.md. Run from PowerShell with the editor CLOSED:

        powershell -ExecutionPolicy Bypass -File Tools\test\Run-Acceptance.ps1

.DESCRIPTION
    The scenario runs ScenarioRuns times (default 2) and only counts as passed when every run passes. Each run writes
    to Saved\Automation\PTTest\<timestamp>\scenario-<n>\ (server.json holds every check of every bot, plus the logs).
    The runner starts the processes itself, hidden and staggered: the server, then (once it listens) one bot at a
    time. A process that doesn't load the PTTest module in time is killed and started once more; a second hang is a
    Setup failure. It warns first if free RAM is low. Timings: DefaultGame.ini [/Script/PTTest.PTTestSettings].
    -Gauntlet launches through Gauntlet instead (RunUAT RunUnreal, node TamerOnline.Automation.M1Acceptance), falling back to
    the runner's launch. The report says which path ran.
.PARAMETER KeepRuns
    Keep the newest N runs including this run (default 5); 0 disables cleanup.
#>
[CmdletBinding()]
param(
    [string]$Milestone = "M1",
    [int]$ScenarioRuns = 2,
    [ValidateRange(0, 2147483647)][int]$KeepRuns = 5,
    [switch]$SkipBuild,
    [switch]$SkipUnit,
    [switch]$ScenarioOnly,
    # Launch the scenario with Gauntlet (RunUAT RunUnreal) instead of the runner's own staggered launch. Gauntlet
    # starts every role at once and can't restart a hung one; its failure falls back to the runner's launch.
    [switch]$Gauntlet,
    [int]$PktLag = 75,
    [int]$PktLoss = 1,
    [int]$Port = 7777,
    [int]$ScenarioTimeoutMinutes = 20,
    # Diagnostic runs only (a full acceptance run uses neither): the steps to run, by key ("PickBody+Walk+Buff"),
    # and how many bots (1..3).
    [string]$Steps = "",
    [ValidateRange(1, 3)][int]$Bots = 3,
    # The performance capture (checkpoint §2) runs after the scenario; skip it, or run only it (with the build).
    [switch]$SkipPerf,
    # Optional cache graph for machines where the default Zen service is unavailable.
    [string]$DerivedDataCache = "",
    [switch]$PerfOnly,
    # With -PerfOnly: instead of the capture, bot 1 (the client that renders) runs the opt-in step "Shots": local
    # screenshots through the game camera, in Saved\Screenshots\TamerOnline_Local (they show creatures: never committed).
    [switch]$Shots,
    # With -Shots: the window of the client that takes them, "WIDTHxHEIGHT" (2560x1080 is 21:9, 1440x1080 is 4:3,
    # 2400x1080 is 20:9). The PNGs of a size other than the default are also copied to TamerOnline_Local\<size>.
    [ValidatePattern('^\d{3,4}x\d{3,4}$')][string]$ShotSize = "1920x1080",
    # Unattended automation otherwise keeps native English; screenshots should preview the player's language.
    [ValidateSet('pt-BR', 'en')][string]$ShotCulture = 'pt-BR',
    # Re-read an existing capture (a perf-run folder) and rewrite its perf.md / perf.json; nothing is launched.
    [string]$PerfReportDir = ""
)

$ErrorActionPreference = "Stop"
# Reports use "1,500.25" whatever the Windows locale.
[System.Threading.Thread]::CurrentThread.CurrentCulture = [System.Globalization.CultureInfo]::InvariantCulture

# --- Paths ---
$ProjectDir = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
$Project = Join-Path $ProjectDir "TamerOnline.uproject"
$EngineDir = $env:UE_ENGINE_DIR
if ([string]::IsNullOrEmpty($EngineDir)) { $EngineDir = "C:\Program Files\Epic Games\UE_5.8\Engine" }
$BuildBat = Join-Path $EngineDir "Build\BatchFiles\Build.bat"
$RunUAT = Join-Path $EngineDir "Build\BatchFiles\RunUAT.bat"
$Editor = Join-Path $EngineDir "Binaries\Win64\UnrealEditor.exe"
$EditorCmd = Join-Path $EngineDir "Binaries\Win64\UnrealEditor-Cmd.exe"
$Map = "/Game/TamerOnline/Maps/L_Dev"

$RunId = Get-Date -Format "yyyyMMdd-HHmmss"
function Remove-OldAcceptanceRuns([string]$Root, [int]$KeepRuns) {
    # Only direct timestamp directories below Saved are eligible; links are never traversed.
    if ($KeepRuns -lt 0) { throw "KeepRuns must be nonnegative" }
    $savedPath = [IO.Path]::GetFullPath((Join-Path $ProjectDir 'Saved')).TrimEnd('\')
    $rootPath = [IO.Path]::GetFullPath($Root).TrimEnd('\')
    if (-not $rootPath.StartsWith($savedPath + '\', [StringComparison]::OrdinalIgnoreCase)) {
        throw "Cleanup root must be below $savedPath"
    }
    $removed = 0
    if ($KeepRuns -gt 0 -and (Test-Path -LiteralPath $rootPath)) {
        $ancestor = Get-Item -LiteralPath $rootPath -Force
        while ($ancestor -and $ancestor.FullName.Length -ge $savedPath.Length) {
            if ($ancestor.Attributes -band [IO.FileAttributes]::ReparsePoint) { throw "Cleanup cannot traverse links" }
            $ancestor = $ancestor.Parent
        }
        $runs = @(Get-ChildItem -LiteralPath $rootPath -Directory -Force | Where-Object {
            $stamp = [datetime]::MinValue
            $_.Name -cmatch '^\d{8}-\d{6}$' -and
            [datetime]::TryParseExact($_.Name, 'yyyyMMdd-HHmmss', [Globalization.CultureInfo]::InvariantCulture,
                [Globalization.DateTimeStyles]::None, [ref]$stamp) -and
            -not ($_.Attributes -band [IO.FileAttributes]::ReparsePoint)
        } | Sort-Object Name -Descending)
        foreach ($run in ($runs | Select-Object -Skip ($KeepRuns - 1))) {
            $target = [IO.Path]::GetFullPath($run.FullName)
            if ([IO.Path]::GetDirectoryName($target) -ne $rootPath) { throw "Unsafe cleanup target: $target" }
            $links = @(Get-ChildItem -LiteralPath $target -Recurse -Force | Where-Object {
                $_.Attributes -band [IO.FileAttributes]::ReparsePoint
            })
            if ($links.Count -gt 0) { throw "Run contains links; refusing cleanup: $target" }
            Remove-Item -LiteralPath $target -Recurse -Force
            $removed++
        }
    }
    Write-Host "Acceptance cleanup: removed $removed old run folder(s)."
}
Remove-OldAcceptanceRuns -Root (Join-Path $ProjectDir 'Saved\Automation\PTTest') -KeepRuns $KeepRuns
$RunDir = Join-Path $ProjectDir "Saved\Automation\PTTest\$RunId"
New-Item -ItemType Directory -Force $RunDir | Out-Null

$cacheArgs = @()
if ($DerivedDataCache) { $cacheArgs = @("-DDC=$DerivedDataCache") }

$Summary = New-Object System.Collections.Generic.List[object]
$Warnings = New-Object System.Collections.Generic.List[string]
function Add-Result([string]$Stage, [bool]$Passed, [string]$Detail) {
    $Summary.Add([pscustomobject]@{ Stage = $Stage; Result = $(if ($Passed) { "PASS" } else { "FAIL" }); Detail = $Detail })
    $color = "Green"; if (-not $Passed) { $color = "Red" }
    Write-Host ("[{0}] {1}: {2}" -f $(if ($Passed) { "PASS" } else { "FAIL" }), $Stage, $Detail) -ForegroundColor $color
}

function Write-Stage([string]$Text) { Write-Host ""; Write-Host "=== $Text ===" -ForegroundColor Cyan }

# --- 0. The editor must be closed (header changes need a full build; Live Coding blocks it) ---
$running = Get-Process -Name "UnrealEditor", "UnrealEditor-Cmd" -ErrorAction SilentlyContinue
if ($running) {
    Write-Host "The Unreal Editor is running (PID $($running.Id -join ', ')). Close it and run again." -ForegroundColor Red
    exit 2
}

# --- 0b. Local placeholder art is never tracked (M2 S3, docs/pipeline/external-art.md) ---
$trackedPlaceholders = @(& git -C $ProjectDir ls-files -- "Content/_LocalPlaceholder" "docs/TamerOnline_Externos")
if ($LASTEXITCODE -ne 0 -or $trackedPlaceholders.Count -gt 0) {
    Add-Result "Setup: placeholder art untracked" $false ("git tracks {0} placeholder file(s), e.g. {1}; remove them from the index (git rm --cached), never commit them" -f $trackedPlaceholders.Count, ($trackedPlaceholders | Select-Object -First 1))
    $Summary | Format-Table -AutoSize
    exit 1
}

# --- 1. Build ---
if (-not $SkipBuild -and -not $PerfReportDir) {
    Write-Stage "Build TamerOnlineEditor"
    & $BuildBat TamerOnlineEditor Win64 Development "-Project=$Project" -WaitMutex 2>&1 | Tee-Object -FilePath (Join-Path $RunDir "build.log") | Out-Null
    $ok = ($LASTEXITCODE -eq 0)
    # Any compiler warning/error: only our modules compile here, and an engine-header warning (e.g. a deprecation)
    # is reported at the engine path even when our code instantiated it.
    # Not $warnings: PowerShell names ignore case, and that would replace the run's $Warnings list with a fixed array.
    $buildIssues = @(Select-String -Path (Join-Path $RunDir "build.log") -Pattern ": (warning|error) [A-Z]+\d+" -ErrorAction SilentlyContinue)
    Add-Result "Build" ($ok -and $buildIssues.Count -eq 0) ("exit $LASTEXITCODE, {0} warnings/errors in our code (build.log)" -f $buildIssues.Count)
    if (-not $ok) { $Summary | Format-Table -AutoSize; exit 1 }
}

# --- 2. Unit tests (PT.*) ---
if (-not $SkipUnit -and -not $ScenarioOnly -and -not $PerfOnly -and -not $PerfReportDir) {
    Write-Stage "Automation tests StartsWith:PT."
    $unitDir = Join-Path $RunDir "unit"
    New-Item -ItemType Directory -Force $unitDir | Out-Null
    & $EditorCmd $Project "-ExecCmds=Automation RunTests StartsWith:PT." -unattended -nullrhi -nosplash "-testexit=Automation Test Queue Empty" "-ReportExportPath=$unitDir" "-abslog=$unitDir\unit.log" @cacheArgs 2>&1 | Out-Null
    $unitExit = $LASTEXITCODE
    $unitStarted = @(Select-String -Path "$unitDir\unit.log" -SimpleMatch 'Test Started.' -ErrorAction SilentlyContinue).Count
    $unitSucceeded = @(Select-String -Path "$unitDir\unit.log" -SimpleMatch 'Result={Success}' -ErrorAction SilentlyContinue).Count
    $index = Join-Path $unitDir "index.json"
    if (Test-Path $index) {
        $report = Get-Content $index -Raw -Encoding UTF8 | ConvertFrom-Json
        $unitPassed = $report.succeeded + $report.succeededWithWarnings
        $failedNames = @($report.tests | Where-Object { $_.state -ne "Success" } | ForEach-Object { $_.fullTestPath })
        Add-Result "Unit tests" ($unitExit -eq 0 -and $report.failed -eq 0 -and $unitPassed -gt 0 -and $unitStarted -eq $unitSucceeded -and $unitSucceeded -eq $unitPassed) ("{0} passed, {1} failed; {2} started / {3} successful in log; exit {4} {5}" -f $unitPassed, $report.failed, $unitStarted, $unitSucceeded, $unitExit, ($failedNames -join ", "))
    }
    else {
        Add-Result "Unit tests" $false "no report (see unit\unit.log)"
    }
}

# --- 3. Scenario ---
function Read-ScenarioResult([string]$Dir) {
    $file = Join-Path $Dir "server.json"
    if (-not (Test-Path $file)) { return $null }
    return Get-Content $file -Raw -Encoding UTF8 | ConvertFrom-Json
}

function Invoke-ScenarioGauntlet([string]$Dir) {
    # -ScriptsForProject: the project is outside the engine tree, so UAT only compiles Build/Scripts/*.Automation.csproj
    # when told which project to search (AutomationTool Program.cs).
    $uatArgs = @("-ScriptsForProject=$Project", "RunUnreal", "-project=$Project", "-build=Editor", "-platform=Win64",
        "-test=TamerOnline.Automation.M1Acceptance", "-PTTestOut=$Dir", "-PktLag=$PktLag", "-PktLoss=$PktLoss",
        "-ServerPort=$Port", "-PTBots=$Bots", "-logdir=$Dir\gauntlet", "-unattended",
        # Gauntlet's default temp dir is <cwd>\GauntletTemp, i.e. inside the engine install (UAT runs from there). Each
        # role gets -userdir under it and can't write its log there, so the server never finished starting.
        "-TempDir=$ProjectDir\Saved\Automation\GauntletTemp")
    if ($Steps) { $uatArgs += "-PTSteps=$Steps" }
    & $RunUAT @uatArgs 2>&1 | Tee-Object -FilePath (Join-Path $Dir "uat.log") | Out-Null
    return $LASTEXITCODE
}

function Wait-LogLine([string]$Path, [string]$Pattern, [int]$TimeoutSeconds, $Process) {
    $deadline = (Get-Date).AddSeconds($TimeoutSeconds)
    while ((Get-Date) -lt $deadline) {
        if ($Process.HasExited) { return $false }
        if ((Test-Path $Path) -and (Select-String -Path $Path -Pattern $Pattern -Quiet -ErrorAction SilentlyContinue)) { return $true }
        Start-Sleep -Seconds 1
    }
    return $false
}

# A number from DefaultGame.ini [/Script/PTTest.PTTestSettings] (the same settings the scenario reads).
function Get-TestSetting([string]$Key, [double]$Default) {
    $inSection = $false
    foreach ($line in Get-Content (Join-Path $ProjectDir "Config\DefaultGame.ini")) {
        if ($line -match '^\[(.+)\]\s*$') { $inSection = ($Matches[1] -eq "/Script/PTTest.PTTestSettings"); continue }
        if ($inSection -and $line -match "^$Key=(.+)$") { return [double]$Matches[1] }
    }
    return $Default
}

$LaunchStaggerSeconds = Get-TestSetting "LaunchStaggerSeconds" 5
$StartupHangSeconds = [int](Get-TestSetting "StartupHangSeconds" 120)
$ServerReadySeconds = [int](Get-TestSetting "ServerReadySeconds" 300)
$MinFreeRamGB = Get-TestSetting "MinFreeRamGB" 12

# Uncooked editors starting together, or short of memory, can hang during engine start-up (before our code runs).
function Test-FreeRam {
    try { $os = Get-CimInstance Win32_OperatingSystem -ErrorAction Stop }
    catch {
        Write-Host "WARNING: free RAM diagnostic unavailable: $($_.Exception.Message)" -ForegroundColor Yellow
        return
    }
    $freeGB = $os.FreePhysicalMemory / 1MB
    if ($freeGB -lt $MinFreeRamGB) {
        $text = "Only {0:N1} GB of RAM free (MinFreeRamGB {1}): close games or other heavy apps, or engine start-up may hang" -f $freeGB, $MinFreeRamGB
        Write-Host "WARNING: $text" -ForegroundColor Yellow
        $Warnings.Add($text)
    }
}

# Starts one engine process (hidden) and waits until it has loaded the PTTest module. A process that hangs before that
# is killed (only that PID) and started once more. Returns @{ Process; Log }, or $null if both tries hung.
function Start-Role([string]$Name, [string[]]$RoleArgs, [string]$Dir, [string]$WindowStyle = "Hidden") {
    for ($try = 1; $try -le 2; $try++) {
        $log = Join-Path $Dir $(if ($try -eq 1) { "$Name.log" } else { "$Name.retry.log" })
        $process = Start-Process -FilePath $Editor -ArgumentList ($RoleArgs + "`"-abslog=$log`"") -PassThru -WindowStyle $WindowStyle
        $script:Started += $process
        if (Wait-LogLine $log "PTTest module started" $StartupHangSeconds $process) {
            return @{ Process = $process; Log = $log }
        }
        $why = if ($process.HasExited) { "exited (code $($process.ExitCode))" } else { "PTTest not loaded after $StartupHangSeconds s" }
        Write-Host "$Name, try ${try}: $why; stopping PID $($process.Id)" -ForegroundColor Yellow
        Stop-Process -Id $process.Id -Force -Confirm:$false -ErrorAction SilentlyContinue
    }
    return $null
}

# Returns $null, or what went wrong before the scenario could start (a Setup failure).
# -Perf: the performance capture. Bot 1 renders in a visible window (the measured client); server and bot 1 write
# Insights traces into <Dir>\perf.
function Invoke-ScenarioDirect([string]$Dir, [string]$StepList = $Steps, [switch]$Perf) {
    $script:Started = @()
    $common = @("-unattended", "-nosplash", "-PTBots=$Bots") + $cacheArgs
    if ($StepList) { $common += "-PTSteps=$StepList" }
    $setup = $null
    $perfDir = Join-Path $Dir "perf"
    if ($Perf) { New-Item -ItemType Directory -Force $perfDir | Out-Null }

    $serverArgs = @("`"$Project`"", $Map, "-server", "-port=$Port", "-gauntlet=PTM1ServerController", "-PTDevStaffRole=GOD",
        "`"-PTTestOut=$Dir`"") + $common
    if ($Perf) { $serverArgs += @("-trace=default,net", "-NetTrace=1", "`"-tracefile=$perfDir\server.utrace`"") }
    $server = Start-Role "server" $serverArgs $Dir
    if (-not $server) {
        $setup = "the server hung twice before loading PTTest"
    }
    elseif (-not (Wait-LogLine $server.Log "PTTEST SERVER READY" $ServerReadySeconds $server.Process)) {
        $setup = "the server loaded PTTest but wasn't listening after $ServerReadySeconds s ($(Split-Path $server.Log -Leaf))"
    }
    else {
        # One bot at a time, each only after the previous one is up.
        foreach ($bot in 1..$Bots) {
            Start-Sleep -Seconds $LaunchStaggerSeconds
            $measured = $Perf -and $bot -eq 1
            # The measured client renders (1920x1080, VSync off, its own trace); every other bot is headless.
            $render = if ($measured) {
                @("-windowed", "-ResX=$($ShotSize.Split('x')[0])", "-ResY=$($ShotSize.Split('x')[1])", "`"-ExecCmds=r.VSync 0`"", "-trace=default,counters", "`"-tracefile=$perfDir\client.utrace`"")
            } else { @("-nullrhi") }
            $botArgs = @("`"$Project`"", "127.0.0.1:$Port", "-game") + $render + @("-nosound", "-DisablePlugins=XInputDevice", "-gauntlet=PTM1ClientController",
                "-PTBot=$bot", "-PTServer=127.0.0.1:$Port",
                "-PktLag=$PktLag", "-PktIncomingLagMin=$PktLag", "-PktIncomingLagMax=$PktLag", "-PktLoss=$PktLoss", "-PktIncomingLoss=$PktLoss",
                "`"-PTTestOut=$Dir`"") + $common
            if ($Shots) { $botArgs += "-PTCulture=$ShotCulture" }
            if (-not (Start-Role "bot$bot" $botArgs $Dir $(if ($measured) { "Normal" } else { "Hidden" }))) {
                $setup = "bot $bot hung twice before loading PTTest"
                break
            }
        }
    }

    if ($setup) {
        Write-Host "Setup failed: $setup. Stopping the processes this run started." -ForegroundColor Red
    }
    else {
        $deadline = (Get-Date).AddMinutes($ScenarioTimeoutMinutes)
        while ((Get-Date) -lt $deadline -and @($script:Started | Where-Object { -not $_.HasExited }).Count -gt 0) { Start-Sleep -Seconds 2 }
    }
    $left = @($script:Started | Where-Object { -not $_.HasExited })
    if ($left.Count -gt 0) {
        if (-not $setup) { Write-Host "Timed out after $ScenarioTimeoutMinutes min; stopping $($left.Count) processes" -ForegroundColor Red }
        $left | ForEach-Object { Stop-Process -Id $_.Id -Force -Confirm:$false -ErrorAction SilentlyContinue }
    }
    return $setup
}

$scenarioRunsPassed = 0
$scenarioRunsToDo = if ($PerfOnly -or $PerfReportDir) { 0 } else { $ScenarioRuns }
for ($run = 1; $run -le $scenarioRunsToDo; $run++) {
    Write-Stage "Scenario run $run of $ScenarioRuns ($Milestone, lag $PktLag ms each way, loss $PktLoss %)"
    $dir = Join-Path $RunDir "scenario-$run"
    New-Item -ItemType Directory -Force $dir | Out-Null
    Test-FreeRam
    $path = "runner"
    $setup = $null
    if ($Gauntlet) {
        $path = "gauntlet"
        $code = Invoke-ScenarioGauntlet $dir
        if ($null -eq (Read-ScenarioResult $dir)) {
            Write-Host "Gauntlet produced no result (exit $code; see uat.log). Falling back to the runner's launch." -ForegroundColor Yellow
            $path = "runner (Gauntlet exit $code)"
            $setup = Invoke-ScenarioDirect $dir
        }
    }
    else {
        $setup = Invoke-ScenarioDirect $dir
    }
    if ($setup) {
        Add-Result "Scenario run $run" $false "Setup: $setup ($path); see the logs in scenario-$run"
        continue
    }
    $result = Read-ScenarioResult $dir
    if ($null -eq $result) {
        Add-Result "Scenario run $run" $false "no server.json ($path); see the logs in scenario-$run"
        continue
    }
    $failed = @($result.results | Where-Object { -not $_.passed })
    $passed = ($result.failed -eq 0 -and $result.checks -gt 0)
    if ($passed) { $scenarioRunsPassed++ }
    Add-Result "Scenario run $run" $passed ("{0} checks, {1} failed, {2} s, via {3}" -f $result.checks, $result.failed, $result.extra.duration_s, $path)
    foreach ($tick in @($result.extra.PSObject.Properties | Where-Object { $_.Name -like "server_tick_*" })) {
        Write-Host ("    {0}: {1}" -f $tick.Name, $tick.Value)
    }
    foreach ($f in $failed) {
        Write-Host ("    FAIL  step={0} bot={1}  {2}: expected {3}, actual {4}" -f $f.step, $f.bot, $f.check, $f.expected, $f.actual) -ForegroundColor Red
    }
}
if (-not $PerfOnly -and -not $PerfReportDir) { Add-Result "Scenario ($ScenarioRuns consecutive runs)" ($scenarioRunsPassed -eq $ScenarioRuns) ("{0}/{1} runs passed" -f $scenarioRunsPassed, $ScenarioRuns) }

# --- 4. Performance capture (checkpoint §2) ---
# One UE CSV (perf-low.csv / perf-epic.csv): per-frame rows. The first column is EVENTS (mostly empty). Stats that
# appear during the capture add columns at the end, so rows grow; the complete header is the line before the
# "[HasHeaderRowAtEnd]" metadata (the first line is only the header so far). A frame row is one long enough for the
# asked columns whose FrameTime is a number. Returns @{ <column> = double[] } for the asked columns that exist.
function Read-PerfCsv([string]$Path, [string[]]$Columns) {
    $lines = [System.IO.File]::ReadAllLines($Path)
    $headerLine = $lines[0]
    for ($row = $lines.Count - 1; $row -gt 0; $row--) {
        if ($lines[$row].StartsWith("[HasHeaderRowAtEnd]")) { $headerLine = $lines[$row - 1]; break }
    }
    $header = $headerLine.Split(",")
    $frameIndex = [array]::IndexOf($header, "FrameTime")
    $index = @{}
    foreach ($c in $Columns) { $i = [array]::IndexOf($header, $c); if ($i -ge 0) { $index[$c] = $i } }
    $values = @{}
    foreach ($c in $index.Keys) { $values[$c] = New-Object System.Collections.Generic.List[double] }
    if ($frameIndex -lt 0) { return $values }
    $needed = (@($index.Values) + $frameIndex | Measure-Object -Maximum).Maximum + 1
    $number = 0.0
    for ($row = 1; $row -lt $lines.Count; $row++) {
        $fields = $lines[$row].Split(",")
        if ($fields.Count -lt $needed -or -not [double]::TryParse($fields[$frameIndex], [Globalization.NumberStyles]::Float, [Globalization.CultureInfo]::InvariantCulture, [ref]$number)) { continue }
        foreach ($c in $index.Keys) {
            if ([double]::TryParse($fields[$index[$c]], [Globalization.NumberStyles]::Float, [Globalization.CultureInfo]::InvariantCulture, [ref]$number)) { $values[$c].Add($number) }
        }
    }
    return $values
}

function Get-Stat([System.Collections.Generic.List[double]]$Values, [string]$Kind) {
    if ($null -eq $Values -or $Values.Count -eq 0) { return $null }
    $sorted = $Values.ToArray(); [array]::Sort($sorted)
    switch ($Kind) {
        "avg" { return ($sorted | Measure-Object -Average).Average }
        "max" { return $sorted[-1] }
        "p95" { return $sorted[[math]::Max(0, [math]::Ceiling(0.95 * $sorted.Count) - 1)] }
    }
}

function Invoke-PerfReport([string]$Dir, [int]$FailedChecks = 0) {
    $perfDir = Join-Path $Dir "perf"
    $problems = New-Object System.Collections.Generic.List[string]
    if ($FailedChecks -gt 0) { $problems.Add("$FailedChecks failed checks in the perf run (server.json)") }
    $columns = @("FrameTime", "GameThreadTime", "RenderThreadTime", "GPUTime", "RHI/DrawCalls", "RHI/PrimitivesDrawn", "PhysicalUsedMB")
    $presets = [ordered]@{ Low = "perf-low.csv"; Epic = "perf-epic.csv" }
    $data = @{}
    foreach ($p in $presets.Keys) {
        $path = Join-Path $perfDir $presets[$p]
        if (-not (Test-Path $path)) { $problems.Add("$($presets[$p]) missing"); continue }
        $data[$p] = Read-PerfCsv $path $columns
        foreach ($c in $columns) { if (-not $data[$p].ContainsKey($c) -or $data[$p][$c].Count -eq 0) { $problems.Add("$($presets[$p]): no $c column") } }
    }

    # Network: the server's per-bot numbers over each capture window; the worst bot and window is the row.
    $server = Read-ScenarioResult $Dir
    $downAvg = 0; $downMax = 0; $upAvg = 0; $netSamples = 0
    # The fight window (step PerfCombat) is reported apart: the band per player in combat.
    $fightDownAvg = 0; $fightDownMax = 0; $fightUpAvg = 0; $fightSamples = 0
    if ($server) {
        foreach ($prop in $server.extra.PSObject.Properties) {
            if ($prop.Name -match '^net_PerfCombat_bot\d+_(down_avg|down_max|up_avg)$') {
                $v = [double]$prop.Value; $fightSamples++
                switch ($Matches[1]) { "down_avg" { $fightDownAvg = [math]::Max($fightDownAvg, $v) } "down_max" { $fightDownMax = [math]::Max($fightDownMax, $v) } "up_avg" { $fightUpAvg = [math]::Max($fightUpAvg, $v) } }
            }
            elseif ($prop.Name -match '^net_Perf\w+_bot\d+_(down_avg|down_max|up_avg)$') {
                $v = [double]$prop.Value; $netSamples++
                switch ($Matches[1]) { "down_avg" { $downAvg = [math]::Max($downAvg, $v) } "down_max" { $downMax = [math]::Max($downMax, $v) } "up_avg" { $upAvg = [math]::Max($upAvg, $v) } }
            }
        }
    }
    $fight = $null
    $fightPath = Join-Path $perfDir "perf-combat.csv"
    if (Test-Path $fightPath) { $fight = Read-PerfCsv $fightPath $columns }
    if ($netSamples -eq 0) { $problems.Add("no network numbers in server.json") }

    # The memreport bot 1 wrote (this project's Saved, newest since the capture started), copied next to the CSVs; a
    # report re-read (-PerfReportDir) finds the copy.
    $memLine = ""
    $report = Get-ChildItem $perfDir -Filter "*.memreport" -ErrorAction SilentlyContinue | Select-Object -First 1
    if (-not $report -and $script:PerfStartTime) {
        $report = Get-ChildItem (Join-Path $ProjectDir "Saved\Profiling\MemReports") -Recurse -Filter "*.memreport" -ErrorAction SilentlyContinue |
            Where-Object { $_.LastWriteTime -gt $script:PerfStartTime } | Sort-Object LastWriteTime | Select-Object -Last 1
        if ($report) { Copy-Item $report.FullName $perfDir }
    }
    if ($report) {
        $hit = Select-String -Path $report.FullName -Pattern "Process Physical Memory:.*" | Select-Object -First 1
        if ($hit) { $memLine = $hit.Matches[0].Value }
    }
    else { $problems.Add("no memreport") }

    try {
        $cpu = (Get-CimInstance Win32_Processor -ErrorAction Stop | Select-Object -First 1).Name.Trim()
        $gpu = (Get-CimInstance Win32_VideoController -ErrorAction Stop | ForEach-Object { $_.Name }) -join " + "
        $ram = "{0:N0} GB" -f ((Get-CimInstance Win32_ComputerSystem -ErrorAction Stop).TotalPhysicalMemory / 1GB)
    }
    catch {
        $cpu = $gpu = $ram = "unavailable (CIM access denied)"
        Write-Host "WARNING: hardware description unavailable: $($_.Exception.Message)" -ForegroundColor Yellow
    }

    # Budgets from PTTestSettings (kept in sync with docs/budgets.md). Over budget is reported, never a failure.
    $budget = @{
        Frame = Get-TestSetting "BudgetFrameMs" 16.6; Game = Get-TestSetting "BudgetGameThreadMs" 5; Render = Get-TestSetting "BudgetRenderThreadMs" 10
        Gpu = Get-TestSetting "BudgetGpuMs" 10; Draws = Get-TestSetting "BudgetDrawCalls" 1500; Tris = Get-TestSetting "BudgetTriangles" 2000000
        Net = Get-TestSetting "BudgetNetDownBytesPerSec" 10240
    }
    $rows = New-Object System.Collections.Generic.List[object]
    # What was actually read: a short capture means the parse (or the capture) lost frames.
    $perfSeconds = Get-TestSetting "PerfSeconds" 60
    $cells = @{}
    foreach ($p in $presets.Keys) {
        $frames = if ($data[$p] -and $data[$p]["FrameTime"]) { $data[$p]["FrameTime"] } else { $null }
        $seconds = if ($frames) { ($frames | Measure-Object -Sum).Sum / 1000 } else { 0 }
        $cells[$p] = "{0:N0} frames, {1:N1} s" -f $(if ($frames) { $frames.Count } else { 0 }), $seconds
        if ($data[$p] -and $seconds -lt 0.9 * $perfSeconds) { $problems.Add(("{0}: only {1:N1} s of frames read (PerfSeconds {2})" -f $presets[$p], $seconds, $perfSeconds)) }
    }
    $rows.Add([pscustomobject]@{ Number = "Captured"; Low = $cells.Low; Epic = $cells.Epic; Budget = ("{0} s each" -f $perfSeconds); Verdict = "" })
    function Add-TimeRow([string]$Name, [string]$Column, [double]$Limit) {
        $cells = @{}; $verdicts = @()
        foreach ($p in $presets.Keys) {
            $v = if ($data[$p]) { $data[$p][$Column] } else { $null }
            $avg = Get-Stat $v "avg"; $p95 = Get-Stat $v "p95"
            $cells[$p] = if ($null -ne $avg) { "{0:N2} / {1:N2}" -f $avg, $p95 } else { "n/a" }
            if ($null -ne $p95) { $verdicts += "{0} {1}" -f $p, $(if ($p95 -le $Limit) { "ok" } else { "OVER" }) }
        }
        $rows.Add([pscustomobject]@{ Number = $Name; Low = $cells.Low; Epic = $cells.Epic; Budget = ("{0} ms (p95)" -f $Limit); Verdict = ($verdicts -join ", ") })
    }
    Add-TimeRow "Frame time avg / p95 (ms)" "FrameTime" $budget.Frame
    Add-TimeRow "Game thread avg / p95 (ms)" "GameThreadTime" $budget.Game
    Add-TimeRow "Render thread avg / p95 (ms)" "RenderThreadTime" $budget.Render
    Add-TimeRow "GPU avg / p95 (ms)" "GPUTime" $budget.Gpu
    $cells = @{}; $verdicts = @()
    foreach ($p in $presets.Keys) {
        $d = if ($data[$p]) { $data[$p]["RHI/DrawCalls"] } else { $null }
        $avg = Get-Stat $d "avg"; $max = Get-Stat $d "max"
        $cells[$p] = if ($null -ne $avg) { "{0:N0} / {1:N0}" -f $avg, $max } else { "n/a" }
        if ($null -ne $avg) { $verdicts += "{0} {1}" -f $p, $(if ($avg -le $budget.Draws) { "ok" } else { "OVER" }) }
    }
    $rows.Add([pscustomobject]@{ Number = "Draw calls avg / max"; Low = $cells.Low; Epic = $cells.Epic; Budget = ("~{0:N0}" -f $budget.Draws); Verdict = ($verdicts -join ", ") })
    $cells = @{}; $verdicts = @()
    foreach ($p in $presets.Keys) {
        $avg = Get-Stat $(if ($data[$p]) { $data[$p]["RHI/PrimitivesDrawn"] } else { $null }) "avg"
        $cells[$p] = if ($null -ne $avg) { "{0:N0}" -f $avg } else { "n/a" }
        if ($null -ne $avg) { $verdicts += "{0} {1}" -f $p, $(if ($avg -le $budget.Tris) { "ok" } else { "OVER" }) }
    }
    $rows.Add([pscustomobject]@{ Number = "Triangles avg"; Low = $cells.Low; Epic = $cells.Epic; Budget = ("~{0:N0}" -f $budget.Tris); Verdict = ($verdicts -join ", ") })
    $cells = @{}
    foreach ($p in $presets.Keys) {
        $max = Get-Stat $(if ($data[$p]) { $data[$p]["PhysicalUsedMB"] } else { $null }) "max"
        $cells[$p] = if ($null -ne $max) { "{0:N0} MB" -f $max } else { "n/a" }
    }
    $rows.Add([pscustomobject]@{ Number = "Memory (process peak)"; Low = $cells.Low; Epic = $cells.Epic; Budget = "8 GB machine"; Verdict = $memLine })
    $rows.Add([pscustomobject]@{ Number = "Net down per client avg / max (B/s)"; Low = ("{0:N0} / {1:N0}" -f $downAvg, $downMax); Epic = "(same run)"; Budget = ("<= {0:N0}" -f $budget.Net); Verdict = $(if ($downAvg -le $budget.Net) { "ok" } else { "OVER" }) })
    $rows.Add([pscustomobject]@{ Number = "Net up per client avg (B/s)"; Low = ("{0:N0}" -f $upAvg); Epic = "(same run)"; Budget = "-"; Verdict = "" })

    $machine = "$cpu; $gpu; $ram RAM"
    $md = New-Object System.Text.StringBuilder
    [void]$md.AppendLine("# Performance capture $RunId")
    [void]$md.AppendLine("")
    [void]$md.AppendLine("Machine: $machine. Build: uncooked -game, Development editor binaries, 1920x1080, VSync off.")
    [void]$md.AppendLine("Measured client: bot 1, rendering, with the server and 2 headless bots on the same machine (their CPU load is in")
    [void]$md.AppendLine("the numbers). Network under $PktLag ms each way, $PktLoss% loss; the worst bot and window.")
    [void]$md.AppendLine("")
    [void]$md.AppendLine("| Number | Low (sg $(Get-TestSetting 'PerfLowLevel' 0)) | Epic (sg $(Get-TestSetting 'PerfEpicLevel' 3)) | Budget (PC) | Verdict |")
    [void]$md.AppendLine("|---|---|---|---|---|")
    foreach ($r in $rows) { [void]$md.AppendLine("| $($r.Number) | $($r.Low) | $($r.Epic) | $($r.Budget) | $($r.Verdict) |") }
    [void]$md.AppendLine("")
    if ($fight -and $fightSamples -gt 0) {
        $fightFrame = $fight["FrameTime"]; $fightGame = $fight["GameThreadTime"]
        [void]$md.AppendLine("## In combat (step PerfCombat, Epic preset)")
        [void]$md.AppendLine("Three trainers, each with its partner out, fighting two wild creatures each, moves commanded every 1.25 s.")
        [void]$md.AppendLine("")
        [void]$md.AppendLine("| Number | In combat | Budget (PC) | Verdict |")
        [void]$md.AppendLine("|---|---|---|---|")
        [void]$md.AppendLine(("| Frame time avg / p95 (ms) | {0:N2} / {1:N2} | {2} ms (p95) | {3} |" -f (Get-Stat $fightFrame "avg"), (Get-Stat $fightFrame "p95"), $budget.Frame, $(if ((Get-Stat $fightFrame "p95") -le $budget.Frame) { "ok" } else { "OVER" })))
        [void]$md.AppendLine(("| Game thread avg / p95 (ms) | {0:N2} / {1:N2} | {2} ms (p95) | {3} |" -f (Get-Stat $fightGame "avg"), (Get-Stat $fightGame "p95"), $budget.Game, $(if ((Get-Stat $fightGame "p95") -le $budget.Game) { "ok" } else { "OVER" })))
        [void]$md.AppendLine(("| Net down per client avg / max (B/s) | {0:N0} / {1:N0} | <= {2:N0} | {3} |" -f $fightDownAvg, $fightDownMax, $budget.Net, $(if ($fightDownAvg -le $budget.Net) { "ok" } else { "OVER" })))
        [void]$md.AppendLine(("| Net up per client avg (B/s) | {0:N0} | - | |" -f $fightUpAvg))
        [void]$md.AppendLine("")
        Write-Host ("    In combat: frame {0:N2} / {1:N2} ms, net down {2:N0} / {3:N0} B/s per client, up {4:N0} B/s" -f (Get-Stat $fightFrame "avg"), (Get-Stat $fightFrame "p95"), $fightDownAvg, $fightDownMax, $fightUpAvg)
    }
    else { $problems.Add("no combat window (perf-combat.csv or its network numbers missing)") }
    [void]$md.AppendLine("Files: perf-low.csv, perf-epic.csv, perf-combat.csv, server.utrace (Networking Insights), client.utrace, the memreport.")
    $md.ToString() | Out-File -FilePath (Join-Path $perfDir "perf.md") -Encoding utf8
    [pscustomobject]@{ machine = $machine; rows = $rows; problems = $problems } | ConvertTo-Json -Depth 4 | Out-File -FilePath (Join-Path $perfDir "perf.json") -Encoding utf8

    $rows | Format-Table -AutoSize | Out-String -Width 220 | Write-Host
    foreach ($p in $problems) { Write-Host "    PROBLEM: $p" -ForegroundColor Red }
    $over = @($rows | Where-Object { $_.Verdict -match "OVER" }).Count
    Add-Result "Performance capture" ($problems.Count -eq 0) ("{0} rows over budget (reported, not failed); perf\perf.md" -f $over)
}

if ($PerfReportDir) {
    Write-Stage "Performance report from $PerfReportDir"
    $result = Read-ScenarioResult $PerfReportDir
    Invoke-PerfReport $PerfReportDir $(if ($result) { [int]$result.failed } else { 0 })
}
elseif (-not $SkipPerf -and -not $Steps) {
    Write-Stage "Performance capture (bot 1 renders: a window opens; leave the PC alone for ~4 min)"
    Test-FreeRam
    $dir = Join-Path $RunDir "perf-run"
    New-Item -ItemType Directory -Force $dir | Out-Null
    $script:PerfStartTime = Get-Date
    $setup = Invoke-ScenarioDirect $dir $(if ($Shots) { "PickBody+Shots" } else { "PickBody+PerfLow+PerfEpic+PerfCombat+MemReport" }) -Perf
    if ($setup) {
        Add-Result "Performance capture" $false "Setup: $setup; see the logs in perf-run"
    }
    else {
        $result = Read-ScenarioResult $dir
        if ($result -and $result.failed -gt 0) {
            foreach ($f in @($result.results | Where-Object { -not $_.passed })) {
                Write-Host ("    FAIL  step={0} bot={1}  {2}: expected {3}, actual {4}" -f $f.step, $f.bot, $f.check, $f.expected, $f.actual) -ForegroundColor Red
            }
        }
        if ($Shots) {
            $shotDir = Join-Path $ProjectDir "Saved\Screenshots\TamerOnline_Local"
            if ($ShotSize -ne "1920x1080" -and (Test-Path $shotDir)) {
                $sized = Join-Path $shotDir $ShotSize
                New-Item -ItemType Directory -Force $sized | Out-Null
                Get-ChildItem $shotDir -Filter *.png -File | Where-Object { $_.LastWriteTime -ge $script:PerfStartTime } | Copy-Item -Destination $sized -Force
            }
            Add-Result "Local screenshots" ($result -and $result.failed -eq 0) "Saved\Screenshots\TamerOnline_Local ($ShotSize)"
        }
        else { Invoke-PerfReport $dir $(if ($result) { [int]$result.failed } else { 0 }) }
    }
}

# --- Summary ---
Write-Stage "Summary ($RunDir)"
$Summary | Format-Table -AutoSize | Out-String | Write-Host
foreach ($w in $Warnings) { Write-Host "WARNING: $w" -ForegroundColor Yellow }
[pscustomobject]@{ stages = $Summary; warnings = $Warnings } | ConvertTo-Json -Depth 4 | Out-File -FilePath (Join-Path $RunDir "summary.json") -Encoding utf8
$allPassed = @($Summary | Where-Object { $_.Result -ne "PASS" }).Count -eq 0
if ($allPassed) { Write-Host "ACCEPTANCE: PASS" -ForegroundColor Green; exit 0 }
Write-Host "ACCEPTANCE: FAIL" -ForegroundColor Red
exit 1
