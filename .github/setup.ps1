# Puts the pinned Blood and the parts of LLVM it needs in $Root. Does nothing when they are already there.
param([Parameter(Mandatory)][string]$Root)
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'

$blood = @{
    Url  = 'https://github.com/anomalyco/blood/releases/download/v0.0.30/blood-0.0.30-windows-x86_64.zip'
    Hash = 'cd2afe5aeeb4a63d72cf7800b27bb349a99b069ddbae7592852778dbf9fddbec'
}
$llvm = @{
    Url  = 'https://github.com/llvm/llvm-project/releases/download/llvmorg-23.1.7/LLVM-23.1.7-win64.msi'
    Hash = 'cd0b22824b56c238f1049d87d62e849469b1cc8e8101b594e1d96d66d12ddbac'
}

function Get-Pinned($Item, $File) {
    Invoke-WebRequest -Uri $Item.Url -OutFile $File -UseBasicParsing
    $got = (Get-FileHash $File -Algorithm SHA256).Hash
    if ($got -ne $Item.Hash) { throw "$($Item.Url) has the wrong SHA-256: $got" }
}

if (-not (Test-Path "$Root\done")) {
    # Leftovers of an interrupted run.
    'blood', 'llvm', 'msi' | ForEach-Object { if (Test-Path "$Root\$_") { Remove-Item "$Root\$_" -Recurse -Force } }
    New-Item -ItemType Directory -Force "$Root\blood", "$Root\llvm\bin", "$Root\llvm\lib" | Out-Null
    Get-Pinned $blood "$Root\blood.zip"
    Get-Pinned $llvm "$Root\llvm.msi"
    & "$env:SystemRoot\System32\tar.exe" -xf "$Root\blood.zip" -C "$Root\blood"
    if ($LASTEXITCODE) { throw 'Could not unpack Blood' }
    # /a only unpacks: nothing is installed or registered.
    $msi = Start-Process msiexec.exe -Wait -PassThru -ArgumentList '/a', "`"$Root\llvm.msi`"", '/qn', "TARGETDIR=`"$Root\msi`""
    if ($msi.ExitCode) { throw "Could not unpack LLVM: msiexec $($msi.ExitCode)" }
    foreach ($name in 'clang.exe', 'lld-link.exe', 'llvm-ar.exe', 'llvm-lib.exe') {
        Move-Item "$Root\msi\LLVM\bin\$name" "$Root\llvm\bin"
    }
    Move-Item "$Root\msi\LLVM\lib\clang" "$Root\llvm\lib"
    Remove-Item "$Root\msi" -Recurse -Force
    Remove-Item "$Root\blood.zip", "$Root\llvm.msi"
    New-Item -ItemType File "$Root\done" | Out-Null
}

$exe = (Get-ChildItem "$Root\blood" -Recurse -Filter blood.exe | Select-Object -First 1).DirectoryName
if ($env:GITHUB_PATH) {
    Add-Content $env:GITHUB_PATH $exe, "$Root\llvm\bin"
    Add-Content $env:GITHUB_ENV "BLOOD_CC=$Root\llvm\bin\clang.exe"
}
& "$exe\blood.exe" --version
& "$Root\llvm\bin\clang.exe" --version | Select-Object -First 1
