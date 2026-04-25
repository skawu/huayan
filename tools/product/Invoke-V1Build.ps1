<#
.SYNOPSIS
    Huayan V1.0.0.0 Unified Build Entry Script
.DESCRIPTION
    V1.0.0.0 unified local command line build entry, executing clean/configure/build/install process.
    Fixed build chain: Qt 6.8.3 + MinGW + Ninja.
#>

$ErrorActionPreference = "Stop"

function Test-Command {
    param([string]$Command)
    try {
        $null = Get-Command $Command -ErrorAction Stop
        return $true
    } catch {
        return $false
    }
}

function Test-PathExists {
    param([string]$Path, [string]$Description)
    if (-not (Test-Path $Path)) {
        Write-Host "[ERROR] $Description not found: $Path" -ForegroundColor Red
        return $false
    }
    return $true
}

function Get-CommandPath {
    param([string]$Command)
    try {
        return (Get-Command $Command).Path
    } catch {
        return $null
    }
}

Write-Host "===== Huayan V1.0.0.0 Unified Build Entry =====" -ForegroundColor Cyan
Write-Host ""

# 1. Check required tools
$cmakePath = Get-CommandPath "cmake"
$ninjaPath = Get-CommandPath "ninja"
$qtPrefix = "C:/Qt/6.8.3/mingw_64"
$mingwGcc = "C:/Qt/Tools/mingw1310_64/bin/g++.exe"
$buildDir = "build"

$cmakeExists = Test-Command "cmake"
$ninjaExists = Test-Command "ninja"
$qtExists = Test-PathExists $qtPrefix "Qt 6.8.3 MinGW kit"
$mingwExists = Test-PathExists $mingwGcc "MinGW g++ compiler"

if (-not $cmakeExists) {
    Write-Host "[ERROR] cmake not found, please ensure cmake is added to system PATH" -ForegroundColor Red
    exit 1
}

if (-not $ninjaExists) {
    Write-Host "[ERROR] ninja not found, please ensure ninja is added to system PATH" -ForegroundColor Red
    exit 1
}

if (-not $qtExists) {
    Write-Host "[ERROR] Qt 6.8.3 MinGW kit not found" -ForegroundColor Red
    exit 1
}

if (-not $mingwExists) {
    Write-Host "[ERROR] MinGW g++ compiler not found" -ForegroundColor Red
    exit 1
}

# 2. Clean build directory
Write-Host "[STEP 1] Cleaning build directory..." -ForegroundColor Yellow
if (Test-Path $buildDir) {
    Remove-Item $buildDir -Recurse -Force -ErrorAction Stop
    Write-Host "  ✅ Cleaned $buildDir directory" -ForegroundColor Green
} else {
    Write-Host "  ℹ️ $buildDir directory does not exist, skipping cleanup" -ForegroundColor Cyan
}

# 3. Configure CMake
Write-Host "[STEP 2] Configuring CMake..." -ForegroundColor Yellow
$configureArgs = @(
    "-S", ".",
    "-B", $buildDir,
    "-G", "Ninja",
    "-DCMAKE_BUILD_TYPE=Release",
    "-DCMAKE_PREFIX_PATH=$qtPrefix"
)

Write-Host "  Command: cmake $($configureArgs -join ' ')" -ForegroundColor Cyan
try {
    & cmake @configureArgs
    if ($LASTEXITCODE -ne 0) {
        throw "CMake configuration failed, exit code: $LASTEXITCODE"
    }
    $configurePassed = $true
    Write-Host "  ✅ CMake configuration successful" -ForegroundColor Green
} catch {
    $configurePassed = $false
    Write-Host "[ERROR] CMake configuration failed: $_" -ForegroundColor Red
    exit 1
}

# 4. Build
Write-Host "[STEP 3] Building project..." -ForegroundColor Yellow
try {
    & cmake --build $buildDir --parallel 4
    if ($LASTEXITCODE -ne 0) {
        throw "Build failed, exit code: $LASTEXITCODE"
    }
    $buildPassed = $true
    Write-Host "  ✅ Build successful" -ForegroundColor Green
} catch {
    $buildPassed = $false
    Write-Host "[ERROR] Build failed: $_" -ForegroundColor Red
    exit 1
}

# 5. Install
Write-Host "[STEP 4] Installing project..." -ForegroundColor Yellow
try {
    & cmake --install $buildDir --prefix "$buildDir/install"
    if ($LASTEXITCODE -ne 0) {
        throw "Install failed, exit code: $LASTEXITCODE"
    }
    $installPassed = $true
    Write-Host "  ✅ Install successful" -ForegroundColor Green
} catch {
    $installPassed = $false
    Write-Host "[ERROR] Install failed: $_" -ForegroundColor Red
    exit 1
}

# 6. Output Summary
Write-Host "" -ForegroundColor Cyan
Write-Host "===== Build Summary =====" -ForegroundColor Cyan
Write-Host "CMakePath:    $cmakePath" -ForegroundColor Cyan
Write-Host "NinjaPath:    $ninjaPath" -ForegroundColor Cyan
Write-Host "QtPrefix:     $qtPrefix" -ForegroundColor Cyan
Write-Host "CompilerPath: $mingwGcc" -ForegroundColor Cyan
Write-Host "BuildDir:     $buildDir" -ForegroundColor Cyan
Write-Host "ConfigurePassed: $configurePassed" -ForegroundColor Cyan
Write-Host "BuildPassed:     $buildPassed" -ForegroundColor Cyan
Write-Host "InstallPassed:   $installPassed" -ForegroundColor Cyan
Write-Host "" -ForegroundColor Cyan

if ($configurePassed -and $buildPassed -and $installPassed) {
    Write-Host "🎉 Build process completed successfully!" -ForegroundColor Green
    exit 0
} else {
    Write-Host "❌ Build process failed!" -ForegroundColor Red
    exit 1
}
