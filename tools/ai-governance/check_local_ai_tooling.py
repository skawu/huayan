#!/usr/bin/env python3
"""
Huayan local AI tooling environment check.

This script is intentionally read-only:
- no installation
- no network access
- no config mutation
- no project file writes

Usage:
    python tools/ai-governance/check_local_ai_tooling.py
    python tools/ai-governance/check_local_ai_tooling.py --strict-ai-cli
    python tools/ai-governance/check_local_ai_tooling.py --strict-codegraph
"""

from __future__ import annotations

import argparse
import os
import shutil
import subprocess
import sys
from dataclasses import dataclass
from pathlib import Path
from typing import Iterable


@dataclass(frozen=True)
class CommandCheck:
    name: str
    required: bool
    purpose: str
    version_args: tuple[str, ...] = ("--version",)


@dataclass(frozen=True)
class FileCheck:
    path: str
    required: bool
    purpose: str


BASE_COMMANDS: tuple[CommandCheck, ...] = (
    CommandCheck("git", True, "clone, branch, commit, PR workflow"),
    CommandCheck("python", True, "run governance and validation scripts"),
    CommandCheck("cmake", True, "configure and build Huayan"),
    CommandCheck("node", False, "OpenSpec / JavaScript-based AI tooling"),
    CommandCheck("npm", False, "install or inspect npm-based AI tooling"),
    CommandCheck("ninja", False, "recommended CMake generator"),
)

AI_CLI_COMMANDS: tuple[CommandCheck, ...] = (
    CommandCheck("opencode", False, "OpenCode execution adapter"),
    CommandCheck("codex", False, "Codex CLI execution adapter"),
    CommandCheck("openspec", False, "OpenSpec specification adapter"),
    CommandCheck("omo", False, "Oh-My-OpenAgent launcher if installed as command"),
    CommandCheck("bun", False, "bunx runner for Oh-My-OpenAgent installer"),
)

CODE_INTELLIGENCE_COMMANDS: tuple[CommandCheck, ...] = (
    CommandCheck("codegraph", False, "default local Code Intelligence / Impact Analysis adapter"),
)

REQUIRED_PROJECT_FILES: tuple[FileCheck, ...] = (
    FileCheck("AGENTS.md", True, "single root entry for AI Agents"),
    FileCheck(".agents/README.md", True, "AI asset directory index"),
    FileCheck("docs/05-ai-project-os/README.md", True, "AI Project OS directory index"),
    FileCheck("docs/05-ai-project-os/ai-project-os-core.md", True, "tool-agnostic governance core"),
    FileCheck("docs/05-ai-project-os/huayan-implementation-profile.md", True, "Huayan project profile"),
    FileCheck("docs/05-ai-project-os/standard-cpp-backend-architecture.md", True, "standard C++ backend architecture boundary"),
    FileCheck("docs/05-ai-project-os/tool-adapter-policy.md", True, "tool adapter boundary policy"),
    FileCheck("docs/05-ai-project-os/tool-adapter-registry.md", True, "registered tool adapters"),
    FileCheck("docs/05-ai-project-os/tool-adapter-operation-playbook.md", True, "task-to-adapter operation playbook"),
    FileCheck("docs/05-ai-project-os/local-ai-tooling-quickstart.md", True, "developer local AI tooling quickstart"),
    FileCheck("docs/05-ai-project-os/agent-handoff-index.md", True, "Agent handoff index"),
)


@dataclass
class CheckResult:
    ok: bool
    label: str
    detail: str
    required: bool


def repo_root() -> Path:
    return Path(__file__).resolve().parents[2]


def run_version(command: str, args: Iterable[str]) -> str:
    try:
        completed = subprocess.run(
            [command, *args],
            check=False,
            stdout=subprocess.PIPE,
            stderr=subprocess.STDOUT,
            text=True,
            timeout=5,
        )
    except Exception as exc:  # noqa: BLE001 - diagnostic script should not hide platform errors
        return f"version unavailable: {exc}"

    output = (completed.stdout or "").strip().splitlines()
    if output:
        return output[0].strip()
    return "version unavailable"


def check_command(item: CommandCheck) -> CheckResult:
    path = shutil.which(item.name)
    if path is None:
        return CheckResult(False, item.name, f"missing - {item.purpose}", item.required)

    version = run_version(item.name, item.version_args)
    return CheckResult(True, item.name, f"{path} | {version}", item.required)


def check_file(root: Path, item: FileCheck) -> CheckResult:
    candidate = root / item.path
    if candidate.exists():
        return CheckResult(True, item.path, item.purpose, item.required)
    return CheckResult(False, item.path, f"missing - {item.purpose}", item.required)


def check_codegraph_index(root: Path) -> CheckResult:
    index_dir = root / ".codegraph"
    if not index_dir.exists():
        return CheckResult(False, ".codegraph/", "missing local index - run `codegraph init -i` after installing CodeGraph", False)
    if not index_dir.is_dir():
        return CheckResult(False, ".codegraph/", "exists but is not a directory", False)
    return CheckResult(True, ".codegraph/", "local CodeGraph index directory exists and must stay untracked", False)


def print_section(title: str, results: Iterable[CheckResult]) -> None:
    print(f"\n## {title}")
    for result in results:
        status = "OK" if result.ok else ("MISSING" if result.required else "OPTIONAL")
        print(f"- [{status}] {result.label}: {result.detail}")


def main() -> int:
    parser = argparse.ArgumentParser(description="Check Huayan local AI tooling readiness")
    parser.add_argument(
        "--strict-ai-cli",
        action="store_true",
        help="return non-zero when no local AI CLI candidate is found",
    )
    parser.add_argument(
        "--strict-codegraph",
        action="store_true",
        help="return non-zero when CodeGraph CLI or local .codegraph/ index is missing",
    )
    args = parser.parse_args()

    root = repo_root()
    os.chdir(root)

    print("# Huayan Local AI Tooling Check")
    print(f"- repo_root: {root}")
    print("- mode: read-only, no install, no network, no config mutation")

    base_results = [check_command(item) for item in BASE_COMMANDS]
    ai_results = [check_command(item) for item in AI_CLI_COMMANDS]
    code_intel_results = [check_command(item) for item in CODE_INTELLIGENCE_COMMANDS]
    code_intel_results.append(check_codegraph_index(root))
    file_results = [check_file(root, item) for item in REQUIRED_PROJECT_FILES]

    print_section("Base commands", base_results)
    print_section("AI CLI candidates", ai_results)
    print_section("Code intelligence", code_intel_results)
    print_section("Project AI governance files", file_results)

    missing_required = [r for r in (*base_results, *file_results) if r.required and not r.ok]
    found_ai = [r for r in ai_results if r.ok]
    codegraph_cli_ok = any(r.label == "codegraph" and r.ok for r in code_intel_results)
    codegraph_index_ok = any(r.label == ".codegraph/" and r.ok for r in code_intel_results)

    print("\n## Next step")
    if missing_required:
        print("- status: blocked")
        print("- reason: required command or project governance file is missing")
        print("- action: fix missing required items before starting an Agent task")
        return 2

    if not codegraph_cli_ok:
        print("- codegraph_status: missing_cli")
        print("- codegraph_action: install CodeGraph, then run `codegraph init -i` in repository root")
    elif not codegraph_index_ok:
        print("- codegraph_status: missing_index")
        print("- codegraph_action: run `codegraph init -i` in repository root; keep `.codegraph/` local and untracked")
    else:
        print("- codegraph_status: ready")

    if not found_ai:
        print("- status: warning")
        print("- reason: no local AI CLI candidate found")
        print("- action: read docs/05-ai-project-os/local-ai-tooling-quickstart.md and install one approved local tool")
        if args.strict_ai_cli:
            return 1
    else:
        names = ", ".join(result.label for result in found_ai)
        print("- status: ready")
        print(f"- available_ai_cli: {names}")

    if args.strict_codegraph and not (codegraph_cli_ok and codegraph_index_ok):
        return 1

    print("- read: AGENTS.md")
    print("- read: docs/05-ai-project-os/local-ai-tooling-quickstart.md")
    print("- then: start the AI tool in repository root and paste the self-initialization prompt")
    return 0


if __name__ == "__main__":
    sys.exit(main())
