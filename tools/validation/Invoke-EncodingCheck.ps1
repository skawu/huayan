param(
    [string[]]$Files = @(
        "docs/architecture/product-engineering-phase-2.md",
        "docs/product/configuration-mvp-phase-3.md",
        "docs/product/mvp-sample-project.md",
        "examples/projects/mvp-configuration-loop.huayan.json",
        "docs/developer/developer-quickstart.md",
        "docs/design/product-design-system-v1.md",
        "docs/design/brand-system-v1.md",
        "docs/design/design-tokens-v1.md",
        "docs/design/component-library-phase-1.md"
    )
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..\..")).Path
$utf8Strict = New-Object System.Text.UTF8Encoding($false, $true)

$requiredByFile = @{
    "docs/architecture/product-engineering-phase-2.md" = @("Phase 2", "UTF-8", "NSIS", "RuntimeApp.qml", "DesignerApp.qml")
    "docs/product/configuration-mvp-phase-3.md" = @("MVP Phase 3", "binding", "action", "Inspector")
    "docs/product/mvp-sample-project.md" = @("MVP", "Runtime", "Designer", "bindingModels", "actionModels")
    "examples/projects/mvp-configuration-loop.huayan.json" = @("""bindingModels""", """actionModels""", """IndustrialStatusCard""", """setProperty""")
    "docs/developer/developer-quickstart.md" = @("Windows", "Invoke-LocalBuild.ps1", "Invoke-ProductPipeline.ps1", "Invoke-EncodingCheck.ps1")
    "docs/design/product-design-system-v1.md" = @("V1", "Huayan", "Accent", "status")
    "docs/design/brand-system-v1.md" = @("Huayan SCADA", "Logo", "Designer", "Runtime")
    "docs/design/design-tokens-v1.md" = @("V1", "HyDesignTokens.qml", "spaceMd", "fontMd")
    "docs/design/component-library-phase-1.md" = @("HyPanelContainer", "HyStatusBadge", "IndustrialOverviewKpiBand", "RuntimeTemplateResolver.js")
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
