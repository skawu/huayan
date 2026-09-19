#!/usr/bin/env python3
from __future__ import annotations

import sys as _sys

# I5（#2745 门禁分治 E）：只读检查器不得生成 __pycache__ 字节码（否则自我触发 R031）。
_sys.dont_write_bytecode = True

import argparse
import json
import re
import sys
from pathlib import Path

SCRIPT_DIR = Path(__file__).resolve().parent
if str(SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR))

from agent_governance.diagnostics import Reporter
from agent_governance.markdown import parse_metadata
from agent_governance.registry import Registry, RegistryError
from agent_governance.repository import read_text, resolve_repo_path

TOOL_ROOT_RE = re.compile(r"(?:^|[`\s])\.(?:omo|opencode|claude)(?:/|\\)")
OBLIGATION_RE = re.compile(
    r"(必须|统一|默认|写入|输出到|依赖|调用|required|must|default|write to|output to|depends on)",
    re.I,
)
NEGATION_RE = re.compile(
    r"(不得|不能|不可|不应|非 canonical|不是|only as|must not|do not|cannot|forbidden)",
    re.I,
)
TOOL_FRONT_MATTER_KEYS = {"mode", "temperature", "permission", "tools", "agent"}
APPROVED_TARGET_ROOTS = (".opencode/", ".claude/", ".omo/")


def _valid_relative(value: object) -> bool:
    if not isinstance(value, str) or not value.strip():
        return False
    path = Path(value)
    return not path.is_absolute() and ".." not in path.parts


def _check_manifest(root: Path, reporter: Reporter) -> None:
    path_value = ".agents/adapters/manifest.json"
    path = root / path_value
    if not path.is_file():
        reporter.error("N003", "adapter manifest is missing", path_value)
        return
    try:
        data = json.loads(read_text(path))
    except (OSError, UnicodeError, json.JSONDecodeError) as exc:
        reporter.error("N004", f"adapter manifest is invalid: {exc}", path_value)
        return
    if not isinstance(data, dict) or data.get("canonical") is not False:
        reporter.error("N005", "adapter manifest must be an object with canonical=false", path_value)
        return
    entries = data.get("adapters")
    if not isinstance(entries, list):
        reporter.error("N006", "adapter manifest adapters must be a list", path_value)
        return
    ids: set[str] = set()
    targets: set[str] = set()
    for index, entry in enumerate(entries):
        where = f"{path_value}#adapters[{index}]"
        if not isinstance(entry, dict):
            reporter.error("N006", "adapter entry must be an object", where)
            continue
        adapter_id = entry.get("id")
        source = entry.get("source")
        target = entry.get("target")
        if not isinstance(adapter_id, str) or not adapter_id or adapter_id in ids:
            reporter.error("N007", f"adapter id is missing or duplicated: {adapter_id}", where)
        else:
            ids.add(adapter_id)
        if entry.get("canonical") is not False:
            reporter.error("N013", "adapter manifest entry must declare canonical=false", where)
        if not _valid_relative(source) or not str(source).startswith(".agents/adapters/"):
            reporter.error("N008", f"adapter source must stay under .agents/adapters/: {source}", where)
        elif not (root / str(source)).is_file():
            reporter.error("N012", f"adapter source does not exist: {source}", where)
        if (
            not _valid_relative(target)
            or not any(str(target).startswith(prefix) for prefix in APPROVED_TARGET_ROOTS)
        ):
            reporter.error("N009", f"adapter target is outside approved tool roots: {target}", where)
        elif target in targets:
            reporter.error("N010", f"duplicate adapter target: {target}", where)
        else:
            targets.add(str(target))


def check(root: Path) -> Reporter:
    reporter = Reporter()
    try:
        registry = Registry.load(root)
    except RegistryError as exc:
        reporter.error("R001", str(exc), ".agents/registry.json")
        return reporter
    legacy_root = root / ".agents/office-deliverable.md"
    if legacy_root.exists():
        reporter.error(
            "N011",
            "tool-specific Office agent configuration must live under .agents/adapters/",
            ".agents/office-deliverable.md",
        )
    _check_manifest(root, reporter)
    for group in ("rules", "skills"):
        for entry in registry.entries(group):
            if entry.get("status") not in {"active", "restricted", "manual-only"}:
                continue
            path_value = entry.get("path")
            if not isinstance(path_value, str):
                continue
            path = resolve_repo_path(root, path_value)
            if not path.is_file():
                continue
            text = read_text(path)
            metadata = parse_metadata(text)
            for key in sorted(TOOL_FRONT_MATTER_KEYS & set(metadata.values)):
                reporter.error(
                    "N001",
                    f"canonical {group[:-1]} contains tool-specific front matter key: {key}",
                    path_value,
                )
            for line_no, line in enumerate(text.splitlines(), start=1):
                if (
                    TOOL_ROOT_RE.search(line)
                    and OBLIGATION_RE.search(line)
                    and not NEGATION_RE.search(line)
                ):
                    reporter.error(
                        "N002",
                        "canonical Rule/Skill depends on a tool-private root",
                        path_value,
                        line_no,
                    )
    return reporter


def main() -> int:
    parser = argparse.ArgumentParser(description="Check tool-neutral Huayan Rules and Skills")
    parser.add_argument("--repo-root", type=Path, default=Path.cwd())
    args = parser.parse_args()
    reporter = check(args.repo_root.resolve())
    reporter.emit()
    return reporter.exit_code()


if __name__ == "__main__":
    raise SystemExit(main())
