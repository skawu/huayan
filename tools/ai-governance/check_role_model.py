#!/usr/bin/env python3
"""Fail-closed checker for the canonical ADS Role Catalog / Project Manifest.

#2944 is the semantic Authority.  This checker owns only machine consistency:
Catalog/Manifest schema, enabled profile/domain coverage, alias uniqueness,
production-source legacy leakage, and the boundary between semantic Role facts
and Registry asset-maintainership metadata.
"""
from __future__ import annotations

import argparse
import json
from pathlib import Path
import re
import sys

sys.dont_write_bytecode = True

SCRIPT_DIR = Path(__file__).resolve().parent
if str(SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR))

from agent_governance import roles  # noqa: E402

LEGACY_ROLE_RE = re.compile(r"\bHR-(?:0[0-9]|DEV-01)\b")
SEMANTIC_PROFILE_RE = re.compile(r"\b(?:OWNER|EXECUTOR)\.[A-Z][A-Z0-9._-]*\b")

# Legacy values belong exactly once in the canonical Catalog.  Tests/fixtures may
# carry old input to prove read-old/write-new compatibility; production source may
# not duplicate aliases after #2945 migration.
LEGACY_DEFINITION_PATH = Path(roles.CATALOG_PATH)
PRODUCTION_SCAN_ROOTS = (
    Path("AGENTS.md"),
    Path(".agents/rules"),
    Path(".agents/templates"),
    Path("tools/ai-governance"),
)
SKIP_PARTS = frozenset({"tests", "__pycache__"})
TEXT_SUFFIXES = frozenset({".py", ".md", ".json", ".yaml", ".yml", ".txt"})


def _iter_production_files(root: Path):
    for relative in PRODUCTION_SCAN_ROOTS:
        target = root / relative
        if target.is_file():
            yield relative, target
            continue
        if not target.is_dir():
            continue
        for path in sorted(target.rglob("*")):
            if not path.is_file() or path.suffix.lower() not in TEXT_SUFFIXES:
                continue
            rel = path.relative_to(root)
            if any(part in SKIP_PARTS for part in rel.parts):
                continue
            yield rel, path


def _legacy_leaks(root: Path) -> list[dict[str, object]]:
    leaks: list[dict[str, object]] = []
    for rel, path in _iter_production_files(root):
        if rel == LEGACY_DEFINITION_PATH:
            continue
        try:
            text = path.read_text(encoding="utf-8")
        except UnicodeDecodeError:
            leaks.append({"path": rel.as_posix(), "error": "not-utf8"})
            continue
        for line_number, line in enumerate(text.splitlines(), 1):
            matches = sorted(set(LEGACY_ROLE_RE.findall(line)))
            if matches:
                leaks.append(
                    {
                        "path": rel.as_posix(),
                        "line": line_number,
                        "legacy_aliases": matches,
                    }
                )
    return leaks


def _registry_boundary(root: Path) -> list[str]:
    path = root / ".agents/registry.json"
    try:
        registry = json.loads(path.read_text(encoding="utf-8"))
    except (FileNotFoundError, UnicodeDecodeError, json.JSONDecodeError) as exc:
        return [f"registry unreadable: {exc}"]
    errors: list[str] = []
    for index, rule in enumerate(registry.get("rules") or []):
        if not isinstance(rule, dict):
            continue
        maintainer = rule.get("owner")
        if not isinstance(maintainer, str) or not maintainer:
            errors.append(f"rules[{index}].owner must be non-empty asset metadata")
            continue
        if LEGACY_ROLE_RE.search(maintainer) or SEMANTIC_PROFILE_RE.search(maintainer):
            errors.append(
                f"rules[{index}].owner must remain non-role asset maintainership metadata: {maintainer!r}"
            )
    return errors


def check(root: Path) -> tuple[bool, dict[str, object]]:
    result: dict[str, object] = {
        "catalog": roles.CATALOG_PATH,
        "manifest": roles.MANIFEST_PATH,
        "legacy_production_hits": [],
        "registry_boundary_errors": [],
        "errors": [],
    }
    errors: list[str] = []
    try:
        model = roles.validate_role_model(root)
        result["families"] = list(model.catalog["families"])
        result["enabled_owner_profiles"] = list(model.manifest["owner_profiles"])
        result["enabled_executor_profiles"] = list(model.manifest["executor_profiles"])
        result["accountable_owners"] = dict(model.manifest["accountable_owners"])
        result["legacy_aliases"] = roles.legacy_aliases(model=model)
    except roles.RoleModelError as exc:
        errors.append(str(exc))

    legacy_hits = _legacy_leaks(root)
    registry_errors = _registry_boundary(root)
    result["legacy_production_hits"] = legacy_hits
    result["registry_boundary_errors"] = registry_errors
    if legacy_hits:
        errors.append(
            f"legacy role aliases remain in production source outside {roles.CATALOG_PATH}: {len(legacy_hits)} hit(s)"
        )
    errors.extend(registry_errors)
    result["errors"] = errors
    result["ok"] = not errors
    return not errors, result


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", default=str(roles.repository_root()))
    parser.add_argument("--json", action="store_true")
    args = parser.parse_args(argv)
    root = Path(args.root).resolve()
    ok, result = check(root)
    if args.json:
        print(json.dumps(result, ensure_ascii=False, indent=2, sort_keys=True))
    else:
        if ok:
            print("ROLE_MODEL_OK")
        else:
            print("ROLE_MODEL_FAIL")
            for error in result["errors"]:
                print(f"- {error}")
    return 0 if ok else 1


if __name__ == "__main__":
    raise SystemExit(main())
