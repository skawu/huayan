<#
.SYNOPSIS
    Windows deploy layout validation script
.DESCRIPTION
    Check install directory and package for key deployment files:
    - qt.conf
    - Qt core DLLs (Qt6Core.dll, Qt6Gui.dll, Qt6Qml.dll, Qt6Quick.dll, Qt6Network.dll)
    - plugins/platforms/qwindows.dll
    - qml/QtQuick modules (Controls, Layouts, Window)
.PARAMETER InstallRoot
    Install root directory, default build/install
.PARAMETER PackageRoot
    Build root directory (contains ZIP), default build
#>

param(
    [string]$InstallRoot = "build/install",
    [string]$PackageRoot = "build"
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

. (Join-Path $PSScriptRoot "..\core\Common.ps1")

$repoRoot = Resolve-HuayanRoot
$resolvedInstallRoot = (Resolve-Path (Join-Path $repoRoot $InstallRoot)).Path
$resolvedPackageRoot = (Resolve-Path (Join-Path $repoRoot $PackageRoot)).Path

$passed = 0
$failed = 0
$checks = @()

function Check-Step {
    param([string]$Name, [scriptblock]$Block)
    try {
        & $Block
        Write-Host "[PASS] $Name" -ForegroundColor Green
        $script:passed++
        return $true
    } catch {
        Write-Host "[FAIL] $Name : $_" -ForegroundColor Red
        $script:failed++
        return $false
    }
}

Write-Host "===== Windows Deploy Layout Check =====" -ForegroundColor Cyan
Write-Host "InstallRoot: $resolvedInstallRoot" -ForegroundColor Cyan
Write-Host "PackageRoot: $resolvedPackageRoot" -ForegroundColor Cyan
Write-Host ""

# ============================================================
# 1. Install directory checks (11 items)
# ============================================================
Write-Host "--- Install Directory Checks ---" -ForegroundColor Yellow

# 1.1 qt.conf
Check-Step -Name "install/bin/qt.conf exists" -Block {
    $path = Join-Path $resolvedInstallRoot "bin/qt.conf"
    if (-not (Test-Path $path)) { throw "File not found: $path" }
}

# 1.2 Qt6Core.dll
Check-Step -Name "install/bin/Qt6Core.dll exists" -Block {
    $path = Join-Path $resolvedInstallRoot "bin/Qt6Core.dll"
    if (-not (Test-Path $path)) { throw "File not found: $path" }
}

# 1.3 Qt6Gui.dll
Check-Step -Name "install/bin/Qt6Gui.dll exists" -Block {
    $path = Join-Path $resolvedInstallRoot "bin/Qt6Gui.dll"
    if (-not (Test-Path $path)) { throw "File not found: $path" }
}

# 1.4 Qt6Qml.dll (blocking for startup)
Check-Step -Name "install/bin/Qt6Qml.dll exists" -Block {
    $path = Join-Path $resolvedInstallRoot "bin/Qt6Qml.dll"
    if (-not (Test-Path $path)) { throw "-- missing Qt6Qml.dll causes Designer/Runtime startup failure: $path" }
}

# 1.5 Qt6Quick.dll
Check-Step -Name "install/bin/Qt6Quick.dll exists" -Block {
    $path = Join-Path $resolvedInstallRoot "bin/Qt6Quick.dll"
    if (-not (Test-Path $path)) { throw "File not found: $path" }
}

# 1.6 Qt6Network.dll
Check-Step -Name "install/bin/Qt6Network.dll exists" -Block {
    $path = Join-Path $resolvedInstallRoot "bin/Qt6Network.dll"
    if (-not (Test-Path $path)) { throw "File not found: $path" }
}

# 1.7 qwindows.dll (platform plugin)
Check-Step -Name "install/bin/platforms/qwindows.dll exists" -Block {
    $path = Join-Path $resolvedInstallRoot "bin/platforms/qwindows.dll"
    if (-not (Test-Path $path)) { throw "File not found: $path" }
}

# 1.8 QtQuick root
Check-Step -Name "install/bin/qml/QtQuick exists" -Block {
    $path = Join-Path $resolvedInstallRoot "bin/qml/QtQuick"
    if (-not (Test-Path $path)) { throw "Directory not found: $path" }
}

# 1.9 QtQuick.Controls
Check-Step -Name "install/bin/qml/QtQuick/Controls exists" -Block {
    $path = Join-Path $resolvedInstallRoot "bin/qml/QtQuick/Controls"
    if (-not (Test-Path $path)) { throw "Directory not found: $path" }
}

# 1.10 QtQuick.Layouts
Check-Step -Name "install/bin/qml/QtQuick/Layouts exists" -Block {
    $path = Join-Path $resolvedInstallRoot "bin/qml/QtQuick/Layouts"
    if (-not (Test-Path $path)) { throw "Directory not found: $path" }
}

# 1.11 QtQuick.Window
Check-Step -Name "install/bin/qml/QtQuick/Window exists" -Block {
    $path = Join-Path $resolvedInstallRoot "bin/qml/QtQuick/Window"
    if (-not (Test-Path $path)) { throw "Directory not found: $path" }
}

# ============================================================
# 2. Package extraction checks (11 items)
# ============================================================
Write-Host ""
Write-Host "--- Package Directory Checks ---" -ForegroundColor Yellow

$packageFile = Get-ChildItem -Path $resolvedPackageRoot -Filter "*.zip" | Sort-Object LastWriteTime -Descending | Select-Object -First 1

if (-not $packageFile) {
    Write-Host "[SKIP] No ZIP package found, skipping package checks" -ForegroundColor Yellow
    $checks += [pscustomobject]@{ Category = "package"; Note = "No ZIP found" }
} else {
    $checkRoot = Join-Path $resolvedPackageRoot "package-layout-check"
    if (Test-Path $checkRoot) {
        Remove-Item $checkRoot -Recurse -Force
    }
    Expand-Archive -Path $packageFile.FullName -DestinationPath $checkRoot -Force
    # ZIP is packaged from install root directly, so checkRoot IS the package root
    $packageRootPath = $checkRoot

    if (-not (Test-Path (Join-Path $packageRootPath "bin"))) {
        Write-Host "[SKIP] Extracted ZIP structure unexpected, no bin/ found" -ForegroundColor Yellow
        $checks += [pscustomobject]@{ Category = "package"; Note = "Unexpected ZIP structure" }
    } else {
        Write-Host "  Extracted at: $packageRootPath" -ForegroundColor Gray
        $dirs = Get-ChildItem -Path $packageRootPath -Directory
        foreach ($d in $dirs) { Write-Host "    Found: $($d.Name)/" -ForegroundColor Gray }
        $packageBin = Join-Path $packageRootPath "bin"
        $packageQml = Join-Path $packageRootPath "qml"

        # 2.1 package qt.conf
        Check-Step -Name "package/bin/qt.conf exists" -Block {
            $path = Join-Path $packageRootPath "bin/qt.conf"
            if (-not (Test-Path $path)) { throw "File not found: $path" }
        }

        # 2.2 package Qt6Core.dll
        Check-Step -Name "package/bin/Qt6Core.dll exists" -Block {
            $path = Join-Path $packageRootPath "bin/Qt6Core.dll"
            if (-not (Test-Path $path)) { throw "File not found: $path" }
        }

        # 2.3 package Qt6Gui.dll
        Check-Step -Name "package/bin/Qt6Gui.dll exists" -Block {
            $path = Join-Path $packageRootPath "bin/Qt6Gui.dll"
            if (-not (Test-Path $path)) { throw "File not found: $path" }
        }

        # 2.4 package Qt6Qml.dll (blocking for startup)
        Check-Step -Name "package/bin/Qt6Qml.dll exists" -Block {
            $path = Join-Path $packageRootPath "bin/Qt6Qml.dll"
            if (-not (Test-Path $path)) { throw "-- missing Qt6Qml.dll causes Designer/Runtime startup failure: $path" }
        }

        # 2.5 package Qt6Quick.dll
        Check-Step -Name "package/bin/Qt6Quick.dll exists" -Block {
            $path = Join-Path $packageRootPath "bin/Qt6Quick.dll"
            if (-not (Test-Path $path)) { throw "File not found: $path" }
        }

        # 2.6 package Qt6Network.dll
        Check-Step -Name "package/bin/Qt6Network.dll exists" -Block {
            $path = Join-Path $packageRootPath "bin/Qt6Network.dll"
            if (-not (Test-Path $path)) { throw "File not found: $path" }
        }

        # 2.7 package qwindows.dll
        Check-Step -Name "package/bin/platforms/qwindows.dll exists" -Block {
            $path = Join-Path $packageRootPath "bin/platforms/qwindows.dll"
            if (-not (Test-Path $path)) { throw "File not found: $path" }
        }

        # 2.8 package QtQuick root
        Check-Step -Name "package/bin/qml/QtQuick exists" -Block {
            $path = Join-Path $packageRootPath "bin/qml/QtQuick"
            if (-not (Test-Path $path)) { throw "Directory not found: $path" }
        }

        # 2.9 package QtQuick.Controls
        Check-Step -Name "package/bin/qml/QtQuick/Controls exists" -Block {
            $path = Join-Path $packageRootPath "bin/qml/QtQuick/Controls"
            if (-not (Test-Path $path)) { throw "Directory not found: $path" }
        }

        # 2.10 package QtQuick.Layouts
        Check-Step -Name "package/bin/qml/QtQuick/Layouts exists" -Block {
            $path = Join-Path $packageRootPath "bin/qml/QtQuick/Layouts"
            if (-not (Test-Path $path)) { throw "Directory not found: $path" }
        }

        # 2.11 package QtQuick.Window
        Check-Step -Name "package/bin/qml/QtQuick/Window exists" -Block {
            $path = Join-Path $packageRootPath "bin/qml/QtQuick/Window"
            if (-not (Test-Path $path)) { throw "Directory not found: $path" }
        }
    }

    # Cleanup
    if (Test-Path $checkRoot) {
        Remove-Item $checkRoot -Recurse -Force
    }
}

# ============================================================
# 3. Summary
# ============================================================
Write-Host ""
Write-Host "===== Check Complete =====" -ForegroundColor Cyan
Write-Host "Passed: $passed, Failed: $failed"

$summary = [pscustomobject]@{
    Passed = ($failed -eq 0)
    PassedCount = $passed
    FailedCount = $failed
}

[pscustomobject]@{
    Summary = $summary
    InstallRoot = $resolvedInstallRoot
    PackageRoot = $resolvedPackageRoot
} | ConvertTo-Json -Depth 4

if ($failed -gt 0) {
    throw "$failed check(s) failed"
}
Write-Host "All checks passed" -ForegroundColor Green
