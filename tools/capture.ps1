param(
    [string]$Exe = "",
    [string]$OutDir = "",
    [string]$Pages = "home,counter,about",
    [int]$Frames = 80
)

$ErrorActionPreference = "Stop"

$root = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)
if (-not $Exe) { $Exe = Join-Path $root "build\sim.exe" }
if (-not $OutDir) { $OutDir = Join-Path $root "screenshots" }

if (-not (Test-Path $Exe)) {
    throw "sim.exe not found: $Exe. Build first with build.ps1."
}

New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
Add-Type -AssemblyName System.Drawing

$pageList = @()
foreach ($part in ($Pages -split ',')) {
    $name = $part.Trim()
    if ($name) { $pageList += $name }
}
if (-not $pageList) { throw "-Pages is empty" }

foreach ($page in $pageList) {
    $bmp = Join-Path $OutDir "$page.bmp"
    $png = Join-Path $OutDir "$page.png"

    & $Exe --selftest $Frames --page $page --screenshot $bmp
    if ($LASTEXITCODE -ne 0) {
        throw "sim.exe failed for page '$page' (exit $LASTEXITCODE)"
    }

    $image = [System.Drawing.Image]::FromFile($bmp)
    try {
        $image.Save($png, [System.Drawing.Imaging.ImageFormat]::Png)
    } finally {
        $image.Dispose()
    }
    Remove-Item $bmp -Force

    Write-Host "captured $page -> $png"
}
