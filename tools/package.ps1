# Stages the built application, creates the portable archive and compiles
# the Inno Setup installer.
#
# Run after a successful release build:
#
#   xmake f -m release -y
#   xmake -y
#   .\tools\package.ps1 [-Version 1.0.0]

param (
    [string]$Version = "1.0.0",
    [string]$Configuration = "release"
)

$ErrorActionPreference = "Stop"

$root = Split-Path -Parent $PSScriptRoot
Set-Location $root

$buildDir = Join-Path "build\windows\x64" $Configuration
$exe = Join-Path $buildDir "AsisNilai.exe"
if (-not (Test-Path $exe)) {
    Write-Error "AsisNilai.exe not found in $buildDir. Run: xmake f -m release -y; xmake"
}

$stage = "installer\bin"
New-Item -ItemType Directory -Force $stage | Out-Null
Remove-Item "$stage\*" -Recurse -Force
Copy-Item $exe $stage
Copy-Item "$buildDir\*.dll" $stage
if (Test-Path "$buildDir\AsisNilai.exe.manifest") {
    Copy-Item "$buildDir\AsisNilai.exe.manifest" $stage
}

New-Item -ItemType Directory -Force "dist" | Out-Null

$zip = "dist\AsisNilai-$Version-portable.zip"
Compress-Archive -Path "$stage\*" -DestinationPath $zip -Force
Write-Host "Created $zip"

if (Get-Command iscc -ErrorAction SilentlyContinue) {
    & iscc /DAppVersion=$Version "installer\asisnilai.iss"
    if ($LASTEXITCODE -ne 0) {
        Write-Error "Inno Setup compile failed"
    }
    Write-Host "Created dist\AsisNilai-Setup.exe"
} else {
    Write-Warning "iscc (Inno Setup) not found on PATH; only the portable archive was created."
}
