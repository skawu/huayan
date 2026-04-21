# Invoke-LocalBuild.ps1
# Huayan Local Build Entry Point (PR-BH-FIX-3)
# Qt 6.8.3 + MinGW + mingw32-make (avoids Ninja sandbox limitation)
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

# 1. Project Root (2 levels up from tools/product)
$ProjectRoot = Split-Path (Split-Path $PSScriptRoot -Parent) -Parent
Set-Location $ProjectRoot

# 2. Hardcoded absolute paths (Qt 6.8.3 MinGW kit)
$CMakeExe    = "C:\Qt\Tools\CMake_64\bin\cmake.exe"
$MakeExe     = "C:\Qt\Tools\mingw1310_64\bin\mingw32-make.exe"
$Qt6CMake    = "C:\Qt\6.8.3\mingw_64\lib\cmake"
$MingwBin    = "C:\Qt\Tools\mingw1310_64\bin"
$BuildSubdir = Join-Path $ProjectRoot "build\pr-bh-fix-3"
$InstallDir  = Join-Path $ProjectRoot "build\pr-bh-fix-3\install"
$BuildType   = "RelWithDebInfo"

# 3. Validate prerequisites
$deps = @{ CMake = $CMakeExe; "MinGW Make" = $MakeExe; "Qt6 CMake" = "$Qt6CMake\Qt6\Qt6Config.cmake"; GCC = "$MingwBin\gcc.exe" }
$deps.GetEnumerator() | ForEach-Object {
    if (!(Test-Path $_.Value)) { Write-Error "[FAIL] Missing: $($_.Key) at $($_.Value)"; exit 1 }
    else { Write-Host "[OK] $($_.Key): $($_.Value)" }
}

# 4. Set PATH for subprocesses
$env:PATH = "$MingwBin;$env:PATH"

# 5. Action logic
$Action = "all"
if ($configure -and -not $build -and -not $install) { $Action = "configure" }
if ($build -and -not $configure -and -not $install) { $Action = "build" }
if ($install -and -not $configure -and -not $build) { $Action = "install" }
if ($clean) { if (Test-Path $BuildSubdir) { Remove-Item -Recurse -Force $BuildSubdir } }
if (!(Test-Path $BuildSubdir)) { New-Item -ItemType Directory -Path $BuildSubdir | Out-Null }

# Configure
if ($Action -in @("all", "configure")) {
    Write-Host "`n=== Configure ===" -ForegroundColor Cyan
    & $CMakeExe -S . -B $BuildSubdir -G "MinGW Makefiles" `
        "-DCMAKE_MAKE_PROGRAM=$MakeExe" `
        "-DCMAKE_BUILD_TYPE=$BuildType" `
        "-DCMAKE_PREFIX_PATH=$Qt6CMake" `
        "-DCMAKE_INSTALL_PREFIX=$InstallDir"
    if ($LASTEXITCODE -ne 0) { throw "Configure failed" }
}

# Build
if ($Action -in @("all", "build")) {
    Write-Host "`n=== Build ===" -ForegroundColor Cyan
    & $CMakeExe --build $BuildSubdir --config $BuildType --parallel $j
    if ($LASTEXITCODE -ne 0) { throw "Build failed" }
}

# Install
if ($Action -in @("all", "install")) {
    Write-Host "`n=== Install ===" -ForegroundColor Cyan
    & $CMakeExe --install $BuildSubdir --prefix $InstallDir
    if ($LASTEXITCODE -ne 0) { throw "Install failed" }
}

# Smoke
if ($Action -eq "all" -or $smoke) {
    Write-Host "`n=== Smoke Test ===" -ForegroundColor Cyan
    $ok = $true
    foreach ($exe in @("SCADADesigner.exe", "SCADARuntime.exe")) {
        $p = Join-Path $InstallDir "bin\$exe"
        if (Test-Path $p) { Write-Host "[PASS] $exe" } else { Write-Host "[FAIL] $exe"; $ok = $false }
    }
    if (!$ok) { throw "Smoke test failed" }
    Write-Host "=== Smoke Test Passed ===" -ForegroundColor Green
}

Write-Host "`n=== Local Build Complete ===" -ForegroundColor Green
