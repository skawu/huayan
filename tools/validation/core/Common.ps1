Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

function Resolve-HuayanRoot {
    return (Resolve-Path (Join-Path $PSScriptRoot "..\..\..")).Path
}

function Read-ProcessText {
    param(
        [string]$Path
    )

    if (-not (Test-Path $Path)) {
        return ""
    }

    return [System.IO.File]::ReadAllText($Path, [System.Text.Encoding]::UTF8)
}

function Invoke-ShortProcess {
    param(
        [Parameter(Mandatory = $true)][string]$FilePath,
        [string[]]$ArgumentList = @(),
        [Parameter(Mandatory = $true)][string]$WorkingDirectory,
        [int]$DurationSeconds = 2,
        [hashtable]$EnvironmentMap = @{}
    )

    $stdoutPath = Join-Path $env:TEMP ("huayan-stdout-" + [guid]::NewGuid().ToString("N") + ".log")
    $stderrPath = Join-Path $env:TEMP ("huayan-stderr-" + [guid]::NewGuid().ToString("N") + ".log")
    $previousEnvironment = @{}

    try {
        foreach ($key in $EnvironmentMap.Keys) {
            $previousEnvironment[$key] = [System.Environment]::GetEnvironmentVariable($key, "Process")
            [System.Environment]::SetEnvironmentVariable($key, [string]$EnvironmentMap[$key], "Process")
        }

        $startProcessArgs = @{
            FilePath = $FilePath
            WorkingDirectory = $WorkingDirectory
            PassThru = $true
            WindowStyle = "Hidden"
            RedirectStandardOutput = $stdoutPath
            RedirectStandardError = $stderrPath
        }
        if ($ArgumentList -and $ArgumentList.Count -gt 0) {
            $startProcessArgs.ArgumentList = $ArgumentList
        }

        $process = Start-Process @startProcessArgs

        Start-Sleep -Seconds $DurationSeconds
        $alive = $null -ne (Get-Process -Id $process.Id -ErrorAction SilentlyContinue)

        if ($alive) {
            Stop-Process -Id $process.Id -Force
            Start-Sleep -Milliseconds 300
        }

        try {
            $process.WaitForExit(1000) | Out-Null
        } catch {
        }

        return [pscustomobject]@{
            FilePath  = $FilePath
            Arguments = ($ArgumentList -join " ")
            WorkingDirectory = $WorkingDirectory
            AliveAfterWait = $alive
            StdOut = (Read-ProcessText -Path $stdoutPath)
            StdErr = (Read-ProcessText -Path $stderrPath)
        }
    }
    finally {
        foreach ($key in $EnvironmentMap.Keys) {
            [System.Environment]::SetEnvironmentVariable($key, $previousEnvironment[$key], "Process")
        }

        if (Test-Path $stdoutPath) {
            Remove-Item $stdoutPath -Force -ErrorAction SilentlyContinue
        }
        if (Test-Path $stderrPath) {
            Remove-Item $stderrPath -Force -ErrorAction SilentlyContinue
        }
    }
}
