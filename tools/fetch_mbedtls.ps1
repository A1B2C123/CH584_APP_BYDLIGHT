param(
  [string]$Version = "4.1.0"
)

$ErrorActionPreference = "Stop"

$root = Split-Path -Parent $PSScriptRoot
$dstDir = Join-Path $root "ThirdParty\mbedtls"
New-Item -ItemType Directory -Force -Path $dstDir | Out-Null

$url = "https://github.com/Mbed-TLS/mbedtls/releases/download/mbedtls-$Version/mbedtls-$Version.tar.bz2"
$archive = Join-Path $dstDir "mbedtls-$Version.tar.bz2"

Write-Host "Downloading $url"
Invoke-WebRequest -Uri $url -OutFile $archive -TimeoutSec 60
Write-Host "OK: $archive"

