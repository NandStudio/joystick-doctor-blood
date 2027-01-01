# Builds the release files in dist: a zip with the app and its licenses, and the SHA-256 of the zip.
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
$version = (& "$folder\joystick-doctor.exe" --version) -replace '^.* ', ''
$declared = (Get-Item "$folder\joystick-doctor.exe").VersionInfo.ProductVersion
if ($version -ne $declared) { throw "--version says $version and the file says $declared" }

Copy-Item LICENSE, THIRD-PARTY.md, BLOOD-NOTICES.md, README.md, README.es.md $folder
Copy-Item pad_io\fonts\*-OFL.txt "$folder\fonts"
$zip = "$dist\joystick-doctor-blood-$version-windows-x86_64.zip"
Compress-Archive $folder $zip
$hash = (Get-FileHash $zip -Algorithm SHA256).Hash.ToLower()
[IO.File]::WriteAllText("$dist\SHA256SUMS", "$hash  $(Split-Path $zip -Leaf)`n")
Get-Content "$dist\SHA256SUMS"
