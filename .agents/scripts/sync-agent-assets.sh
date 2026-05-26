#!/usr/bin/env bash
# Huayan AI Agent Asset Syncer (Unix)
# Usage: bash .agents/scripts/sync-agent-assets.sh
#
# Safely creates compatibility symlinks from tool-specific directories
# to canonical .agents/ assets. Does NOT install, vendor, or enable
# any external tools. Safe to run on any CI or dev machine.

set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
AGENTS="$ROOT/.agents"

echo "[sync-agent-assets] Syncing .agents/ -> one-way compatibility pointers..."

# .opencode/skills -> .agents/skills (canonical source)
if [ -d "$ROOT/.opencode" ]; then
  echo "[sync-agent-assets] .opencode/ found -> creating skill symlinks"
  for skill_dir in "$AGENTS/skills"/*/; do
    skill_name="$(basename "$skill_dir")"
    target="$ROOT/.opencode/skills/$skill_name"
    mkdir -p "$target"
    if [ -f "$target/SKILL.md" ]; then
      echo "  [skip] $target/SKILL.md already exists"
    else
      cp "$skill_dir/SKILL.md" "$target/SKILL.md"
      echo "  [copy] $target/SKILL.md"
    fi
  done
fi

# .claude/skills -> .agents/skills (canonical source)
if [ -d "$ROOT/.claude" ]; then
  echo "[sync-agent-assets] .claude/ found -> creating skill symlinks"
  for skill_dir in "$AGENTS/skills"/*/; do
    skill_name="$(basename "$skill_dir")"
    target="$ROOT/.claude/skills/$skill_name"
    mkdir -p "$target"
    if [ -f "$target/SKILL.md" ]; then
      echo "  [skip] $target/SKILL.md already exists"
    else
      cp "$skill_dir/SKILL.md" "$target/SKILL.md"
      echo "  [copy] $target/SKILL.md"
    fi
  done
fi

echo "[sync-agent-assets] Done. Compatibility pointers are one-way: .agents/ is the canonical source."
