# Builds the release files in dist: a zip with the app and its licenses, an installer, and the SHA-256 of both.
# Needs Inno Setup 6 and the C++ tools of Visual Studio 2022.
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot\..").Path
Set-Location $root
if (git status --porcelain) { throw 'Commit or discard the pending changes first' }

$dist = "$root\dist"
if (Test-Path $dist) { Remove-Item $dist -Recurse -Force }
$folder = "$dist\joystick-doctor"
New-Item -ItemType Directory "$folder\fonts" | Out-Null

blood build joystick_doctor.main -o "$folder\joystick-doctor.exe"
if ($LASTEXITCODE) { throw 'The build failed' }
# The pipe makes PowerShell wait for a program without a console.
$version = (& "$folder\joystick-doctor.exe" --version | Out-String).Trim() -replace '^.* ', ''
$declared = (Get-Item "$folder\joystick-doctor.exe").VersionInfo.ProductVersion
if ($version -ne $declared) { throw "--version says $version and the file says $declared" }

# A clean Windows does not have the C++ runtime, and Blood can only link to its DLL.
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -products * -version '[17,18)' -property installationPath
$runtime = $vs | ForEach-Object { Get-ChildItem "$_\VC\Redist\MSVC\14.*\x64\Microsoft.VC143.CRT" -Directory } | Sort-Object { [version]$_.Parent.Parent.Name } | Select-Object -Last 1
if (-not $runtime) { throw 'The C++ runtime of Visual Studio 2022 was not found' }
Copy-Item "$runtime\vcruntime140.dll", "$runtime\vcruntime140_1.dll", "$runtime\msvcp140.dll" $folder
Copy-Item LICENSE, THIRD-PARTY.md, BLOOD-NOTICES.md, README.md, README.es.md $folder
Copy-Item pad_io\fonts\*-OFL.txt "$folder\fonts"
$zip = "$dist\joystick-doctor-blood-$version-windows-x86_64.zip"
Compress-Archive $folder $zip
$iscc = @("${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe", "$env:ProgramFiles\Inno Setup 6\ISCC.exe", "$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe") | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $iscc) { throw 'Inno Setup 6 is not installed' }
& $iscc /Qp "$root\packaging\joystick-doctor.iss"
if ($LASTEXITCODE) { throw 'The installer failed' }
$setup = "$dist\joystick-doctor-blood-$version-setup.exe"

$lines = foreach ($file in $zip, $setup) { "$((Get-FileHash $file -Algorithm SHA256).Hash.ToLower())  $(Split-Path $file -Leaf)`n" }
[IO.File]::WriteAllText("$dist\SHA256SUMS", -join $lines)
Get-Content "$dist\SHA256SUMS"
