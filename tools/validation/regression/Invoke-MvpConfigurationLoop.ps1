param(
    [string]$InstallRoot = "build/pr-bc-check/install",
    [string]$OutputProjectPath = "",
    [int]$DurationSeconds = 2
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

. (Join-Path $PSScriptRoot "..\core\Common.ps1")

$repoRoot = Resolve-HuayanRoot
$resolvedInstallRoot = (Resolve-Path (Join-Path $repoRoot $InstallRoot)).Path
$designerExe = Join-Path $resolvedInstallRoot "bin/SCADADesigner.exe"
$runtimeExe = Join-Path $resolvedInstallRoot "bin/SCADARuntime.exe"

if ([string]::IsNullOrWhiteSpace($OutputProjectPath)) {
    $buildRoot = Split-Path -Parent $resolvedInstallRoot
    $resolvedOutputProjectPath = Join-Path $buildRoot "loop\\mvp-configuration-loop.generated.huayan.json"
} else {
    $resolvedOutputProjectPath = Join-Path $repoRoot $OutputProjectPath
}

$resolvedOutputDirectory = Split-Path -Parent $resolvedOutputProjectPath
if (!(Test-Path $resolvedOutputDirectory)) {
    New-Item -ItemType Directory -Path $resolvedOutputDirectory -Force | Out-Null
}

$designerResult = Invoke-ShortProcess `
    -FilePath $designerExe `
    -ArgumentList @(
        "--automation-save", $resolvedOutputProjectPath,
        "--automation-template", "video-p0",
        "--automation-component", "IndustrialStatusCard",
        "--automation-field", "title",
        "--automation-value", "MVP 回归状态卡",
        "--automation-binding-property", "value",
        "--automation-binding-tag", "pressure",
        "--automation-action-trigger", "valueChanged",
        "--automation-action-type", "writeTag",
        "--automation-action-target", "pressure",
        "--automation-action-value", "88.6"
    ) `
    -WorkingDirectory $resolvedInstallRoot `
    -DurationSeconds $DurationSeconds `
    -EnvironmentMap @{ QT_QUICK_CONTROLS_STYLE = "Basic" }

if (-not (Test-Path $resolvedOutputProjectPath)) {
    throw "Designer 自动化未生成工程文件：$resolvedOutputProjectPath"
}

$runtimeResult = Invoke-ShortProcess `
    -FilePath $runtimeExe `
    -ArgumentList @("--project", $resolvedOutputProjectPath) `
    -WorkingDirectory $resolvedInstallRoot `
    -DurationSeconds $DurationSeconds `
    -EnvironmentMap @{ QT_QUICK_CONTROLS_STYLE = "Basic" }

[pscustomobject]@{
    ProjectPath = $resolvedOutputProjectPath
    Designer = $designerResult
    Runtime = $runtimeResult
} | ConvertTo-Json -Depth 6
