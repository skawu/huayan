# Huayan AI Agent 资产同步脚本（Windows）
# 从 .agents/（规范源）单向往工具专用目录复制。
$ROOT = Split-Path -Parent (Split-Path -Parent (Split-Path -Parent $PSScriptRoot))
$AGENTS = Join-Path $ROOT ".agents"

Write-Host "[sync-agent-assets] 正在同步 .agents/ -> 工具兼容目录..."

foreach ($tool in @(".opencode", ".claude")) {
    $toolDir = Join-Path $ROOT $tool
    if (Test-Path $toolDir) {
        Get-ChildItem (Join-Path $AGENTS "skills") -Directory | ForEach-Object {
            $target = Join-Path $toolDir "skills" $_.Name "SKILL.md"
            if (-not (Test-Path $target)) {
                New-Item -ItemType Directory -Force (Split-Path $target -Parent) | Out-Null
                Copy-Item (Join-Path $_.FullName "SKILL.md") $target
                Write-Host "  [复制] $target"
            }
        }
    }
}

Write-Host "[sync-agent-assets] 完成。.agents/ 是规范源。"
