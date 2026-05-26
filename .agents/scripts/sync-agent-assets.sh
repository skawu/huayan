#!/usr/bin/env bash
# Huayan AI Agent Asset Syncer (Unix)
# One-way compatibility copy from .agents/ (canonical) to tool-specific dirs.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
AGENTS="$ROOT/.agents"

echo "[sync-agent-assets] Syncing .agents/ -> tool compatibility dirs..."

for tool_dir in ".opencode" ".claude"; do
  if [ -d "$ROOT/$tool_dir" ]; then
    for skill_dir in "$AGENTS/skills"/*/; do
      skill_name="$(basename "$skill_dir")"
      target="$ROOT/$tool_dir/skills/$skill_name/SKILL.md"
      if [ ! -f "$target" ]; then
        mkdir -p "$(dirname "$target")"
        cp "$skill_dir/SKILL.md" "$target"
        echo "  [copy] $target"
      fi
    done
  fi
done

echo "[sync-agent-assets] Done. .agents/ is the canonical source."
