param(
    [string]$InstallRoot = "build/install",
    [string]$BaselineProject = "examples/projects/v1/huayan-v1-baseline.huayan.json",
    [string]$ScenarioRoot = "examples/projects/v1/scenarios",
    [int]$DurationSeconds = 2
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

. (Join-Path $PSScriptRoot "..\core\Common.ps1")

$repoRoot = Resolve-HuayanRoot
$scenarioDirectory = Resolve-Path (Join-Path $repoRoot $ScenarioRoot)

$scenarioFiles = Get-ChildItem -Path $scenarioDirectory -Filter "*.huayan.json" -File | Sort-Object Name
if ($scenarioFiles.Count -lt 5) {
    throw "V1 场景样例不足 5 个：$($scenarioFiles.Count)"
}

$projectPaths = @($BaselineProject)
foreach ($scenario in $scenarioFiles) {
    $projectPaths += "examples/projects/v1/scenarios/$($scenario.Name)"
}

function Get-ProjectSummary {
    param(
        [Parameter(Mandatory = $true)]
        [string]$RelativeProjectPath
    )

    $absolutePath = Resolve-Path (Join-Path $repoRoot $RelativeProjectPath)
    $projectJson = Get-Content -Path $absolutePath -Raw -Encoding UTF8 | ConvertFrom-Json
    $projectModel = if ($null -ne $projectJson.project) { $projectJson.project } else { $projectJson }

    $itemCount = 0
    $bindingCount = 0
    $actionCount = 0
    foreach ($page in @($projectModel.pages)) {
        foreach ($item in @($page.items)) {
            $itemCount++
            $bindingCount += @($item.bindingModels).Count
            $actionCount += @($item.actionModels).Count
        }
    }

    return [pscustomobject]@{
        RelativePath = $RelativeProjectPath
        PageCount = @($projectModel.pages).Count
        ItemCount = $itemCount
        BindingCount = $bindingCount
        ActionCount = $actionCount
    }
}

$results = @()
$failed = $false

foreach ($relativePath in $projectPaths) {
    $summary = Get-ProjectSummary -RelativeProjectPath $relativePath
    $runtimeResult = & (Join-Path $PSScriptRoot "..\smoke\Invoke-RuntimeSmoke.ps1") `
        -InstallRoot $InstallRoot `
        -ProjectPath $relativePath `
        -DurationSeconds $DurationSeconds | ConvertFrom-Json

    $projectPass = [bool]$runtimeResult.AliveAfterWait

    if ($summary.RelativePath -like "examples/projects/v1/scenarios/*") {
        if ($summary.ItemCount -lt 5 -or $summary.BindingCount -lt 3 -or $summary.ActionCount -lt 1) {
            $projectPass = $false
        }
    }

    if (-not $projectPass) {
        $failed = $true
    }

    $results += [pscustomobject]@{
        Project = $relativePath
        RuntimeAlive = [bool]$runtimeResult.AliveAfterWait
        StdErr = [string]$runtimeResult.StdErr
        PageCount = $summary.PageCount
        ItemCount = $summary.ItemCount
        BindingCount = $summary.BindingCount
        ActionCount = $summary.ActionCount
        Passed = $projectPass
    }
}

$summary = [pscustomobject]@{
    TotalProjects = $results.Count
    ScenarioProjects = $scenarioFiles.Count
    PassedProjects = @($results | Where-Object { $_.Passed }).Count
    FailedProjects = @($results | Where-Object { -not $_.Passed }).Count
    Passed = (-not $failed)
}

[pscustomobject]@{
    Summary = $summary
    Results = $results
} | ConvertTo-Json -Depth 6

if ($failed) {
    exit 1
}
