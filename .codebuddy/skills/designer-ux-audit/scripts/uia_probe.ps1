param(
  [Parameter(Mandatory=$true)][string]$Action,
  [int]$TargetPid = 0,
  [string]$Name = '',
  [string]$AutomationIdSuffix = '',
  [string]$Value = '',
  [string]$Out = '',
  [int]$Hwnd = 0,
  [switch]$ShowNoActivate
)

Add-Type -AssemblyName UIAutomationClient
Add-Type -AssemblyName UIAutomationTypes
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System;
using System.Runtime.InteropServices;
public static class UiaProbeNative {
  [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr hWnd, int nCmdShow);
  [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr hWnd, IntPtr hdcBlt, uint nFlags);
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr hWnd, out RECT lpRect);
  [StructLayout(LayoutKind.Sequential)] public struct RECT { public int Left; public int Top; public int Right; public int Bottom; }
}
"@

$rootElement = [System.Windows.Automation.AutomationElement]::RootElement
$topWindows = $rootElement.FindAll([System.Windows.Automation.TreeScope]::Children, [System.Windows.Automation.Condition]::TrueCondition)
$mainWindow = $null
foreach ($w in $topWindows) {
  if ($TargetPid -gt 0 -and $w.Current.ProcessId -ne $TargetPid) { continue }
  if ($w.Current.Name -eq 'Huayan Designer') { $mainWindow = $w; break }
}
if (-not $mainWindow) {
  foreach ($w in $topWindows) {
    if ($TargetPid -gt 0 -and $w.Current.ProcessId -eq $TargetPid) { $mainWindow = $w; break }
  }
}
if (-not $mainWindow -and $Action -ne 'windows') {
  Write-Output 'NO_TARGET_WINDOW'
  exit 2
}

function Get-Elements([System.Windows.Automation.ControlType]$type) {
  $condition = New-Object System.Windows.Automation.PropertyCondition([System.Windows.Automation.AutomationElement]::ControlTypeProperty, $type)
  $elements = $mainWindow.FindAll([System.Windows.Automation.TreeScope]::Descendants, $condition)
  return ,$elements
}

function Show-WindowInfo() {
  foreach ($w in $topWindows) {
    if ($TargetPid -gt 0 -and $w.Current.ProcessId -ne $TargetPid) { continue }
    $r = $w.Current.BoundingRectangle
    Write-Output ('WINDOW hwnd=' + $w.Current.NativeWindowHandle + ' pid=' + $w.Current.ProcessId + ' name=[' + $w.Current.Name + '] rect=' + [int]$r.X + ',' + [int]$r.Y + ' ' + [int]$r.Width + 'x' + [int]$r.Height)
  }
}

switch ($Action) {
  'windows' { Show-WindowInfo }

  'buttons' {
    $items = Get-Elements ([System.Windows.Automation.ControlType]::Button)
    for ($i = 0; $i -lt $items.Count; $i++) {
      $e = $items.Item($i)
      Write-Output ('BUTTON [' + $e.Current.Name + '] aid=[' + $e.Current.AutomationId + '] enabled=' + $e.Current.IsEnabled + ' offscreen=' + $e.Current.IsOffscreen)
    }
  }

  'edits' {
    $items = Get-Elements ([System.Windows.Automation.ControlType]::Edit)
    for ($i = 0; $i -lt $items.Count; $i++) {
      $e = $items.Item($i)
      Write-Output ('EDIT [' + $e.Current.Name + '] aid=[' + $e.Current.AutomationId + ']')
    }
  }

  'invoke' {
    $items = Get-Elements ([System.Windows.Automation.ControlType]::Button)
    for ($i = 0; $i -lt $items.Count; $i++) {
      $e = $items.Item($i)
      $nameMatch = $Name.Length -gt 0 -and $e.Current.Name -eq $Name
      $aidMatch = $AutomationIdSuffix.Length -gt 0 -and $e.Current.AutomationId -like ('*' + $AutomationIdSuffix)
      if ($nameMatch -or $aidMatch) {
        try {
          $e.GetCurrentPattern([System.Windows.Automation.InvokePattern]::Pattern).Invoke()
          Write-Output ('INVOKED [' + $e.Current.Name + '] aid=[' + $e.Current.AutomationId + ']')
          exit 0
        } catch {
          Write-Output ('INVOKE_ERROR ' + $_.Exception.Message)
          exit 3
        }
      }
    }
    Write-Output 'NOT_FOUND'
    exit 4
  }

  'set-edit' {
    $items = Get-Elements ([System.Windows.Automation.ControlType]::Edit)
    for ($i = 0; $i -lt $items.Count; $i++) {
      $e = $items.Item($i)
      $nameMatch = $Name.Length -gt 0 -and $e.Current.Name -eq $Name
      $aidMatch = $AutomationIdSuffix.Length -gt 0 -and $e.Current.AutomationId -like ('*' + $AutomationIdSuffix)
      if ($nameMatch -or $aidMatch) {
        try {
          $e.GetCurrentPattern([System.Windows.Automation.ValuePattern]::Pattern).SetValue($Value)
          Write-Output ('SET [' + $e.Current.Name + '] aid=[' + $e.Current.AutomationId + '] value=[' + $Value + ']')
          exit 0
        } catch {
          Write-Output ('SET_ERROR ' + $_.Exception.Message)
          exit 3
        }
      }
    }
    Write-Output 'NOT_FOUND'
    exit 4
  }

  'capture' {
    $targetHwnd = $Hwnd
    if ($targetHwnd -eq 0) { $targetHwnd = [long]$mainWindow.Current.NativeWindowHandle }
    $h = [IntPtr]$targetHwnd
    if ($ShowNoActivate) { [UiaProbeNative]::ShowWindow($h, 4) | Out-Null }
    $r = New-Object UiaProbeNative+RECT
    [UiaProbeNative]::GetWindowRect($h, [ref]$r) | Out-Null
    $w = $r.Right - $r.Left
    $ht = $r.Bottom - $r.Top
    if ($w -le 0 -or $ht -le 0) {
      Write-Output ('BAD_RECT ' + $w + 'x' + $ht)
      exit 5
    }
    $bmp = New-Object System.Drawing.Bitmap($w, $ht)
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $hdc = $g.GetHdc()
    $ok = [UiaProbeNative]::PrintWindow($h, $hdc, 0x00000002)
    $g.ReleaseHdc($hdc)
    $g.Dispose()
    if ($Out.Length -eq 0) { $Out = 'designer-audit-capture.png' }
    $bmp.Save($Out, [System.Drawing.Imaging.ImageFormat]::Png)
    $bmp.Dispose()
    Write-Output ('CAPTURE hwnd=' + $targetHwnd + ' rect=' + $w + 'x' + $ht + ' ok=' + $ok + ' out=' + $Out)
  }

  default {
    Write-Output ('UNKNOWN_ACTION ' + $Action)
    exit 1
  }
}
