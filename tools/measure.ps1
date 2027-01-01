# Compares this app with the Python one on the same PC and writes every reading in bench/results.csv.
# tools/results_table.py turns that file into the tables of both READMEs.
# Needs ViGEmBus and no controller connected.
# Both run with their own empty user folder, so no profile or setting of this PC is read or changed.
param(
    [Parameter(Mandatory)][string]$PythonRoot,
    [string]$PythonExe,
    [string]$Package,
    [string]$App,
    [string]$Latency,
    [string]$Out,
    [Parameter(Mandatory)][string]$PythonSetup,
    [Parameter(Mandatory)][string]$Setup,
    [int]$Runs = 5,
    [int]$Starts = 10,
    [int]$Changes = 200,
    [int]$Seconds = 15,
    [int]$GrowthMinutes = 10
)
$ErrorActionPreference = 'Stop'
Add-Type -Namespace Jd -Name Win -MemberDefinition '[DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h, int c); [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint m, IntPtr w, IntPtr l); [DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr h, IntPtr after, int x, int y, int w, int t, uint f);'
# Windows PowerShell leaves $PSScriptRoot empty inside param().
$build = "$PSScriptRoot\..\build"
if (-not $App) { $App = "$build\joystick-doctor.exe" }
if (-not $Latency) { $Latency = "$build\latency.exe" }
if (-not $Out) { $Out = "$PSScriptRoot\..\bench\results.csv" }
$Out = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Out)
$App = (Resolve-Path $App).Path
$Latency = (Resolve-Path $Latency).Path
$PythonRoot = (Resolve-Path $PythonRoot).Path
if (-not $PythonExe) { $PythonExe = "$PythonRoot\.venv\Scripts\python.exe" }
if (-not $Package) { $Package = "$PythonRoot\dist\JoystickDoctor\JoystickDoctor.exe" }

$userHome = Join-Path ([IO.Path]::GetTempPath()) "jd-measure-$PID"
$env:USERPROFILE = $userHome
$env:LOCALAPPDATA = "$userHome\AppData\Local"
$env:PYTHONDONTWRITEBYTECODE = '1'
foreach ($name in 'joystick-doctor', 'joystick-doctor-blood') {
    New-Item -ItemType Directory -Force "$env:LOCALAPPDATA\$name" | Out-Null
    [IO.File]::WriteAllText("$env:LOCALAPPDATA\$name\settings.json", '{"language":"en","theme":"dark","thanks_hidden":true,"welcomed":true}')
}

function Get-Tree($Id) {
    $all = Get-CimInstance Win32_Process -Property ProcessId, ParentProcessId
    $ids = @($Id)
    for ($i = 0; $i -lt $ids.Count; $i++) { $ids += @($all | Where-Object ParentProcessId -eq $ids[$i] | ForEach-Object { [int]$_.ProcessId }) }
    $ids
}

function Measure-Use($Id, $Seconds) {
    $ids = Get-Tree $Id
    $before = ($ids | ForEach-Object { (Get-Process -Id $_).TotalProcessorTime.TotalMilliseconds } | Measure-Object -Sum).Sum
    $clock = [Diagnostics.Stopwatch]::StartNew()
    Start-Sleep -Seconds $Seconds
    $after = ($ids | ForEach-Object { (Get-Process -Id $_).TotalProcessorTime.TotalMilliseconds } | Measure-Object -Sum).Sum
    $took = $clock.Elapsed.TotalMilliseconds
    $filter = ($ids | ForEach-Object { "IDProcess=$_" }) -join ' OR '
    $memory = Get-CimInstance Win32_PerfRawData_PerfProc_Process -Filter $filter
    $ram = ($memory | Measure-Object WorkingSetPrivate -Sum).Sum
    $reserved = ($memory | Measure-Object PrivateBytes -Sum).Sum
    @{ ram_mb = [math]::Round($ram / 1MB, 1); reserved_mb = [math]::Round($reserved / 1MB, 1); cpu_percent = [math]::Round(100 * ($after - $before) / $took, 1) }
}

function Start-Timed($Exe) {
    # HidHide belongs to whoever uses this PC, so the app must not change its settings.
    $p = if ($Exe -eq $App) { Start-Process $Exe -ArgumentList '--no-hide' -PassThru } else { Start-Process $Exe -PassThru }
    while ($p.MainWindowHandle -eq 0) {
        if ($p.HasExited -or ((Get-Date) - $p.StartTime).TotalSeconds -gt 30) { throw "$Exe showed no window" }
        Start-Sleep -Milliseconds 2
        $p.Refresh()
    }
    $ms = [math]::Round(((Get-Date) - $p.StartTime).TotalMilliseconds)
    Set-Size $p.Id
    @{ process = $p; ms = $ms }
}

# The same window for both, above the rest: Windows slows the timer of an app whose window is covered.
function Set-Size($Id) {
    foreach ($one in Get-Tree $Id) { $h = (Get-Process -Id $one -ErrorAction SilentlyContinue).MainWindowHandle; if ($h) { [void][Jd.Win]::SetWindowPos($h, [IntPtr](-1), 0, 0, 1280, 800, 0x12) } }
}

function Close-App($Id) {
    $ids = Get-Tree $Id
    foreach ($one in $ids) { $p = Get-Process -Id $one -ErrorAction SilentlyContinue; if ($p -and $p.MainWindowHandle -ne 0) { [void]$p.CloseMainWindow() } }
    foreach ($one in $ids) {
        $p = Get-Process -Id $one -ErrorAction SilentlyContinue
        if ($p -and -not $p.WaitForExit(5000)) { Stop-Process -Id $one -Force }
    }
}

function Send-Key($Window, $Key) {
    [void][Jd.Win]::PostMessage($Window, 0x100, [IntPtr]$Key, [IntPtr]0x1500001)
    [void][Jd.Win]::PostMessage($Window, 0x101, [IntPtr]$Key, [IntPtr]0xC1500001)
    Start-Sleep -Milliseconds 200
}

function Start-Virtual($Name) {
    if ($Name -eq 'python') {
        return Start-Process $PythonExe -ArgumentList "`"$PSScriptRoot\python_virtual.py`"", "`"$PythonRoot`"" -WorkingDirectory $PythonRoot -WindowStyle Hidden -PassThru
    }
    $p = (Start-Timed $App).process
    Start-Sleep -Milliseconds 1200
    # To the sidebar, up four times to System, past the last three and to the first button of the page.
    foreach ($key in 9, 38, 38, 38, 38, 9, 9, 9, 9, 13) { Send-Key $p.MainWindowHandle $key }
    $p
}

function Measure-Shown($Exe) {
    $a = Start-Timed $Exe
    Start-Sleep -Seconds 5
    $idle = Measure-Use $a.process.Id $Seconds
    $pad = Start-Process $Latency -ArgumentList 'move', ($Seconds + 6) -WindowStyle Hidden -PassThru
    Start-Sleep -Seconds 3
    $live = Measure-Use $a.process.Id $Seconds
    $pad.WaitForExit()
    Close-App $a.process.Id
    @{ start_ms = $a.ms; idle = $idle; live = $live }
}

function Hide-Window($Id) {
    foreach ($one in Get-Tree $Id) {
        $h = (Get-Process -Id $one -ErrorAction SilentlyContinue).MainWindowHandle
        if ($h) { [void][Jd.Win]::ShowWindow($h, 6) }
    }
}

function Measure-Passing($Name, [switch]$Minimised) {
    $info = New-Object Diagnostics.ProcessStartInfo $Latency, "through $Changes"
    $info.UseShellExecute = $false
    $info.RedirectStandardOutput = $true
    $tool = [Diagnostics.Process]::Start($info)
    $result = @{}
    $started = $null
    while ($null -ne ($line = $tool.StandardOutput.ReadLine())) {
        if ($line -eq 'ready') {
            $started = Start-Virtual $Name
            Start-Sleep -Seconds 3
            if ($Minimised) { Hide-Window $started.Id } else { Set-Size $started.Id }
        }
        elseif ($line -eq 'moving') { Start-Sleep -Seconds 1; $result.use = Measure-Use $started.Id 8 }
        else { $key, $value = $line -split ' '; $result[$key] = [int]$value }
    }
    $tool.WaitForExit()
    if ($started) { Close-App $started.Id }
    if ($tool.ExitCode) { throw "$Name never showed its virtual controller" }
    $result
}

function Measure-Growth($Name) {
    $pad = Start-Process $Latency -ArgumentList 'move', ($GrowthMinutes * 60 + 30) -WindowStyle Hidden -PassThru
    Start-Sleep -Seconds 2
    $a = Start-Virtual $Name
    Start-Sleep -Seconds 15
    for ($m = 0; $m -le $GrowthMinutes; $m++) {
        $use = Measure-Use $a.Id 1
        Add-Row $Name 'growth_ram_mb' $m $use.ram_mb
        Add-Row $Name 'growth_reserved_mb' $m $use.reserved_mb
        # The moved controller and the one the app created.
        Add-Row $Name 'growth_controllers' $m @(Get-PnpDevice -PresentOnly -InstanceId 'USB\VID_045E&PID_028E\*' -ErrorAction SilentlyContinue).Count
        if ($m -lt $GrowthMinutes) { Start-Sleep -Seconds 58 }
    }
    Close-App $a.Id
    if (-not $pad.WaitForExit(60000)) { Stop-Process -Id $pad.Id }
}

$names = 'python', 'blood'
$exe = @{ python = $Package; blood = $App }
$rows = New-Object Collections.Generic.List[string]
function Add-Row($Name, $What, $Run, $Value) { $rows.Add("$What,$Name,$Run,$(([double]$Value).ToString([Globalization.CultureInfo]::InvariantCulture))") }
function Add-Use($Name, $When, $Run, $Use) { foreach ($k in 'ram_mb', 'reserved_mb', 'cpu_percent') { Add-Row $Name "${When}_$k" $Run $Use[$k] } }
function Add-Passing($Name, $When, $Run, $Got) {
    Add-Use $Name $When $Run $Got.use
    foreach ($k in 'median_us', 'p95_us', 'max_us', 'lost', 'updates_per_second') { Add-Row $Name "${When}_$k" $Run $Got[$k] }
}
function Save-Rows($Done) {
    $pc = Get-CimInstance Win32_OperatingSystem
    $about = "# $(Get-Date -Format 'yyyy-MM-dd'); $((Get-CimInstance Win32_Processor).Name.Trim()); $((Get-CimInstance Win32_VideoController).Name -join ' + '); Windows $($pc.Version); blood app $((Get-Item $App).VersionInfo.ProductVersion) at $(git -C $PSScriptRoot rev-parse --short HEAD) built with $(blood --version); python app 0.2.3; $Done"
    New-Item -ItemType Directory -Force (Split-Path $Out) | Out-Null
    [IO.File]::WriteAllText($Out, "$about`nmetric,app,run,value`n$($rows -join "`n")`n")
}

try {
    for ($i = 0; $i -lt [math]::Max($Runs, $Starts); $i++) {
        $order = if ($i % 2) { $names[1], $names[0] } else { $names }
        foreach ($n in $order) {
            if ($i -lt $Starts) { $a = Start-Timed $exe[$n]; Start-Sleep -Milliseconds 800; Close-App $a.process.Id; Add-Row $n 'start_ms' $i $a.ms }
            if ($i -lt $Runs) {
                $shown = Measure-Shown $exe[$n]
                Add-Use $n 'waiting' $i $shown.idle
                Add-Use $n 'showing' $i $shown.live
                Add-Passing $n 'virtual' $i (Measure-Passing $n)
                Add-Passing $n 'minimised' $i (Measure-Passing $n -Minimised)
            }
        }
        Save-Rows "stopped after run $($i + 1)"
        "run $($i + 1) done"
    }
    if ($GrowthMinutes) { foreach ($n in $names) { Measure-Growth $n; "growth $n done" } }
    foreach ($n in $names) {
        $files = @(Get-ChildItem (Split-Path $exe[$n]) -Recurse -File | Where-Object Name -notlike 'unins*')
        Add-Row $n 'disk_mb' 0 ([math]::Round(($files | Measure-Object Length -Sum).Sum / 1MB, 1))
        Add-Row $n 'disk_files' 0 $files.Count
        Add-Row $n 'installer_mb' 0 ([math]::Round((Get-Item $(if ($n -eq 'python') { $PythonSetup } else { $Setup })).Length / 1MB, 1))
    }
    Save-Rows 'complete'
} finally {
    Remove-Item $userHome -Recurse -Force -ErrorAction SilentlyContinue
}
