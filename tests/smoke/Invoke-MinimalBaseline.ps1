param(
    [string]$InstallRoot = "build/install",
    [string]$ProjectPath = "examples/projects/v1/huayan-v1-baseline.huayan.json",
    [int]$DurationSeconds = 2
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path

& (Join-Path $repoRoot "tools/validation/smoke/Invoke-DesignerSmoke.ps1") `
    -InstallRoot $InstallRoot `
    -DurationSeconds $DurationSeconds | Out-Null

& (Join-Path $repoRoot "tools/validation/smoke/Invoke-RuntimeSmoke.ps1") `
    -InstallRoot $InstallRoot `
    -DurationSeconds $DurationSeconds | Out-Null

& (Join-Path $repoRoot "tools/validation/smoke/Invoke-RuntimeSmoke.ps1") `
    -InstallRoot $InstallRoot `
    -ProjectPath $ProjectPath `
    -DurationSeconds $DurationSeconds
