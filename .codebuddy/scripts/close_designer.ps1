$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName UIAutomationClient
Add-Type -AssemblyName UIAutomationTypes

$rootElement = [System.Windows.Automation.AutomationElement]::RootElement
$processes = @(Get-Process -Name HuayanDesigner -ErrorAction SilentlyContinue)
foreach ($process in $processes) {
    $process.CloseMainWindow() | Out-Null
    Start-Sleep -Milliseconds 800
    $buttonCondition = New-Object System.Windows.Automation.PropertyCondition(
        [System.Windows.Automation.AutomationElement]::ControlTypeProperty,
        [System.Windows.Automation.ControlType]::Button)
    $windows = $rootElement.FindAll(
        [System.Windows.Automation.TreeScope]::Children,
        [System.Windows.Automation.Condition]::TrueCondition)
    foreach ($window in $windows) {
        if ($window.Current.ProcessId -ne $process.Id) { continue }
        $buttons = $window.FindAll(
            [System.Windows.Automation.TreeScope]::Descendants,
            $buttonCondition)
        for ($i = 0; $i -lt $buttons.Count; $i++) {
            $button = $buttons.Item($i)
            if ($button.Current.Name -like '*放弃*') {
                try { $button.GetCurrentPattern([System.Windows.Automation.InvokePattern]::Pattern).Invoke() } catch {}
            }
        }
    }
}
Start-Sleep -Seconds 2
Write-Output ('DESIGNER_PROCESSES=' + @(Get-Process -Name HuayanDesigner -ErrorAction SilentlyContinue).Count)
