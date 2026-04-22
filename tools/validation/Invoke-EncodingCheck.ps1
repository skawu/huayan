param(
    [string[]]$Files = @(
        "docs/product/v1-commercial-scada-definition.md",
        "docs/product/business-architecture-v1.md",
        "docs/architecture/v1-delivery-workstreams.md",
        "docs/architecture/technical-architecture-v1.md",
        "docs/architecture/business-tech-directory-mapping-v1.md",
        "docs/architecture/repository-structure-v1-map.md",
        "docs/developer/developer-quickstart.md",
        "docs/developer/v1-build-run-package-guide.md",
        "docs/design/product-design-system-v1.md",
        "docs/design/brand-system-v1.md",
        "docs/design/design-tokens-v1.md",
        "docs/design/component-library-phase-1.md",
        "docs/design/component-library-phase-2.md",
        "docs/design/v1-required-components.md",
        "docs/product/mvp-sample-project.md",
        "docs/product/configuration-mvp-phase-3.md",
        "src/DesignerShell.qml",
        "designer/qml/components/DesignerCanvasPanel.qml",
        "runtime/qml/components/video/IndustrialVideoP0JointBand.qml",
        "tools/validation/Invoke-EncodingCheck.ps1",
        "examples/projects/README.md",
        "examples/projects/v1/README.md",
        "examples/projects/v1/huayan-v1-baseline.huayan.json",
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
    "docs/architecture/v1-delivery-workstreams.md" = @("Qt 6", "Designer", "Runtime", "IEC 61499")
    "docs/architecture/technical-architecture-v1.md" = @("ProjectDocument", "Metadata Registry", "designer/qml/app", "runtime/qml/app")
    "docs/architecture/business-tech-directory-mapping-v1.md" = @("designer/qml/components", "runtime/qml/components/legacy", "ProjectDocument", "BindingModel")
    "docs/architecture/repository-structure-v1-map.md" = @("designer/qml", "runtime/qml", "tools/product", "examples/projects/regression")
    "docs/developer/developer-quickstart.md" = @("Invoke-LocalBuild.ps1", "Invoke-ProductPipeline.ps1", "Invoke-EncodingCheck.ps1")
    "docs/developer/v1-build-run-package-guide.md" = @("install", "package", "smoke", "regression")
    "docs/design/product-design-system-v1.md" = @("V1", "DesignerBottomPanel", "IndustrialVideoP0JointBand", "Huayan SCADA")
    "docs/design/brand-system-v1.md" = @("Huayan SCADA", "Designer", "Runtime")
    "docs/design/design-tokens-v1.md" = @("HyDesignTokens.qml", "HySharedDesignTokens.qml", "spaceMd", "fontMd")
    "docs/design/component-library-phase-1.md" = @("HyPanelContainer", "HyMetricCardBase", "Header + KPI")
    "docs/design/component-library-phase-2.md" = @("DesignerBindingsActionsPanel", "IndustrialVideoP0OperationsRail", "runtime/qml/components/video")
    "docs/design/v1-required-components.md" = @("Inspector", "Toolbar", "Runtime")
    "docs/product/mvp-sample-project.md" = @("bindingModels", "actionModels", "Runtime", "Designer")
    "docs/product/configuration-mvp-phase-3.md" = @("MVP Phase 3", "binding", "action", "regression")
    "src/DesignerShell.qml" = @("DesignerCanvasPanel", "canvasViewportRef", "canvasDropZoneRef", "canvasItemsLayerRef")
    "designer/qml/components/DesignerCanvasPanel.qml" = @("DesignerCanvasToolbar", "DesignerBottomPanel", "canvasViewportItem", "canvasDropZoneItem")
    "runtime/qml/components/video/IndustrialVideoP0JointBand.qml" = @("JOINT MONITOR BAND", "dispatch", "field", "tone")
    "tools/validation/Invoke-EncodingCheck.ps1" = @("DesignerCanvasPanel.qml", "IndustrialVideoP0JointBand.qml", "FilesChecked", "utf8Valid")
    "examples/projects/README.md" = @("regression/", "v1/", "experimental/")
    "examples/projects/v1/README.md" = @("V1", "huayan-v1-baseline.huayan.json", "Runtime")
    "examples/projects/v1/huayan-v1-baseline.huayan.json" = @("""page-overview""", """page-video""", """page-detail""", """bindingModels""", """actionModels""", """dispatch_mode""")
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
