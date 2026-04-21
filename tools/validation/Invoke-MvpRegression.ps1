param(
    [string]$InstallRoot = "build/local-dev/install",
    [string]$ProjectPath = "examples/projects/regression/mvp-configuration-loop.huayan.json",
    [int]$DurationSeconds = 2
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

& (Join-Path $PSScriptRoot "regression/Invoke-MvpRegression.ps1") `
    -InstallRoot $InstallRoot `
    -ProjectPath $ProjectPath `
    -DurationSeconds $DurationSeconds
