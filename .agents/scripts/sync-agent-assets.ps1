# Huayan AI Agent Asset Syncer (Windows)
# Usage: powershell -ExecutionPolicy Bypass -File .agents/scripts/sync-agent-assets.ps1
#
# Safely copies canonical .agents/ assets to tool-specific compatibility directories.
# Does NOT install, vendor, or enable any external tools. Safe to run on any dev machine.

$ROOT = Split-Path -Parent (Split-Path -Parent (Split-Path -Parent $PSScriptRoot))
$AGENTS = Join-Path $ROOT ".agents"

Write-Host "[sync-agent-assets] Syncing .agents/ -> one-way compatibility pointers..."

# .opencode/skills -> .agents/skills (canonical source)
$opencodeDir = Join-Path $ROOT ".opencode"
if (Test-Path $opencodeDir) {
    Write-Host "[sync-agent-assets] .opencode/ found -> creating skill copies"
    Get-ChildItem -Path (Join-Path $AGENTS "skills") -Directory | ForEach-Object {
        $skillName = $_.Name
        $targetDir = Join-Path $opencodeDir "skills" $skillName
        $targetFile = Join-Path $targetDir "SKILL.md"
        if (-not (Test-Path $targetFile)) {
            New-Item -ItemType Directory -Force -Path $targetDir | Out-Null
            Copy-Item -Path (Join-Path $_.FullName "SKILL.md") -Destination $targetFile
            Write-Host "  [copy] $targetFile"
        } else {
            Write-Host "  [skip] $targetFile already exists"
        }
    }
}

# .claude/skills -> .agents/skills (canonical source)
$claudeDir = Join-Path $ROOT ".claude"
if (Test-Path $claudeDir) {
    Write-Host "[sync-agent-assets] .claude/ found -> creating skill copies"
    Get-ChildItem -Path (Join-Path $AGENTS "skills") -Directory | ForEach-Object {
        $skillName = $_.Name
        $targetDir = Join-Path $claudeDir "skills" $skillName
        $targetFile = Join-Path $targetDir "SKILL.md"
        if (-not (Test-Path $targetFile)) {
            New-Item -ItemType Directory -Force -Path $targetDir | Out-Null
            Copy-Item -Path (Join-Path $_.FullName "SKILL.md") -Destination $targetFile
            Write-Host "  [copy] $targetFile"
        } else {
            Write-Host "  [skip] $targetFile already exists"
        }
    }
}

Write-Host "[sync-agent-assets] Done. Compatibility pointers are one-way: .agents/ is the canonical source."
