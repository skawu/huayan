# 注意：本脚本默认不生成截图。如需截图，请使用 -CaptureScreenshot 参数（当前未实现）。
param(
    [string]$InstallRoot = "build/install",
    [int]$DurationSeconds = 2
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

. (Join-Path $PSScriptRoot "..\core\Common.ps1")

$repoRoot = Resolve-HuayanRoot
$resolvedInstallRoot = (Resolve-Path (Join-Path $repoRoot $InstallRoot)).Path
$designerExe = Join-Path $resolvedInstallRoot "bin/HuayanDesigner.exe"

if (-not (Test-Path $designerExe)) {
    throw "Designer executable not found: $designerExe"
}

Write-Host "Designer executable: $designerExe" -ForegroundColor Green
Write-Host "Working directory: $resolvedInstallRoot" -ForegroundColor Green
Write-Host "Duration: $DurationSeconds seconds" -ForegroundColor Green

$startTime = Get-Date
Write-Host "Starting Designer at $startTime" -ForegroundColor Green

$process = Start-Process -FilePath $designerExe -WorkingDirectory $resolvedInstallRoot -PassThru -WindowStyle Hidden

Start-Sleep -Seconds $DurationSeconds

$alive = $false
try {
    $alive = $null -ne (Get-Process -Id $process.Id -ErrorAction SilentlyContinue)
} catch {
    $alive = $false
}

Write-Host "Process still alive: $alive" -ForegroundColor Green

if ($alive) {
    Write-Host "Stopping process..." -ForegroundColor Green
    Stop-Process -Id $process.Id -Force
    Start-Sleep -Milliseconds 300
}

$result = [pscustomobject]@{
    FilePath = $designerExe
    Arguments = ""
    WorkingDirectory = $resolvedInstallRoot
    AliveAfterWait = $alive
    StdOut = ""
    StdErr = ""
}

$endTime = Get-Date
Write-Host "Test completed at $endTime" -ForegroundColor Green
Write-Host "AliveAfterWait: $($result.AliveAfterWait)" -ForegroundColor Green
Write-Host "StdOut: $($result.StdOut)" -ForegroundColor Yellow
Write-Host "StdErr: $($result.StdErr)" -ForegroundColor Red

$result | ConvertTo-Json -Depth 4
