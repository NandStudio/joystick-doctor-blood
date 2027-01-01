# Compares this app with the Python one on the same PC. Needs ViGEmBus and no controller connected.
# Both run with their own empty user folder, so no profile or setting of this PC is read or changed.
param(
    [Parameter(Mandatory)][string]$PythonRoot,
    [string]$PythonExe,
    [string]$Package,
    [string]$App,
    [string]$Latency,
    [string]$Out,
    [int]$Runs = 5,
    [int]$Starts = 10,
    [int]$Changes = 200
)
$ErrorActionPreference = 'Stop'
Add-Type -Namespace Jd -Name Win -MemberDefinition '[DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h, int c); [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint m, IntPtr w, IntPtr l);'
# Windows PowerShell leaves $PSScriptRoot empty inside param().
$build = "$PSScriptRoot\..\build"
if (-not $App) { $App = "$build\joystick-doctor.exe" }
if (-not $Latency) { $Latency = "$build\latency.exe" }
if (-not $Out) { $Out = "$build\measure.json" }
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
    [IO.File]::WriteAllText("$env:LOCALAPPDATA\$name\settings.json", '{"language":"en","theme":"dark","thanks_hidden":true}')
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
    $p = Start-Process $Exe -PassThru
    while ($p.MainWindowHandle -eq 0) {
        if ($p.HasExited -or ((Get-Date) - $p.StartTime).TotalSeconds -gt 30) { throw "$Exe showed no window" }
        Start-Sleep -Milliseconds 2
        $p.Refresh()
    }
    @{ process = $p; ms = [math]::Round(((Get-Date) - $p.StartTime).TotalMilliseconds) }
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
    # To the sidebar, up twice to System, past Settings and to the first button of the page.
    foreach ($key in 9, 38, 38, 9, 9, 13) { Send-Key $p.MainWindowHandle $key }
    $p
}

function Measure-Shown($Exe) {
    $a = Start-Timed $Exe
    Start-Sleep -Seconds 5
    $idle = Measure-Use $a.process.Id 5
    $pad = Start-Process $Latency -ArgumentList 'move', '10' -WindowStyle Hidden -PassThru
    Start-Sleep -Seconds 3
    $live = Measure-Use $a.process.Id 5
    $pad.WaitForExit()
    Close-App $a.process.Id
    @{ start_ms = $a.ms; idle = $idle; live = $live }
}

function Hide-Window($Id) {
    foreach ($one in Get-Tree $Id) {
        $h = (Get-Process -Id $one).MainWindowHandle
        if ($h -ne 0) { [void][Jd.Win]::ShowWindow($h, 6) }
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
            if ($Minimised) { Start-Sleep -Seconds 3; Hide-Window $started.Id }
        }
        elseif ($line -eq 'moving') { Start-Sleep -Seconds 1; $result.use = Measure-Use $started.Id 5 }
        else { $key, $value = $line -split ' '; $result[$key] = [int]$value }
    }
    $tool.WaitForExit()
    if ($started) { Close-App $started.Id }
    if ($tool.ExitCode) { throw "$Name never showed its virtual controller" }
    $result
}

$names = 'python', 'blood'
$exe = @{ python = $Package; blood = $App }
$data = @{ python = @{ starts = @(); shown = @(); passing = @(); minimised = @() }; blood = @{ starts = @(); shown = @(); passing = @(); minimised = @() } }
try {
    for ($i = 0; $i -lt [math]::Max($Runs, $Starts); $i++) {
        $order = if ($i % 2) { $names[1], $names[0] } else { $names }
        foreach ($n in $order) {
            if ($i -lt $Starts) { $a = Start-Timed $exe[$n]; Start-Sleep -Milliseconds 800; Close-App $a.process.Id; $data[$n].starts += $a.ms }
            if ($i -lt $Runs) { $data[$n].shown += Measure-Shown $exe[$n]; $data[$n].passing += Measure-Passing $n; $data[$n].minimised += Measure-Passing $n -Minimised }
        }
        "run $($i + 1) done"
    }
} finally {
    Remove-Item $userHome -Recurse -Force -ErrorAction SilentlyContinue
}

$size = { param($Path) $f = Get-ChildItem $Path -Recurse -File; @{ files = @($f).Count; mb = [math]::Round(($f | Measure-Object Length -Sum).Sum / 1MB, 1) } }
$data.python.disk = & $size (Split-Path $Package)
$data.blood.disk = & $size $App
$data.pc = @{
    cpu = (Get-CimInstance Win32_Processor).Name.Trim(); gpu = @((Get-CimInstance Win32_VideoController).Name)
    windows = (Get-CimInstance Win32_OperatingSystem).Version; date = (Get-Date -Format 'yyyy-MM-dd')
}
[IO.File]::WriteAllText($Out, ($data | ConvertTo-Json -Depth 6))

function Show-Row($Label, $Get) {
    $cells = foreach ($n in $names) {
        $v = @(& $Get $data[$n] | Sort-Object)
        $mid = if ($v.Count % 2) { $v[($v.Count - 1) / 2] } else { ($v[$v.Count / 2 - 1] + $v[$v.Count / 2]) / 2 }
        "$mid ($($v[0]) to $($v[-1]))"
    }
    "| $Label | $($cells -join ' | ') |"
}
'| Median (lowest to highest) | Python | Blood |', '|---|---|---|'
Show-Row 'Start to window, ms' { param($d) $d.starts }
Show-Row 'RAM waiting, MB' { param($d) $d.shown | ForEach-Object { $_.idle.ram_mb } }
Show-Row 'RAM showing a controller, MB' { param($d) $d.shown | ForEach-Object { $_.live.ram_mb } }
Show-Row 'RAM with the virtual controller, MB' { param($d) $d.passing | ForEach-Object { $_.use.ram_mb } }
Show-Row 'Memory reserved with the virtual controller, MB' { param($d) $d.passing | ForEach-Object { $_.use.reserved_mb } }
Show-Row 'CPU waiting, % of one core' { param($d) $d.shown | ForEach-Object { $_.idle.cpu_percent } }
Show-Row 'CPU showing a controller, %' { param($d) $d.shown | ForEach-Object { $_.live.cpu_percent } }
Show-Row 'CPU with the virtual controller, %' { param($d) $d.passing | ForEach-Object { $_.use.cpu_percent } }
Show-Row 'Added delay, median, us' { param($d) $d.passing | ForEach-Object { $_.median_us } }
Show-Row 'Added delay, 95th percentile, us' { param($d) $d.passing | ForEach-Object { $_.p95_us } }
Show-Row 'Updates per second' { param($d) $d.passing | ForEach-Object { $_.updates_per_second } }
Show-Row 'CPU minimised with the virtual controller, %' { param($d) $d.minimised | ForEach-Object { $_.use.cpu_percent } }
Show-Row 'Added delay minimised, median, us' { param($d) $d.minimised | ForEach-Object { $_.median_us } }
Show-Row 'Added delay minimised, 95th percentile, us' { param($d) $d.minimised | ForEach-Object { $_.p95_us } }
Show-Row 'Updates per second minimised' { param($d) $d.minimised | ForEach-Object { $_.updates_per_second } }
Show-Row 'Changes lost' { param($d) $d.passing | ForEach-Object { $_.lost } }
Show-Row 'Disk, MB' { param($d) $d.disk.mb }
