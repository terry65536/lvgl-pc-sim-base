param(
    [string]$BuildDir = "",
    [string]$Config = "Release",
    [string]$Generator = "",
    [string]$CMake = "cmake",
    [string]$LvglDir = "",
    [string]$Sdl2Dir = "",
    [string]$AppDir = ""
)

$ErrorActionPreference = "Stop"

$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$src = Join-Path $root "sim"
if (-not $BuildDir) { $BuildDir = Join-Path $root "build" }

function Resolve-CMake([string]$Name) {
    $cmd = Get-Command $Name -ErrorAction SilentlyContinue
    if ($cmd) { return $cmd.Source }

    $candidates = @(
        "C:\Program Files\CMake\bin\cmake.exe",
        "C:\Program Files (x86)\CMake\bin\cmake.exe"
    )
    $candidates += Get-ChildItem "$env:USERPROFILE\.espressif\tools\cmake\*\bin\cmake.exe" `
        -ErrorAction SilentlyContinue | ForEach-Object { $_.FullName }

    $vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
    if (Test-Path $vswhere) {
        $vsPath = & $vswhere -latest -products * -requires Microsoft.Component.MSBuild `
            -property installationPath 2>$null
        if ($vsPath) {
            $candidates += Join-Path $vsPath `
                "Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
        }
    }

    foreach ($candidate in $candidates) {
        if ($candidate -and (Test-Path $candidate)) { return $candidate }
    }
    return $null
}

$cmakePath = Resolve-CMake $CMake
if (-not $cmakePath) {
    throw "cmake not found. Install CMake, add it to PATH, or pass -CMake <path-to-cmake.exe>."
}

$configureArgs = @("-S", $src, "-B", $BuildDir)
if ($Generator) {
    $configureArgs += @("-G", $Generator)
    if ($Generator -like "Visual Studio*") { $configureArgs += @("-A", "x64") }
}
if ($LvglDir) { $configureArgs += "-DLVGL_DIR=$LvglDir" }
if ($Sdl2Dir) { $configureArgs += "-DSDL2_DIR=$Sdl2Dir" }
if ($AppDir)  { $configureArgs += "-DSIM_APP_DIR=$AppDir" }

& $cmakePath @configureArgs
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

& $cmakePath --build $BuildDir --config $Config
exit $LASTEXITCODE
