param(
    [string]$InstallRoot = "build/install",
    [string]$ProjectPath = "examples/projects/v1/huayan-v1-baseline.huayan.json",
    [int]$DurationSeconds = 2
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

. (Join-Path $PSScriptRoot "..\core\Common.ps1")

$repoRoot = Resolve-HuayanRoot
$resolvedProjectPath = (Resolve-Path (Join-Path $repoRoot $ProjectPath)).Path

$projectJson = Get-Content -Path $resolvedProjectPath -Raw -Encoding UTF8 | ConvertFrom-Json
$projectModel = if ($null -ne $projectJson.project) { $projectJson.project } else { $projectJson }

$tagNameSet = @{}
foreach ($tag in @($projectModel.tags)) {
    if ($null -ne $tag.name -and $tag.name -ne "") {
        $tagNameSet[[string]$tag.name] = $true
    }
}

$bindingCount = 0
$bindingsUsingPath = 0
$drivenFieldCount = 0
$missingTagRefs = @()
$bindingDetails = @()

$visibleTargetProperties = @("title", "subtitle", "statusText", "value", "items", "visible")

foreach ($page in @($projectModel.pages)) {
    foreach ($item in @($page.items)) {
        foreach ($binding in @($item.bindingModels)) {
            if ($null -eq $binding -or $binding.enabled -eq $false) {
                continue
            }
            if ($binding.sourceType -ne "tag") {
                continue
            }

            $bindingCount++
            $sourceRef = [string]$binding.sourceRef
            $sourcePath = if ($binding.sourcePath) { [string]$binding.sourcePath } else { "value" }
            $targetProperty = [string]$binding.targetProperty

            if ($sourcePath -ne "value") {
                $bindingsUsingPath++
            }
            if ($visibleTargetProperties -contains $targetProperty) {
                $drivenFieldCount++
            }
            if ([string]::IsNullOrWhiteSpace($sourceRef) -or -not $tagNameSet.ContainsKey($sourceRef)) {
                $missingTagRefs += "$($page.id)/$($item.id):$targetProperty -> $sourceRef"
            }

            $bindingDetails += [pscustomobject]@{
                pageId = [string]$page.id
                itemId = [string]$item.id
                targetProperty = $targetProperty
                sourceRef = $sourceRef
                sourcePath = $sourcePath
            }
        }
    }
}

$runtimeSmoke = & (Join-Path $PSScriptRoot "..\smoke\Invoke-RuntimeSmoke.ps1") `
    -InstallRoot $InstallRoot `
    -ProjectPath $ProjectPath `
    -DurationSeconds $DurationSeconds | ConvertFrom-Json

$summary = [pscustomobject]@{
    BindingCount = $bindingCount
    BindingsUsingPath = $bindingsUsingPath
    DrivenFieldCount = $drivenFieldCount
    MissingTagRefCount = $missingTagRefs.Count
    RuntimeAlive = [bool]$runtimeSmoke.AliveAfterWait
    Passed = ($bindingCount -gt 0 -and $drivenFieldCount -gt 0 -and $missingTagRefs.Count -eq 0 -and [bool]$runtimeSmoke.AliveAfterWait)
}

[pscustomobject]@{
    ProjectPath = $resolvedProjectPath
    RuntimeSmoke = $runtimeSmoke
    Summary = $summary
    MissingTagRefs = $missingTagRefs
    BindingDetails = $bindingDetails
} | ConvertTo-Json -Depth 8

if (-not $summary.Passed) {
    exit 1
}
