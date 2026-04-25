<#
.SYNOPSIS
    Windows 部署布局强验收脚本
.DESCRIPTION
    检查 install 目录和 package 解压后的关键部署文件：
    - qt.conf
    - plugins/platforms/qwindows.dll
    - qml/QtQuick 模块
.PARAMETER InstallRoot
    安装根目录，默认 build/install
.PARAMETER PackageRoot
    构建根目录（包含 ZIP 包），默认 build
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
# 1. Install 目录检查
# ============================================================
Write-Host "--- Install Directory Checks ---" -ForegroundColor Yellow

# 1.1 qt.conf
Check-Step -Name "install/bin/qt.conf 存在" -Block {
    $path = Join-Path $resolvedInstallRoot "bin/qt.conf"
    if (-not (Test-Path $path)) { throw "文件不存在: $path" }
}

# 1.2 qwindows.dll
Check-Step -Name "install/plugins/platforms/qwindows.dll 存在" -Block {
    $path = Join-Path $resolvedInstallRoot "plugins/platforms/qwindows.dll"
    if (-not (Test-Path $path)) { throw "文件不存在: $path" }
}

# 1.3 QtQuick 根目录
Check-Step -Name "install/bin/qml/QtQuick 存在" -Block {
    $path = Join-Path $resolvedInstallRoot "bin/qml/QtQuick"
    if (-not (Test-Path $path)) { throw "目录不存在: $path" }
}

# 1.4 QtQuick.Controls
Check-Step -Name "install/bin/qml/QtQuick/Controls 存在" -Block {
    $path = Join-Path $resolvedInstallRoot "bin/qml/QtQuick/Controls"
    if (-not (Test-Path $path)) { throw "目录不存在: $path" }
}

# 1.5 QtQuick.Layouts
Check-Step -Name "install/bin/qml/QtQuick/Layouts 存在" -Block {
    $path = Join-Path $resolvedInstallRoot "bin/qml/QtQuick/Layouts"
    if (-not (Test-Path $path)) { throw "目录不存在: $path" }
}

# 1.6 QtQuick.Window
Check-Step -Name "install/bin/qml/QtQuick/Window 存在" -Block {
    $path = Join-Path $resolvedInstallRoot "bin/qml/QtQuick/Window"
    if (-not (Test-Path $path)) { throw "目录不存在: $path" }
}

# ============================================================
# 2. Package 解压检查
# ============================================================
Write-Host ""
Write-Host "--- Package Directory Checks ---" -ForegroundColor Yellow

$packageFile = Get-ChildItem -Path $resolvedPackageRoot -Filter "*.zip" | Sort-Object LastWriteTime -Descending | Select-Object -First 1

if (-not $packageFile) {
    Write-Host "[SKIP] 未找到 ZIP 包，跳过 package 检查" -ForegroundColor Yellow
    $checks += [pscustomobject]@{ Category = "package"; Note = "No ZIP found" }
} else {
    $checkRoot = Join-Path $resolvedPackageRoot "package-layout-check"
    if (Test-Path $checkRoot) {
        Remove-Item $checkRoot -Recurse -Force
    }
    Expand-Archive -Path $packageFile.FullName -DestinationPath $checkRoot -Force
    $packageRoot = Get-ChildItem -Path $checkRoot -Directory | Select-Object -First 1

    if (-not $packageRoot) {
        Write-Host "[FAIL] 无法找到解压后的根目录" -ForegroundColor Red
        $failed++
    } else {
        $packageRootPath = $packageRoot.FullName

        # 2.1 package qt.conf
        Check-Step -Name "package/bin/qt.conf 存在" -Block {
            $path = Join-Path $packageRootPath "bin/qt.conf"
            if (-not (Test-Path $path)) { throw "文件不存在: $path" }
        }

        # 2.2 package qwindows.dll
        Check-Step -Name "package/plugins/platforms/qwindows.dll 存在" -Block {
            $path = Join-Path $packageRootPath "plugins/platforms/qwindows.dll"
            if (-not (Test-Path $path)) { throw "文件不存在: $path" }
        }

        # 2.3 package QtQuick 根目录
        Check-Step -Name "package/bin/qml/QtQuick 存在" -Block {
            $path = Join-Path $packageRootPath "bin/qml/QtQuick"
            if (-not (Test-Path $path)) { throw "目录不存在: $path" }
        }

        # 2.4 package QtQuick.Controls
        Check-Step -Name "package/bin/qml/QtQuick/Controls 存在" -Block {
            $path = Join-Path $packageRootPath "bin/qml/QtQuick/Controls"
            if (-not (Test-Path $path)) { throw "目录不存在: $path" }
        }

        # 2.5 package QtQuick.Layouts
        Check-Step -Name "package/bin/qml/QtQuick/Layouts 存在" -Block {
            $path = Join-Path $packageRootPath "bin/qml/QtQuick/Layouts"
            if (-not (Test-Path $path)) { throw "目录不存在: $path" }
        }

        # 2.6 package QtQuick.Window
        Check-Step -Name "package/bin/qml/QtQuick/Window 存在" -Block {
            $path = Join-Path $packageRootPath "bin/qml/QtQuick/Window"
            if (-not (Test-Path $path)) { throw "目录不存在: $path" }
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
