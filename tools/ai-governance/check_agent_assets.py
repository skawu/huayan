#!/usr/bin/env python3
from __future__ import annotations

import sys
from pathlib import Path

REQUIRED_PATHS = [
    "AGENTS.md",
    ".agents/README.md",
    ".agents/templates/PR_TEMPLATE.md",
    ".agents/templates/issue-intake.md",
    ".agents/templates/atomic-task-plan.md",
    ".agents/templates/openspec-change.md",
    ".agents/templates/pr-writeback.md",
    ".agents/templates/review-evidence.md",
    ".agents/skills/light-omo-workflow/SKILL.md",
    ".agents/skills/atomic-task-gate/SKILL.md",
    ".agents/skills/opencode-execution/SKILL.md",
    ".agents/skills/omo-review/SKILL.md",
    "docs/05-ai-project-os/huayan-light-omo-runbook.md",
    "docs/05-ai-project-os/tool-adapter-policy.md",
    "docs/05-ai-project-os/tool-adapter-registry.md",
    "tools/ai-governance/check_text_encoding.py",
    "tools/ai-governance/check_agent_assets.py",
    "tools/ai-governance/check_pr_writeback.py",
    "tools/ai-governance/check_atomic_issue.py",
]


def repo_root() -> Path:
    return Path(__file__).resolve().parents[2]


def main() -> int:
    root = repo_root()
    missing = []
    print("# Huayan Agent Assets Check")
    for path_text in REQUIRED_PATHS:
        path = root / path_text
        if path.exists():
            print(f"[OK] {path_text}")
        else:
            print(f"[MISSING] {path_text}")
            missing.append(path_text)
    if missing:
        print("status: blocked")
        return 1
    print("status: ready")
    return 0


if __name__ == "__main__":
    sys.exit(main())
