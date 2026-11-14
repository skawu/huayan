# #1177 D1: inspect and invoke real Qt Quick accessibility actions through Windows UIA.
# No SetForegroundWindow, SendInput, PostMessage, desktop switch or mouse synthesis.
# Requires Windows PowerShell 5.1 / .NET Framework UIAutomation assemblies.
# Example (from repository root, after starting HuayanDesigner.exe):
#   powershell -NoProfile -File tools/test_designer_uia.ps1 -TargetPid 12345
#   powershell -NoProfile -File tools/test_designer_uia.ps1 -TargetPid 12345 -IsolatedSession -Action Invoke -ControlName "打开样例工程"
#   powershell -NoProfile -File tools/test_designer_uia.ps1 -TargetPid 12345 -IsolatedSession -Action SetValue -ControlName "已签名发布凭证文件" -Value "C:\\evidence\\bundle.json"
# The script writes an evidence JSON file. INVOKE_SENT means only UIA API returned,
# never that the engineering project was changed. Use -ExpectName to assert an
# observable post-action control; canonical save / publish must be checked separately.

[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)][ValidateRange(1, 2147483647)][int]$TargetPid,
    [ValidateSet("Inspect", "Invoke", "SetValue")][string]$Action = "Inspect",
    [string]$ControlName = "",
    [string]$Value = "",
    [string]$ExpectName = "",
    [switch]$IsolatedSession,
    [string]$EvidenceDir = "tmp/uia-evidence"
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"
$exitCode = 3
$report = [ordered]@{
    contract = "huayan.uia-evidence/1"
    targetPid = $TargetPid
    requestedAction = $Action
    controlName = $ControlName
    expectName = $ExpectName
    isolatedSessionClaim = [bool]$IsolatedSession
    timestampUtc = [DateTime]::UtcNow.ToString("o")
    status = "NOT_STARTED"
    before = @()
    after = @()
    detail = ""
}
try {
    Add-Type -AssemblyName UIAutomationClient
    Add-Type -AssemblyName UIAutomationTypes
    $root = [System.Windows.Automation.AutomationElement]::RootElement
    $windows = $root.FindAll([System.Windows.Automation.TreeScope]::Children, [System.Windows.Automation.Condition]::TrueCondition)
    $window = $null
    foreach ($w in $windows) {
        try {
            if ($w.Current.ProcessId -eq $TargetPid -and
                $w.Current.ControlType -eq [System.Windows.Automation.ControlType]::Window) {
                $window = $w
                break
            }
        } catch {
            # A concurrent GUI may dispose its UIA provider while enumerating.
        }
    }
    if ($null -eq $window) {
        throw "UIA_WINDOW_NOT_FOUND: no top-level Window in the current interactive session for PID $TargetPid"
    }

    $report.windowName = $window.Current.Name
    function Get-ControlSnapshot([System.Windows.Automation.AutomationElement]$parent) {
        $nodes = $parent.FindAll(
            [System.Windows.Automation.TreeScope]::Descendants,
            [System.Windows.Automation.Condition]::TrueCondition)
        $result = New-Object System.Collections.ArrayList
        foreach ($node in $nodes) {
            try {
                $name = [string]$node.Current.Name
                $id = [string]$node.Current.AutomationId
                $kind = [string]$node.Current.ControlType.ProgrammaticName
                $supported = @($node.GetSupportedPatterns() | ForEach-Object { $_.ProgrammaticName })
                if ($name -or $id -or $supported.Count -gt 0) {
                    [void]$result.Add([pscustomobject]@{
                        name = $name
                        automationId = $id
                        controlType = $kind
                        isEnabled = [bool]$node.Current.IsEnabled
                        patterns = $supported
                    })
                }
            } catch {
                # Ignore a stale node; never manufacture a UIA action result.
            }
        }
        return @($result.ToArray())
    }

    $report.before = @(Get-ControlSnapshot $window)
    $report.controlCountBefore = $report.before.Count
    if ($Action -ne "Inspect") {
        if (-not $IsolatedSession) {
            throw "UIA_ACTION_REQUIRES_ISOLATED_SESSION: explicit -IsolatedSession and an authorized dedicated RDP session are required"
        }
        # A CLI flag alone cannot prove desktop isolation. In particular a
        # non-focused Qt window on the Human's console remains the same desktop
        # and MUST NOT receive active UIAutomation actions.
        Add-Type -TypeDefinition @'
using System;
using System.Runtime.InteropServices;
public static class HuayanUiaSessionGuard {
    [DllImport("kernel32.dll")]
    public static extern UInt32 WTSGetActiveConsoleSessionId();
}
'@
        $consoleSessionId = [HuayanUiaSessionGuard]::WTSGetActiveConsoleSessionId()
        $targetProcess = Get-Process -Id $TargetPid -ErrorAction Stop
        $targetSessionId = [int]$targetProcess.SessionId
        $callerSessionId = [int]([System.Diagnostics.Process]::GetCurrentProcess().SessionId)
        $report.targetSessionId = $targetSessionId
        $report.callerSessionId = $callerSessionId
        $report.consoleSessionId = $consoleSessionId
        if ($targetSessionId -ne $callerSessionId) {
            throw "UIA_SESSION_MISMATCH: run the UIA client INSIDE the same dedicated RDP session as Designer"
        }
        if ($consoleSessionId -eq [UInt32]::MaxValue -or
            $targetSessionId -eq $consoleSessionId) {
            throw "UIA_CONSOLE_SESSION_REJECTED: active console is not a proven isolated RDP test session"
        }
        # Session separation prevents accidental physical-console actions,
        # but does not grant permission to use someone else's RDP session.
        # The test operator must separately verify authorization for this VM.
    }
    if ($Action -eq "Inspect") {
        $report.status = "INSPECTED_NOT_INTERACTED"
        $exitCode = 0
    } else {
        if ([string]::IsNullOrWhiteSpace($ControlName)) {
            throw "UIA_CONTROL_NAME_REQUIRED: -ControlName is mandatory for Invoke or SetValue"
        }
        $matchedElements = New-Object System.Collections.ArrayList
        $nodes = $window.FindAll([System.Windows.Automation.TreeScope]::Descendants,
            [System.Windows.Automation.Condition]::TrueCondition)
        foreach ($node in $nodes) {
            try {
                if ($node.Current.Name -ceq $ControlName) {
                    [void]$matchedElements.Add($node)
                }
            } catch {}
        }
        if ($matchedElements.Count -ne 1) {
            throw "UIA_TARGET_AMBIGUOUS_OR_MISSING: name '$ControlName' matched $($matchedElements.Count) elements"
        }
        $target = [System.Windows.Automation.AutomationElement]$matchedElements[0]
        if (-not $target.Current.IsEnabled) {
            throw "UIA_TARGET_DISABLED: $ControlName"
        }
        $pattern = $null
        if ($Action -eq "Invoke") {
            if (-not $target.TryGetCurrentPattern(
                [System.Windows.Automation.InvokePattern]::Pattern, [ref]$pattern)) {
                throw "UIA_INVOKE_PATTERN_MISSING: $ControlName"
            }
            ([System.Windows.Automation.InvokePattern]$pattern).Invoke()
        } else {
            if (-not $target.TryGetCurrentPattern(
                [System.Windows.Automation.ValuePattern]::Pattern, [ref]$pattern)) {
                throw "UIA_VALUE_PATTERN_MISSING: $ControlName"
            }
            $valuePattern = [System.Windows.Automation.ValuePattern]$pattern
            if ($valuePattern.Current.IsReadOnly) {
                throw "UIA_VALUE_READ_ONLY: $ControlName"
            }
            $valuePattern.SetValue($Value)
        }
        # UIA accepted the action. Do not confuse this with successful product
        # behavior: verify a visible UI state change and the real .hy/manifest.
        Start-Sleep -Milliseconds 400
        $report.after = @(Get-ControlSnapshot $window)
        $report.controlCountAfter = $report.after.Count
        if ($ExpectName) {
            if (@($report.after | Where-Object { $_.name -ceq $ExpectName }).Count -lt 1) {
                throw "UIA_POSTCONDITION_NOT_MET: expected accessible control '$ExpectName'"
            }
            $report.status = "UIA_ACTION_AND_POSTCONDITION_OBSERVED"
        } else {
            $report.status = "UIA_ACTION_SENT_PRODUCT_SEMANTICS_NOT_VERIFIED"
        }
        $exitCode = 0
    }
} catch {
    $report.status = "FAILED"
    $report.detail = $_.Exception.Message
    Write-Error -ErrorAction Continue $report.detail
} finally {
    $outRoot = [System.IO.Path]::GetFullPath($EvidenceDir)
    [void][System.IO.Directory]::CreateDirectory($outRoot)
    $file = Join-Path $outRoot ("uia-" + $TargetPid + "-" + [DateTime]::UtcNow.ToString("yyyyMMdd-HHmmssfff") + ".json")
    $report | ConvertTo-Json -Depth 8 | Set-Content -LiteralPath $file -Encoding UTF8
    Write-Host "UIA_EVIDENCE=$file"
    Write-Host "UIA_STATUS=$($report.status)"
}
exit $exitCode
