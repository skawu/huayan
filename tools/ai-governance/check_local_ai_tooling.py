#!/usr/bin/env python3
"""Read-only readiness check for Huayan local Coding Agent work.

This script verifies the current single-root governance entry and basic local
commands. It performs no installation, network access, configuration mutation,
or project file writes.
"""

from __future__ import annotations

import sys as _sys

# I5（#2745 门禁分治 E）：只读检查器不得生成 __pycache__ 字节码（否则自我触发 R031）。
_sys.dont_write_bytecode = True

import argparse
import json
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
    CommandCheck("git", True, "GitHub branch and PR workflow"),
    CommandCheck("python", True, "Agent governance and documentation checks"),
    CommandCheck("cmake", True, "Huayan CMake Script Mode and CMake machine facts"),
    CommandCheck("ninja", False, "recommended generator used by current build profiles"),
    CommandCheck("node", False, "optional JavaScript-based tool adapters"),
    CommandCheck("npm", False, "optional JavaScript package inspection"),
)

AI_CLI_COMMANDS: tuple[CommandCheck, ...] = (
    CommandCheck("opencode", False, "optional OpenCode adapter"),
    CommandCheck("codex", False, "optional Codex CLI adapter"),
    CommandCheck("openspec", False, "optional OpenSpec adapter"),
    CommandCheck("omo", False, "optional Oh-My-OpenAgent adapter"),
)

REQUIRED_PROJECT_FILES: tuple[FileCheck, ...] = (
    FileCheck("AGENTS.md", True, "single root Agent contract"),
    FileCheck(".agents/README.md", True, "human-readable Agent asset index"),
    FileCheck(".agents/registry.json", True, "machine task routes and asset lifecycle"),
    FileCheck(".agents/memory/README.md", True, "shared-memory authority boundary"),
    FileCheck("docs/README.md", True, "formal product and engineering documentation router"),
    FileCheck(
        "docs/zh-CN/07-开发指南/统一构建使用指南.md",
        True,
        "canonical local build and validation entry",
    ),
    FileCheck("tools/docs/rules.json", True, "retired-root and documentation rules"),
    FileCheck(
        "tools/ai-governance/check_agent_assets.py",
        True,
        "Registry and Agent asset consistency check",
    ),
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
    except Exception as exc:  # noqa: BLE001 - diagnostic script reports platform errors
        return f"version unavailable: {exc}"

    output = (completed.stdout or "").strip().splitlines()
    return output[0].strip() if output else "version unavailable"


def check_command(item: CommandCheck) -> CheckResult:
    path = shutil.which(item.name)
    if path is None:
        return CheckResult(False, item.name, f"missing - {item.purpose}", item.required)
    return CheckResult(
        True,
        item.name,
        f"{path} | {run_version(item.name, item.version_args)}",
        item.required,
    )


def check_file(root: Path, item: FileCheck) -> CheckResult:
    candidate = root / item.path
    if candidate.is_file():
        return CheckResult(True, item.path, item.purpose, item.required)
    return CheckResult(False, item.path, f"missing - {item.purpose}", item.required)


def check_registry(root: Path) -> CheckResult:
    path = root / ".agents/registry.json"
    try:
        data = json.loads(path.read_text(encoding="utf-8"))
    except (OSError, json.JSONDecodeError) as exc:
        return CheckResult(False, ".agents/registry.json", f"invalid - {exc}", True)

    if not isinstance(data, dict):
        return CheckResult(
            False,
            ".agents/registry.json",
            "invalid - registry root must be a JSON object",
            True,
        )

    routes = data.get("task_routes")
    if data.get("schema_version") != 2 or not isinstance(routes, list) or not routes:
        return CheckResult(
            False,
            ".agents/registry.json",
            "invalid - schema_version=2 and non-empty task_routes are required",
            True,
        )
    return CheckResult(
        True,
        ".agents/registry.json",
        f"schema v2 | {len(routes)} task routes",
        True,
    )


def print_section(title: str, results: Iterable[CheckResult]) -> None:
    print(f"\n## {title}")
    for result in results:
        status = "OK" if result.ok else ("MISSING" if result.required else "OPTIONAL")
        print(f"- [{status}] {result.label}: {result.detail}")


def main() -> int:
    parser = argparse.ArgumentParser(
        description="Check current Huayan local Coding Agent readiness"
    )
    parser.add_argument(
        "--strict-ai-cli",
        action="store_true",
        help="return non-zero when no optional local AI CLI is found",
    )
    args = parser.parse_args()

    root = repo_root()
    os.chdir(root)

    print("# Huayan Local Coding Agent Readiness")
    print(f"- repo_root: {root}")
    print("- mode: read-only, offline, no install, no configuration mutation")

    base_results = [check_command(item) for item in BASE_COMMANDS]
    ai_results = [check_command(item) for item in AI_CLI_COMMANDS]
    file_results = [check_file(root, item) for item in REQUIRED_PROJECT_FILES]
    registry_result = check_registry(root)

    print_section("Base commands", base_results)
    print_section("Optional AI CLI adapters", ai_results)
    print_section("Current governance and engineering entries", file_results)
    print_section("Registry", [registry_result])

    missing_required = [
        result
        for result in (*base_results, *file_results, registry_result)
        if result.required and not result.ok
    ]
    found_ai = [result for result in ai_results if result.ok]

    print("\n## Next step")
    if missing_required:
        print("- status: blocked")
        print("- reason: a current required command, file, or Registry entry is missing")
        print("- action: restore the current entry before starting an Agent task")
        return 2

    if not found_ai:
        print("- status: warning")
        print("- reason: no optional local AI CLI adapter was detected")
        print("- action: use an approved Agent interface or install one under a separate authorized task")
        if args.strict_ai_cli:
            return 1
    else:
        print("- status: ready")
        print(f"- available_ai_cli: {', '.join(result.label for result in found_ai)}")

    print("- read: AGENTS.md")
    print("- read: current GitHub Issue / Pull Request")
    print("- route: .agents/registry.json")
    print("- build: docs/zh-CN/07-开发指南/统一构建使用指南.md")
    print("- memory: read only a task-relevant .agents/memory topic when explicitly needed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
