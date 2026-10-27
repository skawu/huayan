param(
    [string]$InstallRoot = "build/install",
    [string]$SourceProjectPath = "examples/projects/pump-station-monitoring-canonical.hy",
    [string]$OutputProjectPath = "",
    [int]$DurationSeconds = 2
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

. (Join-Path $PSScriptRoot "..\core\Common.ps1")

$repoRoot = Resolve-HuayanRoot
$resolvedInstallRoot = (Resolve-Path (Join-Path $repoRoot $InstallRoot)).Path
$designerExe = Join-Path $resolvedInstallRoot "bin/HuayanDesigner.exe"
$runtimeExe = Join-Path $resolvedInstallRoot "bin/HuayanRuntime.exe"
$resolvedSourceProjectPath = (Resolve-Path (Join-Path $repoRoot $SourceProjectPath)).Path

if ([string]::IsNullOrWhiteSpace($OutputProjectPath)) {
    $buildRoot = Split-Path -Parent $resolvedInstallRoot
    $resolvedOutputProjectPath = Join-Path $buildRoot "loop\canonical-open-save-runtime-loop.hy"
} else {
    $resolvedOutputProjectPath = Join-Path $repoRoot $OutputProjectPath
}

$resolvedOutputDirectory = Split-Path -Parent $resolvedOutputProjectPath
if (!(Test-Path $resolvedOutputDirectory)) {
    New-Item -ItemType Directory -Path $resolvedOutputDirectory -Force | Out-Null
}

# #1177 端到端保真核对：Designer 打开 canonical 工程 → 保存 → Runtime 打开 → 退出/重开。
# 注：Runtime 为 canonical-only 摄取（legacy v1 会 fail-closed），故源必须为 canonical 工程。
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

# canonical 信封：{ schemaVersion, metadata, revision, content{...} }。
# content.presentation / content.data 本身是 JSON 文本字符串（opaque slot），需二次解析。
$jsonText = Get-Content $resolvedOutputProjectPath -Raw -Encoding UTF8
$projectDocument = $jsonText | ConvertFrom-Json
$content = $projectDocument.content
$presObj = ($content.presentation | ConvertFrom-Json)
$pages = @($presObj.pages)
$items = if ($pages.Count -gt 0) { @($pages[0].items) } else { @() }
$bindingCount = 0
$actionCount = 0
foreach ($item in $items) {
    $bindingCount += @($item.bindingModels).Count
    $actionCount += @($item.actionModels).Count
}
$dataObj = if ($content.data) { $content.data | ConvertFrom-Json } else { $null }
$tags = if ($dataObj -and $dataObj.tags) { @($dataObj.tags) } else { @() }

# Runtime 以同一 canonical 文档（ProjectDocument 为唯一 Authority）打开，验证摄取真实工程。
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
        SchemaVersion = $projectDocument.schemaVersion
        ProjectId = $projectDocument.metadata.id
        HasPages = ($pages.Count -gt 0)
        HasItems = ($items.Count -gt 0)
        HasTags = ($tags.Count -gt 0)
        TagNames = @($tags | ForEach-Object { $_.name })
        HasBindingModels = ($bindingCount -gt 0)
        HasActionModels = ($actionCount -gt 0)
        FirstPageItemCount = $items.Count
        BindingModelCount = $bindingCount
        ActionModelCount = $actionCount
    }
} | ConvertTo-Json -Depth 8
