param(
    [string]$InstallRoot = "build/local-dev/install",
    [string]$ProjectPath = "examples/projects/regression/mvp-configuration-loop.huayan.json",
    [int]$DurationSeconds = 2
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

. (Join-Path $PSScriptRoot "..\core\Common.ps1")

$repoRoot = Resolve-HuayanRoot
$resolvedInstallRoot = (Resolve-Path (Join-Path $repoRoot $InstallRoot)).Path
$runtimeExe = Join-Path $resolvedInstallRoot "bin/SCADARuntime.exe"
$resolvedProjectPath = (Resolve-Path (Join-Path $repoRoot $ProjectPath)).Path

if (-not (Test-Path $runtimeExe)) {
    throw "未找到 Runtime 可执行文件：$runtimeExe"
}

$result = Invoke-ShortProcess `
    -FilePath $runtimeExe `
    -ArgumentList @("--project", $resolvedProjectPath) `
    -WorkingDirectory $resolvedInstallRoot `
    -DurationSeconds $DurationSeconds `
    -EnvironmentMap @{
        QT_QUICK_CONTROLS_STYLE = "Basic"
        QT_QPA_PLATFORM = "offscreen"
    }

$result | ConvertTo-Json -Depth 4
