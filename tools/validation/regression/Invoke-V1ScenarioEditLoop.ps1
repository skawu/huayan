param(
    [string]$InstallRoot = "build/install",
    [string]$ScenarioPath = "examples/projects/v1/scenarios/pump-station-monitoring.huayan.json",
    [string]$OutputProjectPath = "",
    [int]$DurationSeconds = 2
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

. (Join-Path $PSScriptRoot "..\core\Common.ps1")

$repoRoot = Resolve-HuayanRoot
$resolvedScenarioPath = (Resolve-Path (Join-Path $repoRoot $ScenarioPath)).Path

if ([string]::IsNullOrWhiteSpace($OutputProjectPath)) {
    $scenarioName = [System.IO.Path]::GetFileNameWithoutExtension($resolvedScenarioPath)
    $OutputProjectPath = "build/loop/$scenarioName-edited.huayan.json"
}

$resolvedOutputProjectPath = Join-Path $repoRoot $OutputProjectPath
$resolvedOutputDirectory = Split-Path -Parent $resolvedOutputProjectPath
if (!(Test-Path $resolvedOutputDirectory)) {
    New-Item -ItemType Directory -Path $resolvedOutputDirectory -Force | Out-Null
}

$loopResult = & (Join-Path $PSScriptRoot "Invoke-ProjectOpenSaveRuntimeLoop.ps1") `
    -InstallRoot $InstallRoot `
    -SourceProjectPath $ScenarioPath `
    -OutputProjectPath $OutputProjectPath `
    -DurationSeconds $DurationSeconds | ConvertFrom-Json

$savedProjectPath = [string]$loopResult.SavedProjectPath
$runtimeAlive = [bool]$loopResult.Runtime.AliveAfterWait
$savedCheck = $loopResult.SavedProjectCheck

$passed = (
    (Test-Path $savedProjectPath) -and
    [bool]$savedCheck.HasPages -and
    [bool]$savedCheck.HasItems -and
    [bool]$savedCheck.HasTags -and
    [bool]$savedCheck.HasBindingModels -and
    [bool]$savedCheck.HasActionModels -and
    $runtimeAlive
)

$summary = [pscustomobject]@{
    ScenarioPath = $resolvedScenarioPath
    SavedProjectPath = $savedProjectPath
    RuntimeAliveAfterWait = $runtimeAlive
    HasPages = [bool]$savedCheck.HasPages
    HasItems = [bool]$savedCheck.HasItems
    HasTags = [bool]$savedCheck.HasTags
    HasBindingModels = [bool]$savedCheck.HasBindingModels
    HasActionModels = [bool]$savedCheck.HasActionModels
    BindingModelCount = [int]$savedCheck.BindingModelCount
    ActionModelCount = [int]$savedCheck.ActionModelCount
    Passed = $passed
}

[pscustomobject]@{
    Summary = $summary
    LoopResult = $loopResult
} | ConvertTo-Json -Depth 8

if (-not $passed) {
    exit 1
}
