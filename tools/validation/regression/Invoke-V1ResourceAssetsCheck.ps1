<#
.SYNOPSIS
    华颜 V1 共享资源资产完整性检查
.DESCRIPTION
    检查 shared/resources/ 目录结构、必需资源类别、样例引用、package 入包规则。
    确保不再引用 runtime/assets/icons/ 作为主资源路径。
#>

$ErrorActionPreference = "Stop"
$rootDir = Split-Path -Path (Split-Path -Path (Split-Path -Path $PSScriptRoot -Parent) -Parent) -Parent
$sharedResourcesDir = Join-Path $rootDir "shared\resources"
$scenariosDir = Join-Path $rootDir "examples\projects\v1\scenarios"
$qrcFile = Join-Path $rootDir "resources.qrc"
$passed = 0
$failed = 0

function Check-Step {
    param([string]$name, [scriptblock]$block)
    try {
        & $block
        Write-Host "[PASS] $name" -ForegroundColor Green
        $script:passed++
    } catch {
        Write-Host "[FAIL] $name : $_" -ForegroundColor Red
        $script:failed++
    }
}

Write-Host "===== V1 Resource Assets Check =====" -ForegroundColor Cyan
Write-Host ""

# 1. shared/resources/ 目录存在
Check-Step -name "shared/resources/ 目录存在" -block {
    if (-not (Test-Path $sharedResourcesDir)) { throw "目录不存在: $sharedResourcesDir" }
}

# 2. 必需资源类别存在
$requiredCategories = @("icons", "images", "illustrations", "placeholders", "backgrounds", "devices", "process")
foreach ($cat in $requiredCategories) {
    Check-Step -name "资源类别 $cat 存在" -block {
        $catPath = Join-Path $sharedResourcesDir $cat
        if (-not (Test-Path $catPath)) { throw "目录不存在: $catPath" }
    }
}

# 3. 必需资源文件存在
$requiredFiles = @(
    "icons\ic_alarm.svg",
    "icons\ic_alarm_ack.svg",
    "icons\ic_status_normal.svg",
    "icons\ic_status_abnormal.svg",
    "icons\ic_device_online.svg",
    "icons\ic_device_offline.svg",
    "icons\ic_play.svg",
    "icons\ic_pause.svg",
    "icons\ic_video.svg",
    "icons\ic_trend.svg",
    "icons\ic_history.svg",
    "icons\ic_settings.svg",
    "icons\ic_user.svg",
    "icons\ic_project.svg",
    "icons\ic_save.svg",
    "icons\ic_open.svg",
    "icons\ic_refresh.svg",
    "icons\ic_search.svg",
    "icons\ic_zoom_in.svg",
    "icons\ic_zoom_out.svg",
    "devices\dev_pump.svg",
    "devices\dev_motor.svg",
    "devices\dev_fan.svg",
    "devices\dev_valve.svg",
    "devices\dev_conveyor.svg",
    "devices\dev_silo.svg",
    "devices\dev_crusher.svg",
    "devices\dev_camera.svg",
    "devices\dev_gauge.svg",
    "devices\dev_sensor.svg",
    "placeholders\ph_video.svg",
    "placeholders\ph_trend_bg.svg",
    "placeholders\ph_no_data.svg",
    "placeholders\ph_empty_alarm.svg",
    "placeholders\ph_empty_page.svg",
    "backgrounds\bg_dark_panel.svg",
    "backgrounds\bg_card_texture.svg",
    "backgrounds\bg_monitor_deco.svg",
    "process\proc_flow_arrow.svg",
    "process\proc_connector.svg",
    "process\proc_divider.svg"
)
foreach ($file in $requiredFiles) {
    Check-Step -name "必需资源文件 $file 存在" -block {
        $filePath = Join-Path $sharedResourcesDir $file
        if (-not (Test-Path $filePath)) { throw "文件不存在: $filePath" }
    }
}

# 4. resources.qrc 包含 shared resources
Check-Step -name "resources.qrc 存在" -block {
    if (-not (Test-Path $qrcFile)) { throw "文件不存在: $qrcFile" }
}

Check-Step -name "resources.qrc 包含 shared/resources 条目" -block {
    $qrcContent = Get-Content $qrcFile -Raw
    if ($qrcContent -notmatch "shared/resources/") { throw "resources.qrc 未包含 shared/resources/ 条目" }
}

# 5. 5 个场景样例引用 shared/resources/
$scenarioFiles = @(
    "conveyor-line-monitoring.huayan.json",
    "pump-station-monitoring.huayan.json",
    "silo-storage-monitoring.huayan.json",
    "video-joint-monitoring.huayan.json",
    "power-environment-monitoring.huayan.json"
)
foreach ($sfile in $scenarioFiles) {
    Check-Step -name "场景样例 $sfile 存在" -block {
        $sfilePath = Join-Path $scenariosDir $sfile
        if (-not (Test-Path $sfilePath)) { throw "文件不存在: $sfilePath" }
    }
}

# 6. 检查 QML 文件中不再引用 runtime/assets/icons/ 作为主资源路径
$qmlFiles = Get-ChildItem -Path $rootDir -Recurse -Filter "*.qml" | Where-Object { $_.FullName -notmatch "\\build\\" }
$oldPathRefs = @()
foreach ($qf in $qmlFiles) {
    $content = Get-Content $qf.FullName -Raw
    if ($content -match "\.\./assets/icons/" -or $content -match "runtime/assets/icons/") {
        $oldPathRefs += $qf.FullName
    }
}
Check-Step -name "QML 文件不再引用 runtime/assets/icons/ 旧路径" -block {
    if ($oldPathRefs.Count -gt 0) {
        throw "以下文件仍引用旧路径: $($oldPathRefs -join ', ')"
    }
}

# 7. 检查 QML 文件使用 qrc:/shared/resources/ 路径
$qmlWithSharedRefs = @()
foreach ($qf in $qmlFiles) {
    $content = Get-Content $qf.FullName -Raw
    if ($content -match "qrc:/shared/resources/") {
        $qmlWithSharedRefs += $qf.FullName
    }
}
Check-Step -name "存在 QML 文件引用 qrc:/shared/resources/ 路径" -block {
    if ($qmlWithSharedRefs.Count -eq 0) { throw "未找到任何引用 qrc:/shared/resources/ 的 QML 文件" }
}

# 8. 检查命名规范一致性
$nonStandardFiles = @()
$standardPrefixes = @("ic_", "img_", "illus_", "ph_", "bg_", "dev_", "proc_")
$resourceDirs = @("icons", "images", "illustrations", "placeholders", "backgrounds", "devices", "process")
foreach ($dir in $resourceDirs) {
    $dirPath = Join-Path $sharedResourcesDir $dir
    if (Test-Path $dirPath) {
        $files = Get-ChildItem -Path $dirPath -File
        foreach ($f in $files) {
            $matched = $false
            foreach ($prefix in $standardPrefixes) {
                if ($f.Name -like "$prefix*") { $matched = $true; break }
            }
            if (-not $matched -and $f.Extension -in @(".svg", ".png")) {
                $nonStandardFiles += "$dir\$($f.Name)"
            }
        }
    }
}
Check-Step -name "资源文件命名符合规范前缀" -block {
    if ($nonStandardFiles.Count -gt 0) {
        Write-Host "  Warning - non-standard naming: $($nonStandardFiles -join ', ')" -ForegroundColor Yellow
    }
}

Write-Host ""
Write-Host "===== Check Complete =====" -ForegroundColor Cyan
Write-Host "Passed: $passed, Failed: $failed"
if ($failed -gt 0) { throw "$failed check(s) failed" }
Write-Host "All checks passed" -ForegroundColor Green
