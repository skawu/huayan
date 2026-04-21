param(
    [string]$InstallRoot = "build/local-dev/install",
    [string]$ProjectPath = "examples/projects/regression/mvp-configuration-loop.huayan.json",
    [int]$DurationSeconds = 2
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$designerResult = & (Join-Path $PSScriptRoot "..\smoke\Invoke-DesignerSmoke.ps1") `
    -InstallRoot $InstallRoot `
    -DurationSeconds $DurationSeconds | ConvertFrom-Json

$runtimeResult = & (Join-Path $PSScriptRoot "..\smoke\Invoke-RuntimeSmoke.ps1") `
    -InstallRoot $InstallRoot `
    -ProjectPath $ProjectPath `
    -DurationSeconds $DurationSeconds | ConvertFrom-Json

$loopResult = & (Join-Path $PSScriptRoot "Invoke-MvpConfigurationLoop.ps1") `
    -InstallRoot $InstallRoot `
    -DurationSeconds $DurationSeconds | ConvertFrom-Json

[pscustomobject]@{
    InstallRoot = $InstallRoot
    ProjectPath = $ProjectPath
    DesignerSmoke = $designerResult
    RuntimeSmoke = $runtimeResult
    Regression = $loopResult
    Summary = [pscustomobject]@{
        DesignerAlive = [bool]$designerResult.AliveAfterWait
        RuntimeAlive = [bool]$runtimeResult.AliveAfterWait
        RegressionDesignerCompleted = ((Test-Path $loopResult.ProjectPath) -and [string]::IsNullOrEmpty([string]$loopResult.Designer.StdErr))
        RegressionRuntimeAlive = [bool]$loopResult.Runtime.AliveAfterWait
        RegressionProjectPath = [string]$loopResult.ProjectPath
    }
} | ConvertTo-Json -Depth 8
