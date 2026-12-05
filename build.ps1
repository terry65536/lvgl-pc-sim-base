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

$cmakeExe = Get-Command $CMake -ErrorAction SilentlyContinue
if (-not $cmakeExe) {
    throw "cmake not found. Install CMake and add it to PATH, or pass -CMake <path-to-cmake.exe>."
}
$cmakePath = $cmakeExe.Source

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
