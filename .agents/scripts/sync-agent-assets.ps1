# Thin Windows wrapper for the canonical offline adapter sync implementation.
$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$Python = if ($env:PYTHON) { $env:PYTHON } else { "python" }
$Forwarded = @($args)

if ($Forwarded.Count -eq 0) {
    $Forwarded = @("--check")
}

& $Python (Join-Path $Root ".agents/scripts/sync_agent_assets.py") --repo-root $Root @Forwarded
exit $LASTEXITCODE
