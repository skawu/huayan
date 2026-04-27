<#
.SYNOPSIS
    Huayan Visual Startup Validation Script
.DESCRIPTION
    Validates that Designer and Runtime display real windows (MainWindowHandle != 0)
    from both install directory and ZIP package. Does NOT capture screenshots by default.
    Must launch from bin/ working directory (where qt.conf resides) to ensure
    Qt platform plugins and QML imports are found correctly.
.PARAMETER InstallRoot
    Install root directory, default build/install
.PARAMETER ProjectPath
    Project file path relative to repo root, default examples/projects/v1/huayan-v1-baseline.hy
.PARAMETER PackageRoot
    Build root directory containing ZIP, default build
.PARAMETER WaitSeconds
    Seconds to wait for process startup, default 5
.PARAMETER CaptureScreenshot
    If set, captures a screenshot to build/validation/visual/. Default false.
#>

param(
    [string]$InstallRoot = "build/install",
    [string]$ProjectPath = "examples/projects/v1/huayan-v1-baseline.hy",
    [string]$PackageRoot = "build",
    [int]$WaitSeconds = 5,
    [switch]$CaptureScreenshot
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

. (Join-Path $PSScriptRoot "..\core\Common.ps1")

$repoRoot = Resolve-HuayanRoot
$resolvedInstallRoot = (Resolve-Path (Join-Path $repoRoot $InstallRoot)).Path
$resolvedPackageRoot = (Resolve-Path (Join-Path $repoRoot $PackageRoot)).Path
$resolvedProjectPath = (Resolve-Path (Join-Path $repoRoot $ProjectPath)).Path

$screenshotDir = Join-Path $resolvedPackageRoot "validation\visual"
$screenshotCaptured = $false
$errors = @()

# Helper: check for headless/offscreen environment
function Test-IsHeadless {
    $envVal = [Environment]::GetEnvironmentVariable("QT_QPA_PLATFORM", "Process")
    if ($envVal -and $envVal -eq "offscreen") {
        return $true
    }
    return $false
}

$isHeadless = Test-IsHeadless

# Helper: check if process has a valid MainWindowHandle
function Get-MainWindowHandle {
    param([int]$ProcessId)
    try {
        $process = [System.Diagnostics.Process]::GetProcessById($ProcessId)
        return $process.MainWindowHandle
    } catch {
        return [IntPtr]::Zero
    }
}

# Helper: capture stdout/stderr from process
function Invoke-CapturedProcess {
    param(
        [string]$FilePath,
        [string[]]$ArgumentList,
        [string]$WorkingDirectory,
        [int]$DurationSeconds
    )
    $stdoutPath = Join-Path $env:TEMP ("huayan-stdout-" + [guid]::NewGuid().ToString("N") + ".log")
    $stderrPath = Join-Path $env:TEMP ("huayan-stderr-" + [guid]::NewGuid().ToString("N") + ".log")

    try {
        $startArgs = @{
            FilePath = $FilePath
            WorkingDirectory = $WorkingDirectory
            PassThru = $true
            NoNewWindow = $true
            RedirectStandardOutput = $stdoutPath
            RedirectStandardError = $stderrPath
        }
        if ($ArgumentList -and $ArgumentList.Count -gt 0) {
            $startArgs.ArgumentList = $ArgumentList
        }

        $process = Start-Process @startArgs
        Start-Sleep -Seconds $DurationSeconds
        $alive = $null -ne (Get-Process -Id $process.Id -ErrorAction SilentlyContinue)

        if ($alive) {
            Stop-Process -Id $process.Id -Force
            Start-Sleep -Milliseconds 300
        }

        $stdout = ""
        $stderr = ""
        if (Test-Path $stdoutPath) {
            $stdout = [System.IO.File]::ReadAllText($stdoutPath, [System.Text.Encoding]::UTF8)
        }
        if (Test-Path $stderrPath) {
            $stderr = [System.IO.File]::ReadAllText($stderrPath, [System.Text.Encoding]::UTF8)
        }

        return [pscustomobject]@{
            Alive = $alive
            ExitCode = $process.ExitCode
            StdOut = $stdout
            StdErr = $stderr
        }
    } finally {
        if (Test-Path $stdoutPath) { Remove-Item $stdoutPath -Force -ErrorAction SilentlyContinue }
        if (Test-Path $stderrPath) { Remove-Item $stderrPath -Force -ErrorAction SilentlyContinue }
    }
}

# Helper: check stdout/stderr for critical errors
function Test-StartupLogForErrors {
    param([string[]]$LogLines)
    $criticalPatterns = @(
        "Qt platform plugin",
        "Failed to load platform plugin",
        "could not be found or loaded",
        "cannot find Qt6Qml.dll",
        "QML import",
        "QML fatal",
        "duplicate method"
    )
    $foundErrors = New-Object System.Collections.ArrayList
    foreach ($line in $LogLines) {
        foreach ($pattern in $criticalPatterns) {
            if ($line -match $pattern) {
                [void]$foundErrors.Add($line)
            }
        }
    }
    return ,$foundErrors
}

Write-Host "===== Visual Startup Validation =====" -ForegroundColor Cyan
Write-Host "InstallRoot: $resolvedInstallRoot" -ForegroundColor Cyan
Write-Host "ProjectPath: $resolvedProjectPath" -ForegroundColor Cyan
Write-Host "PackageRoot: $resolvedPackageRoot" -ForegroundColor Cyan
Write-Host "WaitSeconds: $WaitSeconds" -ForegroundColor Cyan
Write-Host "CaptureScreenshot: $($CaptureScreenshot.IsPresent)" -ForegroundColor Cyan
Write-Host "Headless detected: $isHeadless" -ForegroundColor Yellow
Write-Host ""

if ($isHeadless) {
    Write-Host "[WARN] Headless/offscreen environment detected. Visual validation cannot confirm real window display." -ForegroundColor Yellow
    Write-Host "[WARN] Set QT_QPA_PLATFORM to anything other than 'offscreen' for real visual validation." -ForegroundColor Yellow
    Write-Host ""
}

# ============================================================
# 1. Install Designer Visual Check
# ============================================================
Write-Host "--- Install Designer Visual Check ---" -ForegroundColor Yellow
$installDesignerExe = Join-Path $resolvedInstallRoot "bin\SCADADesigner.exe"
$installDesignerHandle = [IntPtr]::Zero
$installDesignerAlive = $false
$installDesignerStdOut = ""
$installDesignerStdErr = ""
$installDesignerErrors = New-Object System.Collections.ArrayList

if (Test-Path $installDesignerExe) {
    try {
        $designerWorkDir = Join-Path $resolvedInstallRoot "bin"
        $result = Invoke-CapturedProcess -FilePath $installDesignerExe -WorkingDirectory $designerWorkDir -DurationSeconds $WaitSeconds
        $installDesignerAlive = $result.Alive
        $installDesignerStdOut = $result.StdOut
        $installDesignerStdErr = $result.StdErr
        if ($installDesignerAlive) {
            $proc = Get-Process | Where-Object { $_.Path -eq $installDesignerExe } | Select-Object -First 1
            if ($proc) {
                $installDesignerHandle = Get-MainWindowHandle -ProcessId $proc.Id
                Stop-Process -Id $proc.Id -Force
            }
        }
        $installDesignerErrors = Test-StartupLogForErrors -LogLines @($result.StdOut, $result.StdErr)
    } catch {
        $errors += "Install Designer: $_"
    }
} else {
    $errors += "Install Designer: executable not found at $installDesignerExe"
}

$installDesignerVisible = $installDesignerAlive -and ($installDesignerHandle -ne [IntPtr]::Zero)
$installDesignerCriticalErrors = ($null -ne $installDesignerErrors -and $installDesignerErrors.Count -gt 0)
Write-Host "  Alive: $installDesignerAlive, Handle: $installDesignerHandle, Visible: $installDesignerVisible" -ForegroundColor $(if ($installDesignerVisible) { "Green" } else { "Red" })
if ($null -ne $installDesignerErrors -and $installDesignerErrors.Count -gt 0) {
    Write-Host "  Critical errors found in startup log:" -ForegroundColor Red
    $installDesignerErrors | ForEach-Object { Write-Host "    $_" -ForegroundColor Red }
    $errors += "Install Designer: startup critical errors found"
}

# ============================================================
# 2. Install Runtime Visual Check
# ============================================================
Write-Host "--- Install Runtime Visual Check ---" -ForegroundColor Yellow
$installRuntimeExe = Join-Path $resolvedInstallRoot "bin\SCADARuntime.exe"
$installRuntimeHandle = [IntPtr]::Zero
$installRuntimeAlive = $false
$installRuntimeStdOut = ""
$installRuntimeStdErr = ""
$installRuntimeErrors = New-Object System.Collections.ArrayList

if (Test-Path $installRuntimeExe) {
    try {
        $runtimeWorkDir = Join-Path $resolvedInstallRoot "bin"
        $result = Invoke-CapturedProcess -FilePath $installRuntimeExe -ArgumentList @("--project", $resolvedProjectPath) -WorkingDirectory $runtimeWorkDir -DurationSeconds $WaitSeconds
        $installRuntimeAlive = $result.Alive
        $installRuntimeStdOut = $result.StdOut
        $installRuntimeStdErr = $result.StdErr
        if ($installRuntimeAlive) {
            $proc = Get-Process | Where-Object { $_.Path -eq $installRuntimeExe } | Select-Object -First 1
            if ($proc) {
                $installRuntimeHandle = Get-MainWindowHandle -ProcessId $proc.Id
                Stop-Process -Id $proc.Id -Force
            }
        }
        $installRuntimeErrors = Test-StartupLogForErrors -LogLines @($result.StdOut, $result.StdErr)
    } catch {
        $errors += "Install Runtime: $_"
    }
} else {
    $errors += "Install Runtime: executable not found at $installRuntimeExe"
}

$installRuntimeVisible = $installRuntimeAlive -and ($installRuntimeHandle -ne [IntPtr]::Zero)
$installRuntimeCriticalErrors = ($null -ne $installRuntimeErrors -and $installRuntimeErrors.Count -gt 0)
Write-Host "  Alive: $installRuntimeAlive, Handle: $installRuntimeHandle, Visible: $installRuntimeVisible" -ForegroundColor $(if ($installRuntimeVisible) { "Green" } else { "Red" })
if ($null -ne $installRuntimeErrors -and $installRuntimeErrors.Count -gt 0) {
    Write-Host "  Critical errors found in startup log:" -ForegroundColor Red
    $installRuntimeErrors | ForEach-Object { Write-Host "    $_" -ForegroundColor Red }
    $errors += "Install Runtime: startup critical errors found"
}

# ============================================================
# 3. Package Visual Checks
# ============================================================
$packageFile = Get-ChildItem -Path $resolvedPackageRoot -Filter "*.zip" | Sort-Object LastWriteTime -Descending | Select-Object -First 1

$packageDesignerVisible = $false
$packageRuntimeVisible = $false
$packageDesignerHandle = [IntPtr]::Zero
$packageRuntimeHandle = [IntPtr]::Zero
$packageDesignerStdOut = ""
$packageRuntimeStdOut = ""
$packageDesignerStdErr = ""
$packageRuntimeStdErr = ""
$packageDesignerErrors = New-Object System.Collections.ArrayList
$packageRuntimeErrors = New-Object System.Collections.ArrayList

if (-not $packageFile) {
    $errors += "Package: No ZIP package found"
    Write-Host "[SKIP] No ZIP package found" -ForegroundColor Yellow
} else {
    Write-Host "--- Package Designer Visual Check ---" -ForegroundColor Yellow
    $checkRoot = Join-Path $resolvedPackageRoot "validation\visual\package-check"
    if (Test-Path $checkRoot) {
        Remove-Item $checkRoot -Recurse -Force
    }
    Expand-Archive -Path $packageFile.FullName -DestinationPath $checkRoot -Force
    # ZIP is packaged from install root directly, so checkRoot IS the package root
    $pkgRoot = $checkRoot

    if (-not (Test-Path (Join-Path $pkgRoot "bin"))) {
        [void]$errors.Add("Package: Cannot find bin/ in extracted root directory")
        Write-Host "[FAIL] No bin/ directory found in ZIP extraction" -ForegroundColor Red
    } else {
        Write-Host "  Extracted at: $pkgRoot" -ForegroundColor Gray

        # Package Designer
        $packageDesignerExe = Join-Path $pkgRoot "bin\SCADADesigner.exe"
        if (Test-Path $packageDesignerExe) {
            try {
                $pkgBinDir = Join-Path $pkgRoot "bin"
                $result = Invoke-CapturedProcess -FilePath $packageDesignerExe -WorkingDirectory $pkgBinDir -DurationSeconds $WaitSeconds
                $pkgDesignerAlive = $result.Alive
                $packageDesignerStdOut = $result.StdOut
                $packageDesignerStdErr = $result.StdErr
                if ($pkgDesignerAlive) {
                    $proc = Get-Process | Where-Object { $_.Path -eq $packageDesignerExe } | Select-Object -First 1
                    if ($proc) {
                        $packageDesignerHandle = Get-MainWindowHandle -ProcessId $proc.Id
                        Stop-Process -Id $proc.Id -Force
                    }
                }
                $packageDesignerErrors = Test-StartupLogForErrors -LogLines @($result.StdOut, $result.StdErr)
                $packageDesignerVisible = $pkgDesignerAlive -and ($packageDesignerHandle -ne [IntPtr]::Zero)
            } catch {
                $errors += "Package Designer: $_"
            }
        } else {
            $errors += "Package Designer: executable not found at $packageDesignerExe"
        }
        Write-Host "  Alive: $pkgDesignerAlive, Handle: $packageDesignerHandle, Visible: $packageDesignerVisible" -ForegroundColor $(if ($packageDesignerVisible) { "Green" } else { "Red" })
        if ($null -ne $packageDesignerErrors -and $packageDesignerErrors.Count -gt 0) {
            Write-Host "  Critical errors:" -ForegroundColor Red
            $packageDesignerErrors | ForEach-Object { Write-Host "    $_" -ForegroundColor Red }
            $errors += "Package Designer: startup critical errors found"
        }

        # Package Runtime
        Write-Host "--- Package Runtime Visual Check ---" -ForegroundColor Yellow
        $packageRuntimeExe = Join-Path $pkgRoot "bin\SCADARuntime.exe"
        if (Test-Path $packageRuntimeExe) {
            try {
                $pkgBinDir = Join-Path $pkgRoot "bin"
                $result = Invoke-CapturedProcess -FilePath $packageRuntimeExe -ArgumentList @("--project", $resolvedProjectPath) -WorkingDirectory $pkgBinDir -DurationSeconds $WaitSeconds
                $pkgRuntimeAlive = $result.Alive
                $packageRuntimeStdOut = $result.StdOut
                $packageRuntimeStdErr = $result.StdErr
                if ($pkgRuntimeAlive) {
                    $proc = Get-Process | Where-Object { $_.Path -eq $packageRuntimeExe } | Select-Object -First 1
                    if ($proc) {
                        $packageRuntimeHandle = Get-MainWindowHandle -ProcessId $proc.Id
                        Stop-Process -Id $proc.Id -Force
                    }
                }
                $packageRuntimeErrors = Test-StartupLogForErrors -LogLines @($result.StdOut, $result.StdErr)
                $packageRuntimeVisible = $pkgRuntimeAlive -and ($packageRuntimeHandle -ne [IntPtr]::Zero)
            } catch {
                $errors += "Package Runtime: $_"
            }
        } else {
            $errors += "Package Runtime: executable not found at $packageRuntimeExe"
        }
        Write-Host "  Alive: $pkgRuntimeAlive, Handle: $packageRuntimeHandle, Visible: $packageRuntimeVisible" -ForegroundColor $(if ($packageRuntimeVisible) { "Green" } else { "Red" })
        if ($null -ne $packageRuntimeErrors -and $packageRuntimeErrors.Count -gt 0) {
            Write-Host "  Critical errors:" -ForegroundColor Red
            $packageRuntimeErrors | ForEach-Object { Write-Host "    $_" -ForegroundColor Red }
            $errors += "Package Runtime: startup critical errors found"
        }
    }
}

# ============================================================
# 4. Screenshot (if explicitly requested)
# ============================================================
if ($CaptureScreenshot.IsPresent) {
    Write-Host "--- Screenshot ---" -ForegroundColor Yellow
    if (-not (Test-Path $screenshotDir)) {
        New-Item -ItemType Directory -Path $screenshotDir -Force | Out-Null
    }
    $screenshotPath = Join-Path $screenshotDir "visual-startup-$(Get-Date -Format 'yyyyMMdd-HHmmss').png"
    try {
        Add-Type -AssemblyName System.Windows.Forms
        Add-Type -AssemblyName System.Drawing
        $screenBounds = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
        $bitmap = New-Object System.Drawing.Bitmap $screenBounds.Width, $screenBounds.Height
        $graphics = [System.Drawing.Graphics]::FromImage($bitmap)
        $graphics.CopyFromScreen($screenBounds.Location, [System.Drawing.Point]::Empty, $screenBounds.Size)
        $bitmap.Save($screenshotPath, [System.Drawing.Imaging.ImageFormat]::Png)
        $graphics.Dispose()
        $bitmap.Dispose()
        $screenshotCaptured = $true
        Write-Host "  Screenshot saved to: $screenshotPath" -ForegroundColor Cyan
    } catch {
        $errors += "Screenshot capture failed: $_"
    }
} else {
    Write-Host "--- Screenshot ---" -ForegroundColor Yellow
    Write-Host "  Screenshot not requested (use -CaptureScreenshot to enable)" -ForegroundColor Cyan
}

# ============================================================
# 5. Summary
# ============================================================
Write-Host ""
Write-Host "===== Visual Startup Validation Summary =====" -ForegroundColor Cyan

$allPassed = $installDesignerVisible -and $installRuntimeVisible -and $packageDesignerVisible -and $packageRuntimeVisible

if ($isHeadless) {
    Write-Host "[VisualCheckSkippedDueToHeadless] Headless environment detected, visual check cannot confirm real window display" -ForegroundColor Yellow
    $allPassed = $false
}

$result = [pscustomobject]@{
    Passed = $allPassed
    InstallDesignerVisible = $installDesignerVisible
    InstallRuntimeVisible = $installRuntimeVisible
    PackageDesignerVisible = $packageDesignerVisible
    PackageRuntimeVisible = $packageRuntimeVisible
    ScreenshotCaptured = $screenshotCaptured
    VisualCheckSkippedDueToHeadless = $isHeadless
    Errors = $errors
    DesignerWindowHandle = $installDesignerHandle.ToString()
    RuntimeWindowHandle = $installRuntimeHandle.ToString()
    PackageDesignerWindowHandle = $packageDesignerHandle.ToString()
    PackageRuntimeWindowHandle = $packageRuntimeHandle.ToString()
    StdOut = @{
        InstallDesigner = $installDesignerStdOut
        InstallRuntime = $installRuntimeStdOut
        PackageDesigner = $packageDesignerStdOut
        PackageRuntime = $packageRuntimeStdOut
    }
    StdErr = @{
        InstallDesigner = $installDesignerStdErr
        InstallRuntime = $installRuntimeStdErr
        PackageDesigner = $packageDesignerStdErr
        PackageRuntime = $packageRuntimeStdErr
    }
}

$result | ConvertTo-Json -Depth 8

if (-not $allPassed) {
    if ($isHeadless) {
        Write-Host "[WARN] Visual check skipped due to headless environment. Real visual validation requires a display." -ForegroundColor Yellow
    } else {
        Write-Host "[FAIL] Some visual checks did not pass" -ForegroundColor Red
        throw "Visual startup validation failed. See summary above."
    }
} else {
    Write-Host "All visual checks passed" -ForegroundColor Green
}
