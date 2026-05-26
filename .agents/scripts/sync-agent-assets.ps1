# Huayan AI Agent Asset Syncer (Windows)
# One-way compatibility copy from .agents/ (canonical) to tool-specific dirs.
$ROOT = Split-Path -Parent (Split-Path -Parent (Split-Path -Parent $PSScriptRoot))
$AGENTS = Join-Path $ROOT ".agents"

Write-Host "[sync-agent-assets] Syncing .agents/ -> tool compatibility dirs..."

foreach ($tool in @(".opencode", ".claude")) {
    $toolDir = Join-Path $ROOT $tool
    if (Test-Path $toolDir) {
        Get-ChildItem (Join-Path $AGENTS "skills") -Directory | ForEach-Object {
            $target = Join-Path $toolDir "skills" $_.Name "SKILL.md"
            if (-not (Test-Path $target)) {
                New-Item -ItemType Directory -Force (Split-Path $target -Parent) | Out-Null
                Copy-Item (Join-Path $_.FullName "SKILL.md") $target
                Write-Host "  [copy] $target"
            }
        }
    }
}

Write-Host "[sync-agent-assets] Done. .agents/ is the canonical source."
