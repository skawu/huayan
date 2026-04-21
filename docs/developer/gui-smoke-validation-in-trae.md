# GUI Smoke Validation in Trae Environment

## 1. Why PR-BI-REVIEW Failed Verification

In PR-BI-REVIEW, 4 documentation files were updated and pushed, but smoke verification did not pass. Both Designer and Runtime Qt GUI applications exited immediately after startup (AliveAfterWait=false), blocking final acceptance.

## 2. Root Cause in Trae Environment

**Root Cause: Trae sandbox is headless - no GUI display device available.**

Qt GUI applications require a display device (Windows GDI/Win32 or Wayland/X11). When no display device is detected, Qt applications exit immediately with error code -1.

Original smoke scripts used WindowStyle=Hidden to hide windows, but did not configure Qt's headless platform parameter, causing Qt to still attempt to find a display device.

## 3. Smoke Scripts Current State and How They Work

### Invoke-DesignerSmoke.ps1
- Launches SCADADesigner.exe
- Working directory: installRoot (e.g. uild/pr-bh-fix-3/install)
- Wait duration: 2 seconds default (configurable via -DurationSeconds)
- Environment: QT_QUICK_CONTROLS_STYLE=Basic
- **Fixed**: Added QT_QPA_PLATFORM=offscreen

### Invoke-RuntimeSmoke.ps1
- Launches SCADARuntime.exe
- Arguments: --project examples/projects/regression/mvp-configuration-loop.huayan.json
- Working directory: installRoot
- Wait duration: 2 seconds default
- Environment: QT_QUICK_CONTROLS_STYLE=Basic
- **Fixed**: Added QT_QPA_PLATFORM=offscreen

### Common.ps1 (Invoke-ShortProcess function)
- Starts process, waits for specified duration, checks if process is still alive via Get-Process
- If alive, script actively calls Stop-Process to terminate
- Captures stdout/stderr via RedirectStandardOutput and RedirectStandardError
- Returns [AliveAfterWait, StdOut, StdErr]

## 4. Why QT_QPA_PLATFORM=offscreen

QT_QPA_PLATFORM selects Qt's platform plugin.

| Value | Description | Use Case |
|-------|-------------|----------|
| offscreen | Headless rendering, no real window | CI/CD, Trae sandbox, automated testing |
| minimal | Minimal platform, no display dependency | Similar to offscreen but lighter |
| windows | Windows desktop (default) | Host machines with GUI |

Chose offscreen over minimal: offscreen is Qt's officially recommended platform for automated testing, providing more realistic Qt Quick simulation without creating windows. This aligns with smoke verification goals (verify app can start and survive, not verify UI rendering).

## 5. How to Diagnose Failure Types

### Headless Issue (offscreen/minimal not set)
- Process starts and immediately exits
- stderr may be empty or contain Win32 errors
- Exit code is -1 or 1
- **Solution**: Set QT_QPA_PLATFORM=offscreen

### Qt Platform Plugin Missing (qwindows.dll etc.)
- stderr contains errors like QWindowsPlugin: cannot load...
- Process starts but quickly crashes
- **Solution**: Verify windeployqt correctly deployed all plugins

### WorkingDirectory / Path Issues
- stderr may contain QML: Cannot find... or file not found errors
- Process starts but crashes quickly
- **Solution**: Verify WorkingDirectory is install root and Qt plugin paths are correct

### Genuine Process Crash
- stderr has clear exception stack
- Exit code is non-zero
- **Solution**: Debug code or Qt runtime

## 6. How to Run Smoke in Trae

### Designer smoke
`powershell
powershell -ExecutionPolicy Bypass -File "tools\validation\smoke\Invoke-DesignerSmoke.ps1" -InstallRoot "build\pr-bh-fix-3\install" -DurationSeconds 4
`

### Runtime smoke
`powershell
powershell -ExecutionPolicy Bypass -File "tools\validation\smoke\Invoke-RuntimeSmoke.ps1" -InstallRoot "build\pr-bh-fix-3\install" -DurationSeconds 4
`

### Combined regression
`powershell
powershell -ExecutionPolicy Bypass -File "tools\validation\Invoke-MvpRegression.ps1"
`

## 7. Smoke Verification Criteria

| Field | Meaning |
|-------|---------|
| AliveAfterWait=true | Process still alive after wait duration, smoke **PASSED** |
| AliveAfterWait=false | Process exited before wait duration, smoke **FAILED** |
| StdErr non-empty | May contain error info, needs manual analysis |

Note: In offscreen mode, processes can survive normally and be stopped by scripts, but no GUI windows will appear - this is expected behavior.
