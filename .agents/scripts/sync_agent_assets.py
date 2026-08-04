#!/usr/bin/env python3
"""Synchronize explicitly registered Huayan tool-adapter assets.

The manifest is the only synchronization plan. This script never discovers and
copies every Skill, never accesses the network, and never reads credentials.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import sys
from dataclasses import dataclass
from pathlib import Path
from typing import Any, Iterable

MANIFEST_PATH = ".agents/adapters/manifest.json"
APPROVED_TOOL_ROOTS = {
    "opencode": ".opencode",
    "claude": ".claude",
    "omo": ".omo",
}
MANAGED_MARKER_PREFIX = "HUAYAN-MANAGED:"


class ManifestError(ValueError):
    """Raised when the adapter manifest is invalid."""


@dataclass(frozen=True)
class SyncItem:
    item_id: str
    tool: str
    source: str
    target: str
    sync_mode: str
    required: bool
    managed_marker: str
    allow_orphan_delete: bool


def repo_root() -> Path:
    return Path(__file__).resolve().parents[2]


def sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def is_within(path: Path, parent: Path) -> bool:
    try:
        path.relative_to(parent)
    except ValueError:
        return False
    return True


def resolve_repo_path(root: Path, value: str, *, label: str) -> Path:
    if not isinstance(value, str) or not value.strip():
        raise ManifestError(f"{label} must be a non-empty repository-relative path")
    candidate = Path(value)
    if candidate.is_absolute() or ".." in candidate.parts:
        raise ManifestError(f"{label} must be repository-relative without '..': {value}")
    resolved = (root / candidate).resolve(strict=False)
    if not is_within(resolved, root):
        raise ManifestError(f"{label} escapes repository root: {value}")
    return resolved


def require_bool(entry: dict[str, Any], key: str, where: str) -> bool:
    value = entry.get(key)
    if not isinstance(value, bool):
        raise ManifestError(f"{where}.{key} must be boolean")
    return value


def require_text(entry: dict[str, Any], key: str, where: str) -> str:
    value = entry.get(key)
    if not isinstance(value, str) or not value.strip():
        raise ManifestError(f"{where}.{key} must be non-empty text")
    return value.strip()


def load_manifest(root: Path) -> list[SyncItem]:
    manifest_file = root / MANIFEST_PATH
    try:
        data = json.loads(manifest_file.read_text(encoding="utf-8"))
    except FileNotFoundError as exc:
        raise ManifestError(f"manifest missing: {MANIFEST_PATH}") from exc
    except json.JSONDecodeError as exc:
        raise ManifestError(
            f"manifest JSON invalid: {MANIFEST_PATH}:{exc.lineno}:{exc.colno}: {exc.msg}"
        ) from exc

    if not isinstance(data, dict):
        raise ManifestError("manifest root must be an object")
    if data.get("schema_version") != 1:
        raise ManifestError("manifest schema_version must be 1")
    if data.get("canonical") is not False:
        raise ManifestError("manifest must declare canonical=false")

    raw_items = data.get("adapters")
    if not isinstance(raw_items, list):
        raise ManifestError("manifest adapters must be a list")

    items: list[SyncItem] = []
    ids: set[str] = set()
    targets: set[str] = set()
    for index, raw in enumerate(raw_items):
        where = f"adapters[{index}]"
        if not isinstance(raw, dict):
            raise ManifestError(f"{where} must be an object")
        item_id = require_text(raw, "id", where)
        tool = require_text(raw, "tool", where)
        source = require_text(raw, "source", where)
        target = require_text(raw, "target", where)
        mode = require_text(raw, "sync_mode", where)
        marker = require_text(raw, "managed_marker", where)
        required = require_bool(raw, "required", where)
        allow_orphan_delete = require_bool(raw, "allow_orphan_delete", where)

        if raw.get("canonical") is not False:
            raise ManifestError(f"{where}.canonical must be false")
        if item_id in ids:
            raise ManifestError(f"duplicate adapter id: {item_id}")
        if target in targets:
            raise ManifestError(f"duplicate adapter target: {target}")
        if tool not in APPROVED_TOOL_ROOTS:
            raise ManifestError(f"unsupported tool for {item_id}: {tool}")
        if mode not in {"copy", "pointer"}:
            raise ManifestError(f"unsupported sync_mode for {item_id}: {mode}")
        if not marker.startswith(MANAGED_MARKER_PREFIX):
            raise ManifestError(
                f"managed_marker must start with '{MANAGED_MARKER_PREFIX}': {item_id}"
            )

        source_path = resolve_repo_path(root, source, label=f"{where}.source")
        target_path = resolve_repo_path(root, target, label=f"{where}.target")
        canonical_root = (root / ".agents").resolve(strict=False)
        approved_target_root = (root / APPROVED_TOOL_ROOTS[tool]).resolve(strict=False)
        if not is_within(source_path, canonical_root):
            raise ManifestError(f"source must be under .agents/: {source}")
        if not is_within(target_path, approved_target_root):
            raise ManifestError(
                f"target must be under {APPROVED_TOOL_ROOTS[tool]}/: {target}"
            )

        ids.add(item_id)
        targets.add(target)
        items.append(
            SyncItem(
                item_id=item_id,
                tool=tool,
                source=source,
                target=target,
                sync_mode=mode,
                required=required,
                managed_marker=marker,
                allow_orphan_delete=allow_orphan_delete,
            )
        )
    return items


def desired_bytes(root: Path, item: SyncItem) -> bytes:
    source_path = resolve_repo_path(root, item.source, label=f"{item.item_id}.source")
    if not source_path.is_file():
        raise ManifestError(f"source missing: {item.source}")
    source_bytes = source_path.read_bytes()
    try:
        source_text = source_bytes.decode("utf-8")
    except UnicodeDecodeError as exc:
        raise ManifestError(f"source is not UTF-8: {item.source}") from exc
    if item.managed_marker not in source_text:
        raise ManifestError(
            f"source does not contain managed marker for {item.item_id}: {item.managed_marker}"
        )
    if item.sync_mode == "copy":
        return source_bytes
    pointer = (
        f"<!-- {item.managed_marker} -->\n"
        f"# Managed Huayan Adapter Pointer\n\n"
        f"Canonical source: `{item.source}`\n"
        f"Do not edit this generated file; run `.agents/scripts/sync_agent_assets.py --write`.\n"
    )
    return pointer.encode("utf-8")


def tool_root_exists(root: Path, item: SyncItem) -> bool:
    return (root / APPROVED_TOOL_ROOTS[item.tool]).is_dir()


def select_items(items: Iterable[SyncItem], tool: str | None) -> list[SyncItem]:
    selected = [item for item in items if tool is None or item.tool == tool]
    if tool is not None and not selected:
        raise ManifestError(f"manifest has no entries for tool: {tool}")
    return selected


def inspect_item(root: Path, item: SyncItem) -> tuple[str, str, bytes | None]:
    if not tool_root_exists(root, item):
        if item.required:
            return "blocked", "required tool root missing", None
        return "skipped", "optional tool root missing", None

    try:
        expected = desired_bytes(root, item)
    except (OSError, ManifestError) as exc:
        return "blocked", str(exc), None

    target_path = resolve_repo_path(root, item.target, label=f"{item.item_id}.target")
    if not target_path.exists():
        return "missing", f"expected sha256={sha256_bytes(expected)}", expected
    if not target_path.is_file():
        return "blocked", "target exists but is not a file", expected
    try:
        actual = target_path.read_bytes()
    except OSError as exc:
        return "blocked", f"target unreadable: {exc}", expected
    if actual == expected:
        return "current", f"sha256={sha256_bytes(actual)}", expected
    return (
        "stale",
        f"source={sha256_bytes(expected)} target={sha256_bytes(actual)}",
        expected,
    )


def find_managed_orphans(
    root: Path, selected: list[SyncItem], tool_filter: str | None
) -> list[Path]:
    known = {
        resolve_repo_path(root, item.target, label=f"{item.item_id}.target")
        for item in selected
    }
    tools = [tool_filter] if tool_filter else sorted(APPROVED_TOOL_ROOTS)
    orphans: list[Path] = []
    for tool in tools:
        if tool is None:
            continue
        tool_root = (root / APPROVED_TOOL_ROOTS[tool]).resolve(strict=False)
        if not tool_root.is_dir():
            continue
        for path in tool_root.rglob("*"):
            if not path.is_file() or path.resolve(strict=False) in known:
                continue
            try:
                text = path.read_text(encoding="utf-8")
            except (OSError, UnicodeError):
                continue
            if MANAGED_MARKER_PREFIX in text:
                orphans.append(path.resolve(strict=False))
    return sorted(set(orphans))


def run_check(root: Path, items: list[SyncItem], tool: str | None) -> int:
    selected = select_items(items, tool)
    failures = 0
    for item in selected:
        status, detail, _ = inspect_item(root, item)
        print(f"[{status.upper()}] {item.item_id}: {item.source} -> {item.target} ({detail})")
        if status in {"missing", "stale", "blocked"}:
            failures += 1

    orphans = find_managed_orphans(root, selected, tool)
    for orphan in orphans:
        print(f"[ORPHAN-MANAGED] {orphan.relative_to(root).as_posix()}")
        failures += 1

    print(
        f"summary: mode=check selected={len(selected)} "
        f"orphans={len(orphans)} failures={failures}"
    )
    return 1 if failures else 0


def run_write(
    root: Path,
    items: list[SyncItem],
    tool: str | None,
    prune_managed_orphans: bool,
) -> int:
    selected = select_items(items, tool)
    failures = 0
    changed = 0
    for item in selected:
        status, detail, expected = inspect_item(root, item)
        if status in {"current", "skipped"}:
            print(f"[{status.upper()}] {item.item_id}: {detail}")
            continue
        if status == "blocked" or expected is None:
            print(f"[BLOCKED] {item.item_id}: {detail}")
            failures += 1
            continue
        target_path = resolve_repo_path(root, item.target, label=f"{item.item_id}.target")
        try:
            target_path.parent.mkdir(parents=True, exist_ok=True)
            target_path.write_bytes(expected)
        except OSError as exc:
            print(f"[BLOCKED] {item.item_id}: target write failed: {exc}")
            failures += 1
            continue
        print(
            f"[WRITTEN] {item.item_id}: {item.source} -> {item.target} "
            f"sha256={sha256_bytes(expected)}"
        )
        changed += 1

    orphans = find_managed_orphans(root, selected, tool)
    if orphans and not prune_managed_orphans:
        for orphan in orphans:
            print(
                f"[ORPHAN-MANAGED] {orphan.relative_to(root).as_posix()} "
                "(not deleted; pass --prune-managed-orphans explicitly)"
            )
        failures += len(orphans)
    elif orphans:
        allowed_markers = {
            item.managed_marker for item in items if item.allow_orphan_delete
        }
        for orphan in orphans:
            try:
                text = orphan.read_text(encoding="utf-8")
            except (OSError, UnicodeError) as exc:
                print(f"[BLOCKED] orphan unreadable: {orphan}: {exc}")
                failures += 1
                continue
            if not any(marker in text for marker in allowed_markers):
                print(
                    f"[BLOCKED] orphan deletion not authorized by manifest: "
                    f"{orphan.relative_to(root).as_posix()}"
                )
                failures += 1
                continue
            try:
                orphan.unlink()
            except OSError as exc:
                print(f"[BLOCKED] orphan delete failed: {orphan}: {exc}")
                failures += 1
                continue
            print(f"[DELETED-MANAGED-ORPHAN] {orphan.relative_to(root).as_posix()}")
            changed += 1

    print(
        f"summary: mode=write selected={len(selected)} changed={changed} "
        f"orphans={len(orphans)} failures={failures}"
    )
    return 1 if failures else 0


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="Check or write manifest-managed Huayan tool adapter assets"
    )
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--check", action="store_true", help="read-only drift check (default)")
    mode.add_argument("--write", action="store_true", help="write missing/stale registered targets")
    parser.add_argument(
        "--tool",
        choices=sorted(APPROVED_TOOL_ROOTS),
        help="limit processing to one registered tool",
    )
    parser.add_argument(
        "--prune-managed-orphans",
        action="store_true",
        help="with --write, delete only marker-matched orphans explicitly allowed by manifest",
    )
    parser.add_argument(
        "--repo-root",
        type=Path,
        help=argparse.SUPPRESS,
    )
    args = parser.parse_args()
    if args.prune_managed_orphans and not args.write:
        parser.error("--prune-managed-orphans requires --write")
    return args


def main() -> int:
    args = parse_args()
    root = (args.repo_root or repo_root()).resolve(strict=False)
    try:
        items = load_manifest(root)
        if args.write:
            return run_write(root, items, args.tool, args.prune_managed_orphans)
        return run_check(root, items, args.tool)
    except ManifestError as exc:
        print(f"adapter sync blocked: {exc}", file=sys.stderr)
        return 2


if __name__ == "__main__":
    raise SystemExit(main())
