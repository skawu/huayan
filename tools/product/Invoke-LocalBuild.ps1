# Invoke-LocalBuild.ps1
# Huayan Local Build Entry Point (PR-BH-FIX-2)
# Usage: powershell -ExecutionPolicy Bypass -File tools\product\Invoke-LocalBuild.ps1 [-j 4]

param(
    [int]$j = 4,
    [switch]$configure,
    [switch]$build,
    [switch]$install,
    [switch]$clean,
    [switch]$smoke
)

$ErrorActionPreference = "Stop"

# 1. Resolve Project Root (2 levels up from tools/product)
$ProjectRoot = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
Set-Location $ProjectRoot
Write-Host "[INFO] ProjectRoot: $ProjectRoot"

# 2. Detected Environment Paths (Qt 6.8.3 MinGW kit)
$BuildSubdir = "build\pr-bh-fix-2"
$InstallDir = "build\pr-bh-fix-2\install"
$CMakePath = "C:\Qt\Tools\CMake_64\bin\cmake.exe"
$NinjaPath = "C:\Qt\Tools\Ninja\ninja.exe"
$Qt6CMake = "C:\Qt\6.8.3\mingw_64\lib\cmake"
$MingwBin  = "C:\Qt\Tools\mingw1310_64\bin"
$BuildType = "RelWithDebInfo"

# 3. Initialize Host Environment
# 3.1 Inject Ninja and MinGW into PATH
$env:PATH = "$(Split-Path $NinjaPath -Parent);$MingwBin;$env:PATH"
Write-Host "[ENV] Ninja and MinGW paths injected."

# 4. Action Logic
$Action = "all"
if ($configure -and -not $build -and -not $install) { $Action = "configure" }
if ($build -and -not $configure -and -not $install) { $Action = "build" }
if ($install -and -not $configure -and -not $build) { $Action = "install" }
if ($clean) {
    if (Test-Path $BuildSubdir) {
        Remove-Item -Recurse -Force $BuildSubdir
        Write-Host "[CLEAN] Build directory cleared."
    }
}

if (!(Test-Path $BuildSubdir)) { New-Item -ItemType Directory -Path $BuildSubdir | Out-Null }

# Configure
if ($Action -in @("all", "configure")) {
    Write-Host "=== Configure ===" -ForegroundColor Cyan
    & $CMakePath -S . -B $BuildSubdir -G Ninja `
        "-DCMAKE_MAKE_PROGRAM=$NinjaPath" `
        "-DCMAKE_BUILD_TYPE=$BuildType" `
        "-DCMAKE_PREFIX_PATH=$Qt6CMake" `
        "-DCMAKE_INSTALL_PREFIX=$InstallDir"
    if ($LASTEXITCODE -ne 0) { throw "Configure failed" }
}

# Build
if ($Action -in @("all", "build")) {
    Write-Host "=== Build ===" -ForegroundColor Cyan
    & $CMakePath --build $BuildSubdir --config $BuildType --parallel $j
    if ($LASTEXITCODE -ne 0) { throw "Build failed" }
}

# Install
if ($Action -in @("all", "install")) {
    Write-Host "=== Install ===" -ForegroundColor Cyan
    & $CMakePath --install $BuildSubdir --prefix $InstallDir
    if ($LASTEXITCODE -ne 0) { throw "Install failed" }
}

# Smoke Test
if ($Action -eq "all" -or $smoke) {
    Write-Host "=== Smoke Test ===" -ForegroundColor Cyan
    $designer = Join-Path $InstallDir "bin\SCADADesigner.exe"
    $runtime = Join-Path $InstallDir "bin\SCADARuntime.exe"
    
    $pass = $true
    if (Test-Path $designer) { Write-Host "[PASS] SCADADesigner.exe exists." } else { Write-Host "[FAIL] SCADADesigner.exe missing."; $pass = $false }
    if (Test-Path $runtime) { Write-Host "[PASS] SCADARuntime.exe exists." } else { Write-Host "[FAIL] SCADARuntime.exe missing."; $pass = $false }
    
    if ($pass) { Write-Host "=== Smoke Test Passed ===" -ForegroundColor Green }
    else { throw "Smoke Test Failed" }
}

Write-Host "=== Local Build Complete ===" -ForegroundColor Green
