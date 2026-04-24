param(
    [string[]]$Files = @(
        "docs/product/v1-commercial-scada-definition.md",
        "docs/product/business-architecture-v1.md",
        "docs/product/v1-feature-list.md",
        "docs/product/version-roadmap-v1.md",
        "docs/documentation-map.md",
        "docs/architecture/v1-delivery-workstreams.md",
        "docs/architecture/technical-architecture-v1.md",
        "docs/architecture/business-tech-directory-mapping-v1.md",
        "docs/architecture/repository-structure-v1-map.md",
        "docs/developer/developer-quickstart.md",
        "docs/developer/vscode-cmake-workflow.md",
        "docs/developer/v1-build-run-package-guide.md",
        "docs/developer/secondary-development-guide-v1.md",
        "docs/user/user-manual-v1-outline.md",
        "docs/user/quick-start-from-package-v1.md",
        "docs/user/sample-projects-v1.md",
        "docs/design/product-design-system-v1.md",
        "docs/design/brand-system-v1.md",
        "docs/design/design-tokens-v1.md",
        "docs/design/component-library-phase-1.md",
        "docs/design/component-library-phase-2.md",
        "docs/design/v1-required-components.md",
        "docs/product/mvp-sample-project.md",
        "docs/archive/process/configuration-mvp-phase-3.md",
        "docs/release/release-gates-v1.md",
        "designer/qml/app/HyDesignerWindow.qml",
        "designer/qml/app/HyDesignerApp.qml",
        "designer/qml/components/DesignerCanvasPanel.qml",
        "designer/qml/components/DesignerWorkspacePane.qml",
        "runtime/qml/components/common/IndustrialEventList.qml",
        "runtime/qml/components/common/HyMetricCard.qml",
        "runtime/qml/components/common/HyPageHeader.qml",
        "runtime/qml/components/common/HyAlarmTable.qml",
        "runtime/qml/components/common/HyPanelSurface.qml",
        "runtime/qml/components/common/IndustrialRegionPanel.qml",
        "runtime/qml/components/common/IndustrialSideStatusPanel.qml",
        "runtime/qml/components/common/HyStatusCard.qml",
        "runtime/qml/components/common/HyStatusLight.qml",
        "runtime/qml/components/common/HySummaryStrip.qml",
        "runtime/qml/components/common/HyActionEntry.qml",
        "runtime/qml/components/common/HyLabeledValue.qml",
        "runtime/qml/components/common/IndustrialTrendPanel.qml",
        "runtime/qml/components/video/IndustrialVideoTile.qml",
        "runtime/qml/components/video/IndustrialVideoP0HeaderSection.qml",
        "runtime/qml/components/video/IndustrialVideoP0OperationsRail.qml",
        "runtime/qml/components/video/IndustrialVideoP0WallSection.qml",
        "runtime/qml/components/overview/IndustrialOverviewHeaderSection.qml",
        "runtime/qml/components/overview/IndustrialOverviewMainRegion.qml",
        "runtime/qml/components/overview/IndustrialOverviewSummaryRail.qml",
        "runtime/templates/IndustrialVideoTemplate.qml",
        "runtime/templates/IndustrialOverviewTemplate.qml",
        "runtime/templates/IndustrialProcessTemplate.qml",
        "runtime/templates/IndustrialDetailTemplate.qml",
        "runtime/templates/IndustrialVideoP0Template.qml",
        "runtime/qml/components/video/IndustrialVideoP0JointBand.qml",
        "tools/validation/Invoke-EncodingCheck.ps1",
        "tools/validation/regression/Invoke-V1SampleProjects.ps1",
        "examples/projects/README.md",
        "examples/projects/v1/README.md",
        "examples/projects/v1/scenarios/README.md",
        "examples/projects/v1/huayan-v1-baseline.huayan.json",
        "examples/projects/v1/scenarios/conveyor-line-monitoring.huayan.json",
        "examples/projects/v1/scenarios/pump-station-monitoring.huayan.json",
        "examples/projects/v1/scenarios/silo-storage-monitoring.huayan.json",
        "examples/projects/v1/scenarios/video-joint-monitoring.huayan.json",
        "examples/projects/v1/scenarios/power-environment-monitoring.huayan.json",
        "examples/projects/experimental/README.md",
        "examples/projects/regression/mvp-configuration-loop.huayan.json"
    )
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
$utf8Strict = New-Object System.Text.UTF8Encoding($false, $true)

$requiredByFile = @{
    "docs/product/v1-commercial-scada-definition.md" = @("V1", "Designer", "Runtime", "ProjectDocument")
    "docs/product/business-architecture-v1.md" = @("Runtime", "IEC 61499", "SCADA", "V1")
    "docs/product/v1-feature-list.md" = @("V1.0.0.0", "RuntimeDataBridge", "Done", "In Progress")
    "docs/product/version-roadmap-v1.md" = @("V1.0.0.0", "RuntimeDataBridge", "V1.1", "V1.2")
    "docs/documentation-map.md" = @("documentation-map.md", "v1-feature-list.md", "release-gates-v1.md", "examples/projects/v1/scenarios/")
    "docs/architecture/v1-delivery-workstreams.md" = @("Qt 6", "Designer", "Runtime", "IEC 61499")
    "docs/architecture/technical-architecture-v1.md" = @("ProjectDocument", "Metadata Registry", "designer/qml/app", "runtime/qml/app")
    "docs/architecture/business-tech-directory-mapping-v1.md" = @("designer/qml/app", "runtime/qml/components/common", "ProjectDocument", "examples/projects/v1")
    "docs/architecture/repository-structure-v1-map.md" = @("designer/qml", "runtime/qml", "tools/product", "examples/projects/regression")
    "docs/developer/developer-quickstart.md" = @("Invoke-LocalBuild.ps1", "Invoke-ProductPipeline.ps1", "examples/projects/v1", "examples/projects/regression")
    "docs/developer/vscode-cmake-workflow.md" = @("VSCode", "Ctrl+Shift+P", "CMake:", "build/", "CMake Tools")
    "docs/developer/v1-build-run-package-guide.md" = @("install", "package", "smoke", "regression")
    "docs/developer/secondary-development-guide-v1.md" = @("metadata", "runtimeEntry", "BindingModel", "ActionModel", "ProjectDocument")
    "docs/user/user-manual-v1-outline.md" = @("Designer", "Runtime", "huayan-v1-baseline.huayan.json", "V1.0.0.0")
    "docs/user/quick-start-from-package-v1.md" = @("SCADADesigner.exe", "SCADARuntime.exe", "examples/projects/v1/scenarios", "README_CN.md")
    "docs/user/sample-projects-v1.md" = @("scenarios", "Invoke-V1SampleProjects.ps1", "RuntimeDataBridge", "bindingModels")
    "docs/design/product-design-system-v1.md" = @("V1", "HySharedDesignTokens.qml", "HyDesignTokens.qml", "Huayan SCADA")
    "docs/design/brand-system-v1.md" = @("Huayan SCADA", "Designer", "Runtime")
    "docs/design/design-tokens-v1.md" = @("HyDesignTokens.qml", "HySharedDesignTokens.qml", "spaceMd", "fontMd")
    "docs/design/component-library-phase-1.md" = @("HyPanelContainer", "HyMetricCardBase", "Header + KPI")
    "docs/design/component-library-phase-2.md" = @("DesignerBindingsActionsPanel", "IndustrialVideoP0OperationsRail", "runtime/qml/components/video")
    "docs/design/v1-required-components.md" = @("IndustrialAlarmTable", "IndustrialStatusCard", "HyActionEntry", "HyLabeledValue")
    "docs/product/mvp-sample-project.md" = @("bindingModels", "actionModels", "Runtime", "Designer")
    "docs/archive/process/configuration-mvp-phase-3.md" = @("MVP Phase 3", "binding", "action", "regression")
    "docs/release/release-gates-v1.md" = @("V1.0.0.0", "v1-feature-list.md", "Invoke-V1SampleProjects.ps1", "sample-projects-v1.md")
    "designer/qml/app/HyDesignerWindow.qml" = @("DesignerWorkspacePane", "canvasViewportRef", "canvasDropZoneRef", "canvasItemsLayerRef")
    "designer/qml/app/HyDesignerApp.qml" = @("HyDesignerWindow", "Huayan SCADA Designer")
    "designer/qml/components/DesignerCanvasPanel.qml" = @("DesignerCanvasToolbar", "DesignerBottomPanel", "canvasViewportItem", "canvasDropZoneItem")
    "designer/qml/components/DesignerWorkspacePane.qml" = @("DesignerLeftPanel", "DesignerCanvasPanel", "DesignerInspectorPanel", "designerContext")
    "runtime/qml/components/common/IndustrialEventList.qml" = @("events", "rowColor", "lineColor", "text")
    "runtime/qml/components/common/HyMetricCard.qml" = @("title", "value", "unit", "toneColor")
    "runtime/qml/components/common/HyPageHeader.qml" = @("statusItems", "subtitle", "accentColor", "statusPanelColor")
    "runtime/qml/components/common/HyAlarmTable.qml" = @("warning-triangle", "status-node", "rows", "message")
    "runtime/qml/components/common/HyPanelSurface.qml" = @("title", "subtitle", "contentData", "lineColor")
    "runtime/qml/components/common/IndustrialRegionPanel.qml" = @("title", "subtitle", "accentColor", "textColor")
    "runtime/qml/components/common/IndustrialSideStatusPanel.qml" = @("title", "items", "lineColor", "iconSource")
    "runtime/qml/components/common/HyStatusCard.qml" = @("title", "value", "toneColor", "panelColor")
    "runtime/qml/components/common/HyStatusLight.qml" = @("state", "showLabel", "iconSource", "status-node")
    "runtime/qml/components/common/HySummaryStrip.qml" = @("items", "blockSpacing", "description", "tone")
    "runtime/qml/components/common/HyActionEntry.qml" = @("actionTriggered", "text", "hint", "MouseArea")
    "runtime/qml/components/common/HyLabeledValue.qml" = @("label", "value", "unit", "Row")
    "runtime/qml/components/common/IndustrialTrendPanel.qml" = @("summaryValue", "summaryLabel", "trend-line", "accentColor")
    "runtime/qml/components/video/IndustrialVideoTile.qml" = @("video-frame", "camera-cctv-realistic", "alert-badge", "footerText")
    "runtime/qml/components/video/IndustrialVideoP0HeaderSection.qml" = @("CommonComponents", "IndustrialPageHeader", "JOINT VIDEO COMMAND")
    "runtime/qml/components/video/IndustrialVideoP0OperationsRail.qml" = @("CommonComponents", "IndustrialAlarmTable", "Operations Rail", "Monitor Status")
    "runtime/qml/components/video/IndustrialVideoP0WallSection.qml" = @("IndustrialVideoTile", "Joint Video Wall", "JOINT WATCH", "camera-cctv-realistic")
    "runtime/qml/components/overview/IndustrialOverviewHeaderSection.qml" = @("CommonComponents", "IndustrialPageHeader", "sectionTag", "OVERVIEW P0")
    "runtime/qml/components/overview/IndustrialOverviewMainRegion.qml" = @("CommonComponents", "ProcessComponents", "IndustrialStatusCard", "IndustrialSiloUnit")
    "runtime/qml/components/overview/IndustrialOverviewSummaryRail.qml" = @("CommonComponents", "IndustrialAlarmTable", "State Rail", "Priority Alarm / Event Queue")
    "runtime/templates/IndustrialVideoTemplate.qml" = @("CommonComponents", "VideoComponents", "IndustrialVideoTile", "IndustrialAlarmTable")
    "runtime/templates/IndustrialOverviewTemplate.qml" = @("CommonComponents", "IndustrialPageHeader", "CENTRAL CONTROL OVERVIEW")
    "runtime/templates/IndustrialProcessTemplate.qml" = @("CommonComponents", "IndustrialPageHeader", "P0 MAINLINE CONVEYING CONTROL")
    "runtime/templates/IndustrialDetailTemplate.qml" = @("CommonComponents", "IndustrialPageHeader", "UTILITY SYSTEM DETAIL")
    "runtime/templates/IndustrialVideoP0Template.qml" = @("VideoComponents", "IndustrialVideoP0HeaderSection", "IndustrialVideoP0JointBand")
    "runtime/qml/components/video/IndustrialVideoP0JointBand.qml" = @("JOINT MONITOR BAND", "dispatch", "field", "tone")
    "tools/validation/Invoke-EncodingCheck.ps1" = @("DesignerCanvasPanel.qml", "IndustrialVideoP0JointBand.qml", "FilesChecked", "utf8Valid")
    "tools/validation/regression/Invoke-V1SampleProjects.ps1" = @("ScenarioProjects", "ActionEntryCount", "LabeledValueCount", "Invoke-RuntimeSmoke.ps1")
    "examples/projects/README.md" = @("regression/", "v1/", "experimental/")
    "examples/projects/v1/README.md" = @("V1.0.0.0", "huayan-v1-baseline.huayan.json", "scenarios", "Invoke-V1SampleProjects.ps1")
    "examples/projects/v1/scenarios/README.md" = @("conveyor-line-monitoring", "pump-station-monitoring", "video-joint-monitoring")
    "examples/projects/v1/huayan-v1-baseline.huayan.json" = @("""page-overview""", """page-video""", """page-detail""", """bindingModels""", """actionModels""", """dispatch_mode""", """scenarioRefs""")
    "examples/projects/v1/scenarios/conveyor-line-monitoring.huayan.json" = @("""bindingModels""", """actionModels""", """line_alarm_rows""", """IndustrialSummaryStrip""")
    "examples/projects/v1/scenarios/pump-station-monitoring.huayan.json" = @("""bindingModels""", """actionModels""", """pump_alarm_rows""", """IndustrialAlarmTable""")
    "examples/projects/v1/scenarios/silo-storage-monitoring.huayan.json" = @("""bindingModels""", """actionModels""", """silo_alarm_rows""", """IndustrialStatusCard""")
    "examples/projects/v1/scenarios/video-joint-monitoring.huayan.json" = @("""bindingModels""", """actionModels""", """video_monitor_items""", """IndustrialVideoP0OperationsRail""")
    "examples/projects/v1/scenarios/power-environment-monitoring.huayan.json" = @("""bindingModels""", """actionModels""", """power_alarm_rows""", """IndustrialMetricCard""")
    "examples/projects/experimental/README.md" = @("experimental", "README")
    "examples/projects/regression/mvp-configuration-loop.huayan.json" = @("""bindingModels""", """actionModels""", """IndustrialStatusCard""", """setProperty""")
}

$results = @()
$failed = $false

foreach ($relativePath in $Files) {
    $absolutePath = Join-Path $repoRoot $relativePath
    $result = [ordered]@{
        file = $relativePath
        exists = Test-Path $absolutePath
        utf8Valid = $false
        hasUtf8Bom = $false
        requiredMarkersMissing = @()
        jsonValid = $true
    }

    if (-not $result.exists) {
        $failed = $true
        $results += [pscustomobject]$result
        continue
    }

    $bytes = [System.IO.File]::ReadAllBytes($absolutePath)
    if ($bytes.Length -ge 3 -and $bytes[0] -eq 0xEF -and $bytes[1] -eq 0xBB -and $bytes[2] -eq 0xBF) {
        $result.hasUtf8Bom = $true
        $failed = $true
    }

    try {
        $text = $utf8Strict.GetString($bytes)
        $result.utf8Valid = $true
    } catch {
        $failed = $true
        $results += [pscustomobject]$result
        continue
    }

    if ($requiredByFile.ContainsKey($relativePath)) {
        foreach ($required in $requiredByFile[$relativePath]) {
            if (-not $text.Contains($required)) {
                $result.requiredMarkersMissing += $required
                $failed = $true
            }
        }
    }

    if ($relativePath.EndsWith(".json")) {
        try {
            $null = $text | ConvertFrom-Json
            $result.jsonValid = $true
        } catch {
            $result.jsonValid = $false
            $failed = $true
        }
    }

    $results += [pscustomobject]$result
}

$summary = [pscustomobject]@{
    Passed = (-not $failed)
    FilesChecked = $results.Count
}

[pscustomobject]@{
    Summary = $summary
    Results = $results
} | ConvertTo-Json -Depth 8

if ($failed) {
    exit 1
}
