# Invoke-LocalBuild.ps1
# Huayan Local Build Entry Point
# Usage: powershell -ExecutionPolicy Bypass -File tools\product\Invoke-LocalBuild.ps1 [-j 4]

param(
    [int]$j = 4,
    [switch]$configure,
    [switch]$build,
    [switch]$install,
    [switch]$clean
)

$ErrorActionPreference = "Stop"

$ProjectRoot = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
Set-Location $ProjectRoot

$BuildSubdir = "build\pr-bh-fix"
$InstallDir = "build\pr-bh-fix\install"
$CMakePath = "C:\Qt\Tools\CMake_64\bin\cmake.exe"
$NinjaPath = "C:\Qt\Tools\Ninja\ninja.exe"
$Qt6CMake = "C:\Qt\6.9.3\msvc2022_64\lib\cmake"
$BuildType = "RelWithDebInfo"

if (Test-Path $NinjaPath) {
    $env:PATH = "$(Split-Path $NinjaPath -Parent);$env:PATH"
}

$HasCache = Test-Path (Join-Path $BuildSubdir "CMakeCache.txt")

$Action = "all"
if ($configure -and -not $build -and -not $install) { $Action = "configure" }
if ($build -and -not $configure -and -not $install) { $Action = "build" }
if ($install -and -not $configure -and -not $build) { $Action = "install" }
if ($clean) {
    if (Test-Path $BuildSubdir) { Remove-Item -Recurse -Force $BuildSubdir }
    $HasCache = $false
}

if (!$HasCache -or $Action -eq "configure") {
    Write-Host "=== Configure ===" -ForegroundColor Cyan
    & $CMakePath -S . -B $BuildSubdir -G Ninja `
        "-DCMAKE_MAKE_PROGRAM=$NinjaPath" `
        "-DCMAKE_BUILD_TYPE=$BuildType" `
        "-DCMAKE_PREFIX_PATH=$Qt6CMake" `
        "-DCMAKE_INSTALL_PREFIX=$InstallDir"
    if ($LASTEXITCODE -ne 0) { throw "Configure failed" }
}

if ($Action -eq "all" -or $Action -eq "build") {
    Write-Host "=== Build ===" -ForegroundColor Cyan
    & $CMakePath --build $BuildSubdir --config $BuildType --parallel $j
    if ($LASTEXITCODE -ne 0) { throw "Build failed" }
}

if ($Action -eq "all" -or $Action -eq "install") {
    Write-Host "=== Install ===" -ForegroundColor Cyan
    & $CMakePath --install $BuildSubdir --prefix $InstallDir
    if ($LASTEXITCODE -ne 0) { throw "Install failed" }
}

Write-Host "=== Local Build Complete ===" -ForegroundColor Green
