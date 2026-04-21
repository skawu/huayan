param(
    [string]$InstallRoot = "build/pr-bb-check/install",
    [int]$DurationSeconds = 2
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

. (Join-Path $PSScriptRoot "..\core\Common.ps1")

$repoRoot = Resolve-HuayanRoot
$resolvedInstallRoot = (Resolve-Path (Join-Path $repoRoot $InstallRoot)).Path
$designerExe = Join-Path $resolvedInstallRoot "bin/SCADADesigner.exe"

if (-not (Test-Path $designerExe)) {
    throw "未找到 Designer 可执行文件：$designerExe"
}

$result = Invoke-ShortProcess `
    -FilePath $designerExe `
    -WorkingDirectory $resolvedInstallRoot `
    -DurationSeconds $DurationSeconds `
    -EnvironmentMap @{
        QT_QUICK_CONTROLS_STYLE = "Basic"
        QT_QPA_PLATFORM = "offscreen"
    }

$result | ConvertTo-Json -Depth 4
