$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..\..')).Path
$exe = Join-Path $root 'build\win-msvc-debug-designer\install\bin\HuayanDesigner.exe'
$runtime = Join-Path $root '.codebuddy\runtime'
if (-not (Test-Path -LiteralPath $runtime)) { New-Item -ItemType Directory -Path $runtime -Force | Out-Null }
$log = Join-Path $runtime 'designer_stdout.log'
$logErr = Join-Path $runtime 'designer_stderr.log'
if (-not (Test-Path -LiteralPath $exe)) { throw "missing exe: $exe" }

$process = Start-Process -FilePath $exe -RedirectStandardOutput $log -RedirectStandardError $logErr -PassThru
Start-Sleep -Seconds 5
$running = Get-Process -Id $process.Id -ErrorAction SilentlyContinue
Write-Output ('PID=' + $process.Id)
Write-Output ('RUNNING=' + [bool]$running)
Write-Output ('PATH=' + $exe)
if ($running) {
    Write-Output ('TITLE=' + $running.MainWindowTitle)
    Write-Output ('RESPONDING=' + $running.Responding)
}
