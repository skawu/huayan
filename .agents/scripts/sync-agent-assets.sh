#!/usr/bin/env bash
# Huayan AI Agent 资产同步脚本（Unix）
# 单向兼容复制：从 .agents/（规范源）到工具特定目录
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
AGENTS="$ROOT/.agents"

echo "[sync-agent-assets] 同步 .agents/ -> 工具兼容目录..."

for tool_dir in ".opencode" ".claude"; do
  if [ -d "$ROOT/$tool_dir" ]; then
    for skill_dir in "$AGENTS/skills"/*/; do
      skill_name="$(basename "$skill_dir")"
      target="$ROOT/$tool_dir/skills/$skill_name/SKILL.md"
      if [ ! -f "$target" ]; then
        mkdir -p "$(dirname "$target")"
        cp "$skill_dir/SKILL.md" "$target"
        echo "  [复制] $target"
      fi
    done
  fi
done

echo "[sync-agent-assets] 完成。.agents/ 是规范源。"
