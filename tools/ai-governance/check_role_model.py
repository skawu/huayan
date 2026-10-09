#!/usr/bin/env python3
"""Fail-closed checker for the canonical ADS Role Catalog / Project Manifest.

#2944 is the semantic Authority. This checker owns only machine consistency:
Catalog/Manifest schema, enabled profile/domain coverage, alias uniqueness,
active-production legacy leakage, bounded read-old compatibility seams, and the
boundary between semantic Role facts and Registry asset-maintainership metadata.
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

# Detect the whole legacy-shaped namespace accepted/rejected by the Role API,
# not only the aliases that happen to exist in today's Catalog. Unknown HR-*
# tokens therefore remain observable and fail closed in production source.
LEGACY_ROLE_RE = re.compile(r"\bHR-[A-Z0-9-]+\b", re.IGNORECASE)
SEMANTIC_PROFILE_RE = re.compile(r"\b(?:OWNER|EXECUTOR)\.[A-Z][A-Z0-9._-]*\b")

# Legacy alias semantics live only in the Catalog. A compatibility path, when
# one is genuinely required, declares canonical Profile IDs here; the checker
# derives their legacy aliases from Role API/Catalog. Never hard-code HR-* values
# in this checker. The current #2945 target has no production compatibility path
# that is allowed to generate or retain legacy IDs internally.
LEGACY_DEFINITION_PATH = Path(roles.CATALOG_PATH)
LEGACY_INPUT_COMPATIBILITY: dict[Path, frozenset[str]] = {
    # self_discovery_core.py recognizes the legacy developer marker from generic
    # Human prompts; this is a bounded read-old compatibility seam
    # (canonical authority #2944 / machine migration #2945), not an internal
    # legacy value. The canonical Profile ID for that legacy alias is EXECUTOR.DEVELOPER.
    Path("tools/ai-governance/self_discovery_core.py"): frozenset({"EXECUTOR.DEVELOPER"}),
}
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


def _compatibility_aliases(root: Path) -> dict[Path, frozenset[str]]:
    """Project canonical Profile declarations -> Catalog-derived legacy aliases."""
    if not LEGACY_INPUT_COMPATIBILITY:
        return {}
    model = roles.load_role_model(root)
    aliases = roles.legacy_aliases(model=model)
    by_profile: dict[str, set[str]] = {}
    for legacy, canonical in aliases.items():
        by_profile.setdefault(canonical, set()).add(legacy.upper())
    resolved: dict[Path, frozenset[str]] = {}
    for path, canonical_profiles in LEGACY_INPUT_COMPATIBILITY.items():
        values: set[str] = set()
        for profile in canonical_profiles:
            canonical = roles.normalize_role_id(profile, model=model)
            values.update(by_profile.get(canonical, set()))
        resolved[path] = frozenset(values)
    return resolved


def _legacy_inventory(root: Path) -> tuple[list[dict[str, object]], list[dict[str, object]]]:
    leaks: list[dict[str, object]] = []
    compatibility: list[dict[str, object]] = []
    try:
        compatibility_aliases = _compatibility_aliases(root)
    except roles.RoleModelError:
        compatibility_aliases = {}
    for rel, path in _iter_production_files(root):
        if rel == LEGACY_DEFINITION_PATH:
            continue
        try:
            text = path.read_text(encoding="utf-8")
        except UnicodeDecodeError:
            leaks.append({"path": rel.as_posix(), "error": "not-utf8"})
            continue
        allowed = compatibility_aliases.get(rel)
        for line_number, line in enumerate(text.splitlines(), 1):
            matches = sorted({match.upper() for match in LEGACY_ROLE_RE.findall(line)})
            if not matches:
                continue
            record: dict[str, object] = {
                "path": rel.as_posix(),
                "line": line_number,
                "legacy_aliases": matches,
            }
            if allowed is not None and set(matches).issubset(allowed):
                record["classification"] = "LEGACY_INPUT_COMPATIBILITY"
                compatibility.append(record)
            else:
                record["classification"] = "ACTIVE_MUST_MIGRATE"
                leaks.append(record)
    return leaks, compatibility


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


def _compatibility_contract_errors(root: Path) -> list[str]:
    """Compatibility may shrink, but must never silently broaden to new paths."""
    errors: list[str] = []
    try:
        allowed_by_path = _compatibility_aliases(root)
    except roles.RoleModelError as exc:
        return [f"cannot derive compatibility aliases from Role Catalog: {exc}"]
    for rel, allowed in allowed_by_path.items():
        path = root / rel
        if not path.is_file():
            continue
        try:
            text = path.read_text(encoding="utf-8")
        except UnicodeDecodeError:
            errors.append(f"compatibility seam not UTF-8: {rel.as_posix()}")
            continue
        observed = {match.upper() for match in LEGACY_ROLE_RE.findall(text)}
        unexpected = sorted(observed - set(allowed))
        if unexpected:
            errors.append(
                f"compatibility seam {rel.as_posix()} contains unapproved legacy aliases: {unexpected}"
            )
    return errors


def check(root: Path) -> tuple[bool, dict[str, object]]:
    result: dict[str, object] = {
        "catalog": roles.CATALOG_PATH,
        "manifest": roles.MANIFEST_PATH,
        "legacy_production_hits": [],
        "legacy_compatibility_hits": [],
        "registry_boundary_errors": [],
        "compatibility_contract_errors": [],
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

    legacy_hits, compatibility_hits = _legacy_inventory(root)
    registry_errors = _registry_boundary(root)
    compatibility_errors = _compatibility_contract_errors(root)
    result["legacy_production_hits"] = legacy_hits
    result["legacy_compatibility_hits"] = compatibility_hits
    result["registry_boundary_errors"] = registry_errors
    result["compatibility_contract_errors"] = compatibility_errors
    if legacy_hits:
        errors.append(
            "legacy role aliases remain in active production source outside the "
            f"Catalog/bounded compatibility seams: {len(legacy_hits)} hit(s)"
        )
    errors.extend(registry_errors)
    errors.extend(compatibility_errors)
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