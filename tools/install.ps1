# One-liner installer for AsisNilai:
#
#   irm https://raw.githubusercontent.com/hippocampa/asisnilai/main/tools/install.ps1 | iex
#
# Downloads the latest AsisNilai-Setup.exe from the GitHub releases and
# starts it. Windows only.

$ErrorActionPreference = "Stop"

$repo = "hippocampa/asisnilai"
$asset = "AsisNilai-Setup.exe"
$url = "https://github.com/$repo/releases/latest/download/$asset"
$target = Join-Path $env:TEMP $asset

Write-Host "Downloading $url"
try {
    Invoke-WebRequest -Uri $url -OutFile $target -UseBasicParsing
} catch {
    Write-Host ""
    Write-Host "Download failed: $($_.Exception.Message)"
    Write-Host "No release containing $asset was found."
    Write-Host "Check https://github.com/$repo/releases"
    exit 1
}

Write-Host "Starting installer..."
Start-Process -FilePath $target
