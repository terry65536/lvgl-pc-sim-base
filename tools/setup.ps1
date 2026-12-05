param(
    [string]$Ref = "v9.6.0"
)

$ErrorActionPreference = "Stop"

$root = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)
$dest = Join-Path $root "vendor\lvgl"

if (Test-Path (Join-Path $dest "lvgl.h")) {
    Write-Host "LVGL already present: $dest"
    exit 0
}

if (-not (Get-Command git -ErrorAction SilentlyContinue)) {
    throw "git not found. Install Git or download LVGL $Ref manually into vendor/lvgl."
}

New-Item -ItemType Directory -Force -Path (Split-Path -Parent $dest) | Out-Null
git clone --depth 1 --branch $Ref https://github.com/lvgl/lvgl.git $dest
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

Write-Host "LVGL $Ref installed at $dest"
