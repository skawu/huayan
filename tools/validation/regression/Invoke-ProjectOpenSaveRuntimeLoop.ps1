param(
    [string]$InstallRoot = "build/install",
    [string]$SourceProjectPath = "examples/projects/v1/huayan-v1-baseline.huayan.json",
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
$resolvedSourceProjectPath = (Resolve-Path (Join-Path $repoRoot $SourceProjectPath)).Path

if ([string]::IsNullOrWhiteSpace($OutputProjectPath)) {
    $buildRoot = Split-Path -Parent $resolvedInstallRoot
    $resolvedOutputProjectPath = Join-Path $buildRoot "loop\\v1-open-save-runtime-loop.huayan.json"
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
        "--automation-open", $resolvedSourceProjectPath,
        "--automation-save", $resolvedOutputProjectPath
    ) `
    -WorkingDirectory $resolvedInstallRoot `
    -DurationSeconds $DurationSeconds `
    -EnvironmentMap @{ QT_QUICK_CONTROLS_STYLE = "Basic" }

if (-not (Test-Path $resolvedOutputProjectPath)) {
    throw "Designer 打开并保存后未生成工程文件：$resolvedOutputProjectPath"
}

$jsonText = Get-Content $resolvedOutputProjectPath -Raw -Encoding UTF8
$projectDocument = $jsonText | ConvertFrom-Json
$project = $projectDocument.project
$pages = @($project.pages)
$items = @()
if ($pages.Count -gt 0) {
    $items = @($pages[0].items)
}
$bindingCount = 0
$actionCount = 0
foreach ($item in $items) {
    $bindingCount += @($item.bindingModels).Count
    $actionCount += @($item.actionModels).Count
}

$runtimeResult = Invoke-ShortProcess `
    -FilePath $runtimeExe `
    -ArgumentList @("--project", $resolvedOutputProjectPath) `
    -WorkingDirectory $resolvedInstallRoot `
    -DurationSeconds $DurationSeconds `
    -EnvironmentMap @{ QT_QUICK_CONTROLS_STYLE = "Basic"; QT_QPA_PLATFORM = "offscreen" }

[pscustomobject]@{
    SourceProjectPath = $resolvedSourceProjectPath
    SavedProjectPath = $resolvedOutputProjectPath
    Designer = $designerResult
    Runtime = $runtimeResult
    SavedProjectCheck = [pscustomobject]@{
        HasPages = ($pages.Count -gt 0)
        HasItems = ($items.Count -gt 0)
        HasTags = (@($project.tags).Count -gt 0)
        HasBindingModels = ($bindingCount -gt 0)
        HasActionModels = ($actionCount -gt 0)
        FirstPageItemCount = $items.Count
        BindingModelCount = $bindingCount
        ActionModelCount = $actionCount
    }
} | ConvertTo-Json -Depth 8
