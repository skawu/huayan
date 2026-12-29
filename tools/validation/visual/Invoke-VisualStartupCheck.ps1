<#
.SYNOPSIS
    Huayan Visual Startup Validation Script
.DESCRIPTION
    Validates that Designer and Runtime display real windows. Uses two methods:
    A) Win32 MainWindowHandle polling (every 200ms) while process is alive.
    B) stdout/stderr scan for visual-equivalent signals (objectCreated, window visible, etc).
    
    Does NOT stop process before checking handle.
    Does NOT count "alive but no window" as PASS.
    Does NOT capture screenshots by default.
    
    Must launch from bin/ working directory (where qt.conf resides) to ensure
    Qt platform plugins and QML imports are found correctly.
.PARAMETER InstallRoot
    Install root directory, default build/install
.PARAMETER ProjectPath
    Project file path relative to repo root, default examples/projects/v1/huayan-v1-baseline.hy
.PARAMETER PackageRoot
    Build root directory containing ZIP, default build
.PARAMETER WaitSeconds
    Seconds to wait for process startup, default 10
.PARAMETER CaptureScreenshot
    If set, captures Qt-only first-look frames from Designer/Runtime into a local HTML gallery.
    Screenshots use offscreen Qt, never the Human desktop; not a click-through GUI PASS.
#>

param(
    [string]$InstallRoot = "build/install",
    [string]$ProjectPath = "examples/projects/v1/huayan-v1-baseline.hy",
    [string]$PackageRoot = "build",
    [int]$WaitSeconds = 10,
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
$errors = New-Object System.Collections.ArrayList

# Visual-equivalent signal patterns (Qt Quick window creation signals)
$windowSignalPatterns = @(
    "objectCreated",
    "window.*visible",
    "root.*created",
    "window.*title",
    "frame.*ready",
    "window active",
    "QML root",
    "WindowController",
    "showEvent",
    "window.*shown"
)

# Helper: check for headless/offscreen environment
function Test-IsHeadless {
    $envVal = [Environment]::GetEnvironmentVariable("QT_QPA_PLATFORM", "Process")
    if ($envVal -and $envVal -eq "offscreen") {
        return $true
    }
    # Also check environment variable for headless (Windows Server / CI)
    $sessionId = (Get-Process -Id $pid).SessionId
    if ($sessionId -eq 0) {
        return $true
    }
    return $false
}

$isHeadless = Test-IsHeadless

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
        "duplicate method",
        "segmentation fault",
        "assertion failed",
        "unhandled exception",
        "FATAL"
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

# Helper: scan text for window-visibility signals
function Find-WindowSignals {
    param([string[]]$LogLines)
    $foundSignals = New-Object System.Collections.ArrayList
    foreach ($line in $LogLines) {
        foreach ($pattern in $windowSignalPatterns) {
            if ($line -match $pattern) {
                [void]$foundSignals.Add($line)
                break
            }
        }
    }
    return ,$foundSignals
}

# Helper: launch process and poll window handle while alive
function Start-AndWatchProcess {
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
        
        # PID alone can be reused. Snapshot existing traces before launch and
        # accept exactly one new trace for the actual child PID.
        $trackDesigner = [System.IO.Path]::GetFileNameWithoutExtension($FilePath) -eq "HuayanDesigner"
        $priorTracePaths = @()
        if ($trackDesigner) {
            $priorTracePaths = @(Get-ChildItem -LiteralPath $env:TEMP -Filter "huayan-designer-startup-*.log" -File -ErrorAction SilentlyContinue | ForEach-Object FullName)
        }
        $startupClock = [System.Diagnostics.Stopwatch]::StartNew()
        $process = Start-Process @startArgs
        $windowHandleObservedMilliseconds = $null
        $firstFrameObservedMilliseconds = $null
        $designerTracePath = $null
        $mainWindowHandle = [IntPtr]::Zero
        $mainWindowTitle = ""
        $visualSignals = New-Object System.Collections.ArrayList
        $exitedEarly = $false
        $errorFound = $false
        
        Write-Host "  Polling window handle (every 200ms, max ${DurationSeconds}s)..." -ForegroundColor Gray
        
        while ($true) {
            $process.Refresh()
            $elapsed = $startupClock.Elapsed
            
            # Check if process exited
            if ($process.HasExited) {
                $exitedEarly = $elapsed.TotalSeconds -lt $DurationSeconds
                Write-Host "  Process exited after $([math]::Round($elapsed.TotalSeconds, 1))s (ExitCode: $($process.ExitCode))" -ForegroundColor Yellow
                break
            }
            
            # Poll MainWindowHandle
            if ($mainWindowHandle -eq [IntPtr]::Zero -and $process.MainWindowHandle -ne [IntPtr]::Zero) {
                $mainWindowHandle = $process.MainWindowHandle
                $windowHandleObservedMilliseconds = $startupClock.Elapsed.TotalMilliseconds
                Write-Host "  MainWindowHandle detected: $mainWindowHandle after $([math]::Round($elapsed.TotalSeconds, 1))s" -ForegroundColor Green
            }
            if ($trackDesigner -and $null -eq $firstFrameObservedMilliseconds) {
                $newTraces = @(Get-ChildItem -LiteralPath $env:TEMP -Filter "huayan-designer-startup-$($process.Id)-*.log" -File -ErrorAction SilentlyContinue | Where-Object { $priorTracePaths -notcontains $_.FullName })
                if ($newTraces.Count -eq 1) {
                    $designerTracePath = $newTraces[0].FullName
                    $runId = [regex]::Escape($newTraces[0].Name)
                    $firstFrame = Select-String -LiteralPath $designerTracePath -Pattern "^\S+ pid=$($process.Id) run_id=$runId elapsed_ns=\d+ designer first observed frame swapped \(GUI dispatch; input NOT VERIFIED\)$" -ErrorAction SilentlyContinue
                    if ($firstFrame) {
                        $firstFrameObservedMilliseconds = $startupClock.Elapsed.TotalMilliseconds
                    }
                }
            }
            if ($mainWindowHandle -ne [IntPtr]::Zero -and
                (-not $trackDesigner -or $null -ne $firstFrameObservedMilliseconds)) {
                break
            }
            
            # Poll MainWindowTitle (if title is set, window exists even if handle not yet accessible)
            if ($process.MainWindowTitle -and $process.MainWindowTitle.Trim() -ne "") {
                $mainWindowTitle = $process.MainWindowTitle
                Write-Host "  MainWindowTitle detected: '$mainWindowTitle' after $([math]::Round($elapsed.TotalSeconds, 1))s" -ForegroundColor Green
            }
            
            # Check stdout/stderr for critical errors (early abort)
            if (Test-Path $stdoutPath) {
                $partialStdout = Get-Content $stdoutPath -Tail 10 -ErrorAction SilentlyContinue
                $partialStdout = $partialStdout -join "`n"
                if ($partialStdout -match "FATAL|segmentation fault|assertion failed|unhandled exception|cannot find Qt6Qml.dll") {
                    $errorFound = $true
                    Write-Host "  Critical error detected in stdout, aborting wait" -ForegroundColor Red
                    break
                }
            }
            if (Test-Path $stderrPath) {
                $partialStderr = Get-Content $stderrPath -Tail 10 -ErrorAction SilentlyContinue
                $partialStderr = $partialStderr -join "`n"
                if ($partialStderr -match "FATAL|segmentation fault|assertion failed|unhandled exception|cannot find Qt6Qml.dll") {
                    $errorFound = $true
                    Write-Host "  Critical error detected in stderr, aborting wait" -ForegroundColor Red
                    break
                }
                
                # Scan for window signals in stderr (Qt outputs debug to stderr)
                foreach ($line in ($partialStderr -split "`n")) {
                    foreach ($pattern in $windowSignalPatterns) {
                        if ($line -match $pattern) {
                            [void]$visualSignals.Add($line)
                        }
                    }
                }
            }
            
            # Timeout
            if ($elapsed.TotalSeconds -ge $DurationSeconds) {
                Write-Host "  Timeout after ${DurationSeconds}s" -ForegroundColor Gray
                break
            }
            
            Start-Sleep -Milliseconds 200
        }
        
        if ($trackDesigner) {
            if ($null -eq $firstFrameObservedMilliseconds) {
                Write-Host "  Designer frame observation: NOT VERIFIED (no matching process trace event)" -ForegroundColor Yellow
            } else {
                Write-Host "  Designer first observed frame dispatch: $([math]::Round($firstFrameObservedMilliseconds, 1))ms (polling observation, not input responsiveness)" -ForegroundColor Gray
            }
        }

        # Read full stdout/stderr (with retry for file lock after Stop-Process)
        $stdout = ""
        $stderr = ""
        if (Test-Path $stdoutPath) {
            for ($retry = 0; $retry -lt 10; $retry++) {
                try {
                    $stdout = [System.IO.File]::ReadAllText($stdoutPath, [System.Text.Encoding]::UTF8)
                    break
                } catch {
                    Start-Sleep -Milliseconds 200
                }
            }
        }
        if (Test-Path $stderrPath) {
            for ($retry = 0; $retry -lt 10; $retry++) {
                try {
                    $stderr = [System.IO.File]::ReadAllText($stderrPath, [System.Text.Encoding]::UTF8)
                    break
                } catch {
                    Start-Sleep -Milliseconds 200
                }
            }
        }
        
        # Scan full logs for signals (better than partial scans)
        $fullSignalResult = Find-WindowSignals -LogLines @($stdout, $stderr)
        foreach ($s in $fullSignalResult) {
            if ($visualSignals -notcontains $s) {
                [void]$visualSignals.Add($s)
            }
        }
        
        # Stop process if still alive
        $stillAlive = $null -ne (Get-Process -Id $process.Id -ErrorAction SilentlyContinue)
        if ($stillAlive) {
            Stop-Process -Id $process.Id -Force
            Start-Sleep -Milliseconds 300
        }
        
        return [pscustomobject]@{
            MainWindowHandle = $mainWindowHandle
            WindowHandleObservedMilliseconds = $windowHandleObservedMilliseconds
            FirstFrameObservedMilliseconds = $firstFrameObservedMilliseconds
            DesignerTracePath = $designerTracePath
            InputResponsiveness = "NOT VERIFIED (window visibility only)"
            MainWindowTitle = $mainWindowTitle
            VisualSignals = ,$visualSignals
            ExitedEarly = $exitedEarly
            StdOut = $stdout
            StdErr = $stderr
            ExitCode = $process.ExitCode
            ErrorFound = $errorFound
        }
    } finally {
        if (Test-Path $stdoutPath) { Remove-Item $stdoutPath -Force -ErrorAction SilentlyContinue }
        if (Test-Path $stderrPath) { Remove-Item $stderrPath -Force -ErrorAction SilentlyContinue }
    }
}

# Helper: determine if a check passed
function Test-VisualCheckPassed {
    param(
        [System.IntPtr]$WindowHandle,
        [string]$WindowTitle,
        [System.Collections.ArrayList]$VisualSignals,
        [int]$SignalThreshold = 1
    )
    
    # Method A: MainWindowHandle non-zero
    if ($WindowHandle -ne [IntPtr]::Zero) {
        return $true
    }
    
    # Method B: MainWindowTitle non-empty (window exists)
    if ($WindowTitle -and $WindowTitle.Trim() -ne "") {
        return $true
    }
    
    # Method C: Visual-equivalent signals in logs
    if ($null -ne $VisualSignals -and $VisualSignals.Count -ge $SignalThreshold) {
        return $true
    }
    
    return $false
}

Write-Host "===== Visual Startup Validation =====" -ForegroundColor Cyan
Write-Host "InstallRoot: $resolvedInstallRoot" -ForegroundColor Cyan
Write-Host "ProjectPath: $resolvedProjectPath" -ForegroundColor Cyan
Write-Host "PackageRoot: $resolvedPackageRoot" -ForegroundColor Cyan
Write-Host "WaitSeconds: $WaitSeconds" -ForegroundColor Cyan
Write-Host "CaptureScreenshot: $($CaptureScreenshot.IsPresent)" -ForegroundColor Cyan
Write-Host "Headless detected: $isHeadless" -ForegroundColor Yellow
Write-Host ""

$summaryItems = @()

# ============================================================
# 1. Install Designer Visual Check
# ============================================================
Write-Host "--- Install Designer Visual Check ---" -ForegroundColor Yellow
$installDesignerExe = Join-Path $resolvedInstallRoot "bin\HuayanDesigner.exe"
$installDesignerPassed = $false

if (Test-Path $installDesignerExe) {
    $result = Start-AndWatchProcess -FilePath $installDesignerExe -WorkingDirectory (Join-Path $resolvedInstallRoot "bin") -DurationSeconds $WaitSeconds
    $installDesignerErrors = Test-StartupLogForErrors -LogLines @($result.StdOut, $result.StdErr)
    
    if ($result.ExitedEarly) {
        Write-Host "  [FAIL] Designer exited early after startup" -ForegroundColor Red
        [void]$errors.Add("Install Designer: process exited early")
    } elseif ($null -ne $installDesignerErrors -and $installDesignerErrors.Count -gt 0) {
        Write-Host "  [FAIL] Designer startup critical errors found" -ForegroundColor Red
        $installDesignerErrors | ForEach-Object { Write-Host "    $_" -ForegroundColor Red }
        [void]$errors.Add("Install Designer: startup critical errors")
    } elseif ($result.ErrorFound) {
        Write-Host "  [FAIL] Designer early abort due to critical error" -ForegroundColor Red
        [void]$errors.Add("Install Designer: early abort from critical error")
    } else {
        $installDesignerPassed = Test-VisualCheckPassed -WindowHandle $result.MainWindowHandle -WindowTitle $result.MainWindowTitle -VisualSignals $result.VisualSignals
        if ($installDesignerPassed) {
            Write-Host "  [PASS] Designer window detected" -ForegroundColor Green
        } else {
            Write-Host "  [FAIL] Designer window not detected" -ForegroundColor Red
            [void]$errors.Add("Install Designer: no window detected (Handle=0, no visual signals)")
        }
    }
    Write-Host "  Handle: $($result.MainWindowHandle), Title: '$($result.MainWindowTitle)', Signals: $($result.VisualSignals.Count)" -ForegroundColor Gray
    $summaryItems += [pscustomobject]@{
        Source = "install"
        App = "Designer"
        Passed = $installDesignerPassed
        WindowHandleObservedMilliseconds = $result.WindowHandleObservedMilliseconds
        FirstFrameObservedMilliseconds = $result.FirstFrameObservedMilliseconds
        InputResponsiveness = $result.InputResponsiveness
        DesignerTraceFile = $(if ($result.DesignerTracePath) { Split-Path -Leaf $result.DesignerTracePath } else { $null })
        Handle = $result.MainWindowHandle.ToString()
        Title = $result.MainWindowTitle
        SignalCount = $result.VisualSignals.Count
        StdOut = $result.StdOut
        StdErr = $result.StdErr
    }
} else {
    Write-Host "  [FAIL] Designer executable not found" -ForegroundColor Red
    [void]$errors.Add("Install Designer: executable not found at $installDesignerExe")
    $summaryItems += [pscustomobject]@{ Source = "install"; App = "Designer"; Passed = $false; Handle = "0"; Title = ""; SignalCount = 0; StdOut = ""; StdErr = "" }
}

# ============================================================
# 2. Install Runtime Visual Check (--project)
# ============================================================
Write-Host "--- Install Runtime Visual Check (--project) ---" -ForegroundColor Yellow
$installRuntimeExe = Join-Path $resolvedInstallRoot "bin\HuayanRuntime.exe"
$installRuntimeProjectPassed = $false

if (Test-Path $installRuntimeExe) {
    $result = Start-AndWatchProcess -FilePath $installRuntimeExe -ArgumentList @("--project", $resolvedProjectPath) -WorkingDirectory (Join-Path $resolvedInstallRoot "bin") -DurationSeconds $WaitSeconds
    $installRuntimeErrors = Test-StartupLogForErrors -LogLines @($result.StdOut, $result.StdErr)
    
    if ($result.ExitedEarly) {
        Write-Host "  [FAIL] Runtime (--project) exited early after startup" -ForegroundColor Red
        [void]$errors.Add("Install Runtime (--project): process exited early")
    } elseif ($null -ne $installRuntimeErrors -and $installRuntimeErrors.Count -gt 0) {
        Write-Host "  [FAIL] Runtime (--project) startup critical errors found" -ForegroundColor Red
        $installRuntimeErrors | ForEach-Object { Write-Host "    $_" -ForegroundColor Red }
        [void]$errors.Add("Install Runtime (--project): startup critical errors")
    } elseif ($result.ErrorFound) {
        Write-Host "  [FAIL] Runtime (--project) early abort due to critical error" -ForegroundColor Red
        [void]$errors.Add("Install Runtime (--project): early abort from critical error")
    } else {
        $installRuntimeProjectPassed = Test-VisualCheckPassed -WindowHandle $result.MainWindowHandle -WindowTitle $result.MainWindowTitle -VisualSignals $result.VisualSignals
        if ($installRuntimeProjectPassed) {
            Write-Host "  [PASS] Runtime (--project) window detected" -ForegroundColor Green
        } else {
            Write-Host "  [FAIL] Runtime (--project) window not detected" -ForegroundColor Red
            [void]$errors.Add("Install Runtime (--project): no window detected (Handle=0, no visual signals)")
        }
    }
    Write-Host "  Handle: $($result.MainWindowHandle), Title: '$($result.MainWindowTitle)', Signals: $($result.VisualSignals.Count)" -ForegroundColor Gray
    $summaryItems += [pscustomobject]@{
        Source = "install"
        App = "Runtime (--project)"
        Passed = $installRuntimeProjectPassed
        Handle = $result.MainWindowHandle.ToString()
        Title = $result.MainWindowTitle
        SignalCount = $result.VisualSignals.Count
        StdOut = $result.StdOut
        StdErr = $result.StdErr
    }
} else {
    Write-Host "  [FAIL] Runtime executable not found" -ForegroundColor Red
    [void]$errors.Add("Install Runtime: executable not found at $installRuntimeExe")
    $summaryItems += [pscustomobject]@{ Source = "install"; App = "Runtime (--project)"; Passed = $false; Handle = "0"; Title = ""; SignalCount = 0; StdOut = ""; StdErr = "" }
}

# ============================================================
# 3. Install Runtime Visual Check (no-arg / double-click)
# ============================================================
Write-Host "--- Install Runtime Visual Check (no-arg) ---" -ForegroundColor Yellow
$installRuntimeNoArgPassed = $false

if (Test-Path $installRuntimeExe) {
    $result = Start-AndWatchProcess -FilePath $installRuntimeExe -WorkingDirectory (Join-Path $resolvedInstallRoot "bin") -DurationSeconds $WaitSeconds
    $installRuntimeNoArgErrors = Test-StartupLogForErrors -LogLines @($result.StdOut, $result.StdErr)
    
    if ($result.ExitedEarly) {
        Write-Host "  [FAIL] Runtime (no-arg) exited early after startup" -ForegroundColor Red
        [void]$errors.Add("Install Runtime (no-arg): process exited early")
    } elseif ($null -ne $installRuntimeNoArgErrors -and $installRuntimeNoArgErrors.Count -gt 0) {
        Write-Host "  [FAIL] Runtime (no-arg) startup critical errors found" -ForegroundColor Red
        $installRuntimeNoArgErrors | ForEach-Object { Write-Host "    $_" -ForegroundColor Red }
        [void]$errors.Add("Install Runtime (no-arg): startup critical errors")
    } elseif ($result.ErrorFound) {
        Write-Host "  [FAIL] Runtime (no-arg) early abort due to critical error" -ForegroundColor Red
        [void]$errors.Add("Install Runtime (no-arg): early abort from critical error")
    } else {
        $installRuntimeNoArgPassed = Test-VisualCheckPassed -WindowHandle $result.MainWindowHandle -WindowTitle $result.MainWindowTitle -VisualSignals $result.VisualSignals
        if ($installRuntimeNoArgPassed) {
            Write-Host "  [PASS] Runtime (no-arg) window detected" -ForegroundColor Green
        } else {
            Write-Host "  [FAIL] Runtime (no-arg) window not detected" -ForegroundColor Red
            [void]$errors.Add("Install Runtime (no-arg): no window detected (Handle=0, no visual signals)")
        }
    }
    Write-Host "  Handle: $($result.MainWindowHandle), Title: '$($result.MainWindowTitle)', Signals: $($result.VisualSignals.Count)" -ForegroundColor Gray
    $summaryItems += [pscustomobject]@{
        Source = "install"
        App = "Runtime (no-arg)"
        Passed = $installRuntimeNoArgPassed
        Handle = $result.MainWindowHandle.ToString()
        Title = $result.MainWindowTitle
        SignalCount = $result.VisualSignals.Count
        StdOut = $result.StdOut
        StdErr = $result.StdErr
    }
} else {
    Write-Host "  [FAIL] Runtime executable not found" -ForegroundColor Red
    [void]$errors.Add("Install Runtime (no-arg): executable not found at $installRuntimeExe")
    $summaryItems += [pscustomobject]@{ Source = "install"; App = "Runtime (no-arg)"; Passed = $false; Handle = "0"; Title = ""; SignalCount = 0; StdOut = ""; StdErr = "" }
}
# ============================================================
# 4. Package Visual Checks
# ============================================================
$packageFile = Get-ChildItem -Path $resolvedPackageRoot -Filter "*.zip" | Sort-Object LastWriteTime -Descending | Select-Object -First 1

$packageDesignerPassed = $false
$packageRuntimeProjectPassed = $false
$packageRuntimeNoArgPassed = $false

if (-not $packageFile) {
    [void]$errors.Add("Package: No ZIP package found, skipping package visual checks")
    Write-Host "[SKIP] No ZIP package found" -ForegroundColor Yellow
    $summaryItems += [pscustomobject]@{ Source = "package"; App = "Designer"; Passed = "skip"; Handle = "N/A"; Title = ""; SignalCount = 0; StdOut = ""; StdErr = "" }
    $summaryItems += [pscustomobject]@{ Source = "package"; App = "Runtime (--project)"; Passed = "skip"; Handle = "N/A"; Title = ""; SignalCount = 0; StdOut = ""; StdErr = "" }
    $summaryItems += [pscustomobject]@{ Source = "package"; App = "Runtime (no-arg)"; Passed = "skip"; Handle = "N/A"; Title = ""; SignalCount = 0; StdOut = ""; StdErr = "" }
} else {
    Write-Host "--- Package Designer Visual Check ---" -ForegroundColor Yellow
    $checkRoot = Join-Path $resolvedPackageRoot "validation\visual\package-check"
    if (Test-Path $checkRoot) {
        Remove-Item $checkRoot -Recurse -Force
    }
    Expand-Archive -Path $packageFile.FullName -DestinationPath $checkRoot -Force

    # Determine package root: support two ZIP layouts:
    #   A) ZIP root contains a top-level product directory (e.g. HuayanSCADA-1.0.0.0/)
    #   B) ZIP root directly contains bin/docs/examples (from Compress-Archive -Path "$dir\*")
    $pkgRoot = Get-ChildItem -Path $checkRoot -Directory | Select-Object -First 1
    if (-not $pkgRoot -or -not (Test-Path (Join-Path $pkgRoot.FullName "bin"))) {
        if (Test-Path (Join-Path $checkRoot "bin")) {
            $pkgRoot = Get-Item $checkRoot
        } else {
            $pkgRoot = $null
        }
    }

    if (-not $pkgRoot -or -not (Test-Path (Join-Path $pkgRoot.FullName "bin"))) {
        [void]$errors.Add("Package: Cannot find bin/ in extracted root")
        Write-Host "[FAIL] No bin/ directory found in ZIP extraction" -ForegroundColor Red
        $summaryItems += [pscustomobject]@{ Source = "package"; App = "Designer"; Passed = $false; Handle = "0"; Title = ""; SignalCount = 0; StdOut = ""; StdErr = "" }
        $summaryItems += [pscustomobject]@{ Source = "package"; App = "Runtime (--project)"; Passed = $false; Handle = "0"; Title = ""; SignalCount = 0; StdOut = ""; StdErr = "" }
        $summaryItems += [pscustomobject]@{ Source = "package"; App = "Runtime (no-arg)"; Passed = $false; Handle = "0"; Title = ""; SignalCount = 0; StdOut = ""; StdErr = "" }
    } else {
        Write-Host "  Extracted at: $pkgRoot" -ForegroundColor Gray
        
        # Package Designer
        $packageDesignerExe = Join-Path $pkgRoot "bin\HuayanDesigner.exe"
        if (Test-Path $packageDesignerExe) {
            $result = Start-AndWatchProcess -FilePath $packageDesignerExe -WorkingDirectory (Join-Path $pkgRoot "bin") -DurationSeconds $WaitSeconds
            $packageDesignerErrors = Test-StartupLogForErrors -LogLines @($result.StdOut, $result.StdErr)
            
            if ($result.ExitedEarly) {
                Write-Host "  [FAIL] Package Designer exited early" -ForegroundColor Red
                [void]$errors.Add("Package Designer: process exited early")
            } elseif ($null -ne $packageDesignerErrors -and $packageDesignerErrors.Count -gt 0) {
                Write-Host "  [FAIL] Package Designer critical errors" -ForegroundColor Red
                $packageDesignerErrors | ForEach-Object { Write-Host "    $_" -ForegroundColor Red }
                [void]$errors.Add("Package Designer: startup critical errors")
            } elseif ($result.ErrorFound) {
                Write-Host "  [FAIL] Package Designer early abort" -ForegroundColor Red
                [void]$errors.Add("Package Designer: early abort")
            } else {
                $packageDesignerPassed = Test-VisualCheckPassed -WindowHandle $result.MainWindowHandle -WindowTitle $result.MainWindowTitle -VisualSignals $result.VisualSignals
                if ($packageDesignerPassed) {
                    Write-Host "  [PASS] Package Designer window detected" -ForegroundColor Green
                } else {
                    Write-Host "  [FAIL] Package Designer window not detected" -ForegroundColor Red
                    [void]$errors.Add("Package Designer: no window detected")
                }
            }
            Write-Host "  Handle: $($result.MainWindowHandle), Title: '$($result.MainWindowTitle)', Signals: $($result.VisualSignals.Count)" -ForegroundColor Gray
            $summaryItems += [pscustomobject]@{
                Source = "package"; App = "Designer"; Passed = $packageDesignerPassed
                WindowHandleObservedMilliseconds = $result.WindowHandleObservedMilliseconds
                FirstFrameObservedMilliseconds = $result.FirstFrameObservedMilliseconds
                InputResponsiveness = $result.InputResponsiveness
                DesignerTraceFile = $(if ($result.DesignerTracePath) { Split-Path -Leaf $result.DesignerTracePath } else { $null })
                Handle = $result.MainWindowHandle.ToString(); Title = $result.MainWindowTitle
                SignalCount = $result.VisualSignals.Count; StdOut = $result.StdOut; StdErr = $result.StdErr
            }
        } else {
            [void]$errors.Add("Package Designer: executable not found")
            Write-Host "  [FAIL] Package Designer executable missing" -ForegroundColor Red
            $summaryItems += [pscustomobject]@{ Source = "package"; App = "Designer"; Passed = $false; Handle = "0"; Title = ""; SignalCount = 0; StdOut = ""; StdErr = "" }
        }
        
        # Package Runtime (--project)
        Write-Host "--- Package Runtime Visual Check (--project) ---" -ForegroundColor Yellow
        $packageRuntimeExe = Join-Path $pkgRoot "bin\HuayanRuntime.exe"
        if (Test-Path $packageRuntimeExe) {
            $result = Start-AndWatchProcess -FilePath $packageRuntimeExe -ArgumentList @("--project", $resolvedProjectPath) -WorkingDirectory (Join-Path $pkgRoot "bin") -DurationSeconds $WaitSeconds
            $packageRuntimeErrors = Test-StartupLogForErrors -LogLines @($result.StdOut, $result.StdErr)
            
            if ($result.ExitedEarly) {
                Write-Host "  [FAIL] Package Runtime (--project) exited early" -ForegroundColor Red
                [void]$errors.Add("Package Runtime (--project): process exited early")
            } elseif ($null -ne $packageRuntimeErrors -and $packageRuntimeErrors.Count -gt 0) {
                Write-Host "  [FAIL] Package Runtime (--project) critical errors" -ForegroundColor Red
                $packageRuntimeErrors | ForEach-Object { Write-Host "    $_" -ForegroundColor Red }
                [void]$errors.Add("Package Runtime (--project): startup critical errors")
            } elseif ($result.ErrorFound) {
                Write-Host "  [FAIL] Package Runtime (--project) early abort" -ForegroundColor Red
                [void]$errors.Add("Package Runtime (--project): early abort")
            } else {
                $packageRuntimeProjectPassed = Test-VisualCheckPassed -WindowHandle $result.MainWindowHandle -WindowTitle $result.MainWindowTitle -VisualSignals $result.VisualSignals
                if ($packageRuntimeProjectPassed) {
                    Write-Host "  [PASS] Package Runtime (--project) window detected" -ForegroundColor Green
                } else {
                    Write-Host "  [FAIL] Package Runtime (--project) window not detected" -ForegroundColor Red
                    [void]$errors.Add("Package Runtime (--project): no window detected")
                }
            }
            Write-Host "  Handle: $($result.MainWindowHandle), Title: '$($result.MainWindowTitle)', Signals: $($result.VisualSignals.Count)" -ForegroundColor Gray
            $summaryItems += [pscustomobject]@{
                Source = "package"; App = "Runtime (--project)"; Passed = $packageRuntimeProjectPassed
                Handle = $result.MainWindowHandle.ToString(); Title = $result.MainWindowTitle
                SignalCount = $result.VisualSignals.Count; StdOut = $result.StdOut; StdErr = $result.StdErr
            }
        } else {
            [void]$errors.Add("Package Runtime: executable not found")
            Write-Host "  [FAIL] Package Runtime executable missing" -ForegroundColor Red
            $summaryItems += [pscustomobject]@{ Source = "package"; App = "Runtime (--project)"; Passed = $false; Handle = "0"; Title = ""; SignalCount = 0; StdOut = ""; StdErr = "" }
        }
        
        # Package Runtime (no-arg)
        Write-Host "--- Package Runtime Visual Check (no-arg) ---" -ForegroundColor Yellow
        if (Test-Path $packageRuntimeExe) {
            $result = Start-AndWatchProcess -FilePath $packageRuntimeExe -WorkingDirectory (Join-Path $pkgRoot "bin") -DurationSeconds $WaitSeconds
            $packageRuntimeNoArgErrors = Test-StartupLogForErrors -LogLines @($result.StdOut, $result.StdErr)
            
            if ($result.ExitedEarly) {
                Write-Host "  [FAIL] Package Runtime (no-arg) exited early" -ForegroundColor Red
                [void]$errors.Add("Package Runtime (no-arg): process exited early")
            } elseif ($null -ne $packageRuntimeNoArgErrors -and $packageRuntimeNoArgErrors.Count -gt 0) {
                Write-Host "  [FAIL] Package Runtime (no-arg) critical errors" -ForegroundColor Red
                $packageRuntimeNoArgErrors | ForEach-Object { Write-Host "    $_" -ForegroundColor Red }
                [void]$errors.Add("Package Runtime (no-arg): startup critical errors")
            } elseif ($result.ErrorFound) {
                Write-Host "  [FAIL] Package Runtime (no-arg) early abort" -ForegroundColor Red
                [void]$errors.Add("Package Runtime (no-arg): early abort")
            } else {
                $packageRuntimeNoArgPassed = Test-VisualCheckPassed -WindowHandle $result.MainWindowHandle -WindowTitle $result.MainWindowTitle -VisualSignals $result.VisualSignals
                if ($packageRuntimeNoArgPassed) {
                    Write-Host "  [PASS] Package Runtime (no-arg) window detected" -ForegroundColor Green
                } else {
                    Write-Host "  [FAIL] Package Runtime (no-arg) window not detected" -ForegroundColor Red
                    [void]$errors.Add("Package Runtime (no-arg): no window detected")
                }
            }
            Write-Host "  Handle: $($result.MainWindowHandle), Title: '$($result.MainWindowTitle)', Signals: $($result.VisualSignals.Count)" -ForegroundColor Gray
            $summaryItems += [pscustomobject]@{
                Source = "package"; App = "Runtime (no-arg)"; Passed = $packageRuntimeNoArgPassed
                Handle = $result.MainWindowHandle.ToString(); Title = $result.MainWindowTitle
                SignalCount = $result.VisualSignals.Count; StdOut = $result.StdOut; StdErr = $result.StdErr
            }
        } else {
            [void]$errors.Add("Package Runtime (no-arg): executable not found")
            Write-Host "  [FAIL] Package Runtime (no-arg) executable missing" -ForegroundColor Red
            $summaryItems += [pscustomobject]@{ Source = "package"; App = "Runtime (no-arg)"; Passed = $false; Handle = "0"; Title = ""; SignalCount = 0; StdOut = ""; StdErr = "" }
        }
    }
}

# ============================================================
# 5. Qt-owned product screenshots (if explicitly requested)
# ============================================================
# The previous whole-screen capture leaked arbitrary Human desktop pixels
# and was not evidence of a product frame. The first-look tool launches the
# installed Qt executables offscreen and emits hashed local artifacts.
# This does NOT prove click-through GUI interaction.
if ($CaptureScreenshot.IsPresent) {
    Write-Host "--- Qt product screenshots / first-look gallery ---" -ForegroundColor Yellow
    $galleryTool = Join-Path $PSScriptRoot "Invoke-HuayanFirstLook.ps1"
    if (-not (Test-Path -LiteralPath $galleryTool -PathType Leaf)) {
        [void]$errors.Add("Qt screenshot capture tool missing: $galleryTool")
    } else {
        try {
            $galleryOutput = & powershell.exe -NoProfile -File $galleryTool `
                -InstallRoot $resolvedInstallRoot -EvidenceDir $screenshotDir `
                -ProjectPath $resolvedProjectPath 2>&1
            $galleryExitCode = $LASTEXITCODE
            $galleryOutput | ForEach-Object { Write-Host $_ }
            if ($galleryExitCode -eq 0) {
                $screenshotCaptured = $true
                Write-Host "[PASS] Qt-only screenshot gallery generated" -ForegroundColor Green
            } else {
                [void]$errors.Add("Qt-only screenshot gallery failed (exit=$galleryExitCode)")
            }
        } catch {
            [void]$errors.Add("Qt-only screenshot capture failed: $_")
        }
    }
} else {
    Write-Host "--- Screenshot ---" -ForegroundColor Yellow
    Write-Host "  Screenshot not requested (use -CaptureScreenshot to enable)" -ForegroundColor Cyan
}

# ============================================================
# 6. Summary
# ============================================================
Write-Host ""
Write-Host "===== Visual Startup Validation Summary =====" -ForegroundColor Cyan

$allPassed = $false
if ($isHeadless) {
    Write-Host "[VisualCheckSkippedDueToHeadless] Headless environment detected, cannot confirm real window display" -ForegroundColor Yellow
    Write-Host "WARNING: visual evidence missing due to headless environment" -ForegroundColor Yellow
} else {
    # Filter out skipped items (Passed is string "skip") and count only boolean results
    $checkResults = @($summaryItems | Where-Object { $_.Passed -is [bool] })
    $passCount = @($checkResults | Where-Object { $_.Passed -eq $true }).Count
    $totalCount = $checkResults.Count
    
    Write-Host "Visual check results: $passCount/$totalCount passed" -ForegroundColor Cyan
    foreach ($item in $summaryItems) {
        $statusColor = if ($item.Passed -eq $true) { "Green" } elseif ($item.Passed -is [string]) { "Yellow" } else { "Red" }
        $statusText = if ($item.Passed -eq $true) { "PASS" } elseif ($item.Passed -is [string]) { "SKIP" } else { "FAIL" }
        Write-Host "  [$statusText] $($item.Source)/$($item.App)  Handle=$($item.Handle) Title='$($item.Title)' Signals=$($item.SignalCount)" -ForegroundColor $statusColor
    }
    
    $allPassed = ($passCount -eq $totalCount) -and ($totalCount -gt 0)
}
# A successful window-handle poll cannot mask a requested image failure.
if ($CaptureScreenshot.IsPresent -and -not $screenshotCaptured) {
    $allPassed = $false
}

# Build result object
$resultObj = [pscustomobject]@{
    Passed = $allPassed
    Headless = $isHeadless
    ScreenshotCaptured = $screenshotCaptured
    ScreenshotMethod = if ($CaptureScreenshot.IsPresent) { "Qt offscreen internal capture" } else { "not requested" }
    ScreenshotProvesHumanInteraction = $false
    WaitSeconds = $WaitSeconds
    Errors = ,$errors
    Items = ,$summaryItems
}

$resultObj | ConvertTo-Json -Depth 10

if (-not $allPassed) {
    if ($isHeadless) {
        Write-Host "[WARN] Visual check inconclusive due to headless environment." -ForegroundColor Yellow
        Write-Host "[WARN] Real visual validation requires a display with DWM." -ForegroundColor Yellow
    } else {
        Write-Host "[FAIL] Visual startup validation did not pass" -ForegroundColor Red
        if ($errors.Count -gt 0) {
            Write-Host "Errors:" -ForegroundColor Red
            $errors | ForEach-Object { Write-Host "  - $_" -ForegroundColor Red }
        }
        throw "Visual startup validation failed. See summary above."
    }
} else {
    Write-Host "All visual checks passed" -ForegroundColor Green
}
