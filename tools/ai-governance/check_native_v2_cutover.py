#!/usr/bin/env python3
"""Static hard-cutover proof for ordinary Huayan production entry.

The proof covers executable call paths and Registry discoverability. Legacy v1
may remain for migration/history only; ordinary execution and its adapter
profile must be mechanically recoverable from current main alone.
"""
from __future__ import annotations

import ast
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
ENTRY = ROOT / "tools/ai-governance/self_discovery.py"
BOOTSTRAP = ROOT / "tools/ai-governance/bootstrap_remote_main.py"
NATIVE = ROOT / "tools/ai-governance/native_v2.py"
REGISTRY = ROOT / ".agents/registry.json"
CHECK_COMMAND = "python tools/ai-governance/check_native_v2_cutover.py"

EXPECTED_PROFILE = {
    "schema_version": 2,
    "ordinary_execution": "native-v2",
    "generic_entry": "tools/ai-governance/self_discovery.py",
    "explicit_entry": "tools/ai-governance/self_discovery.py",
    "remote_main_launcher": "tools/ai-governance/bootstrap_remote_main.py",
    "developer_entry": "tools/ai-governance/native_v2.py",
    "workspace_entry": "tools/ai-governance/native_v2_workspace.py",
    "result_publisher": "tools/ai-governance/native_v2_result.py",
    "owner_mutation": "tools/ai-governance/native_v2_owner.py",
    "owner_scanner": "tools/ai-governance/owner_v2.py",
    "migration_entry": "tools/ai-governance/native_v2_migrate.py",
    "repository": "skawu/huayan",
    "project_owner": "skawu",
    "project_number": 2,
    "default_branch": "main",
    "project_field_titles": {
        "work_type": "WorkType",
        "product_stage": "ProductStage",
        "product_version": "产品版本",
    },
    "branch_prefix_by_route": {
        "governance.agent-assets": "chore",
        "code.cpp": "feat",
        "ui.qml": "feat",
        "build.cmake": "build",
        "docs.formal": "docs",
        "architecture.design": "design",
        "review.pr": "chore",
        "release.delivery": "chore",
    },
    "fresh_branch_template": "{prefix}/{issue}-task",
    "work_control_marker": "<!-- huayan-work-control:v2 -->",
    "claim_marker": "<!-- huayan-claim:v2 -->",
    "result_marker": "<!-- huayan-result:v2 -->",
    "legacy_ordinary_fallback": False,
}


class CutoverError(RuntimeError):
    pass


def _text(path: Path) -> str:
    if not path.is_file():
        raise CutoverError(f"missing required production file: {path.relative_to(ROOT)}")
    return path.read_text(encoding="utf-8")


def _calls(path: Path) -> set[str]:
    tree = ast.parse(_text(path), filename=str(path))
    calls: set[str] = set()
    for node in ast.walk(tree):
        if not isinstance(node, ast.Call):
            continue
        fn = node.func
        if isinstance(fn, ast.Name):
            calls.add(fn.id)
        elif isinstance(fn, ast.Attribute):
            calls.add(fn.attr)
    return calls


def _registry() -> dict:
    try:
        data = json.loads(_text(REGISTRY))
    except json.JSONDecodeError as exc:
        raise CutoverError(f"Registry JSON invalid: {exc}") from exc
    if not isinstance(data, dict):
        raise CutoverError("Registry root must be an object")
    return data


def _check_registry(findings: list[str]) -> None:
    data = _registry()
    policies = data.get("governance_policies") or {}
    policy = policies.get("native_v2_control_plane") if isinstance(policies, dict) else None
    if policy != EXPECTED_PROFILE:
        findings.append("Registry native_v2_control_plane profile missing or drifted")
        return

    machine_facts = (data.get("authority") or {}).get("machine_facts")
    if not isinstance(machine_facts, list) or "tools/ai-governance/" not in machine_facts:
        findings.append("Registry authority.machine_facts does not include tools/ai-governance/")

    profiles = data.get("validation_profiles")
    profile_ids = {
        item.get("id") for item in profiles or []
        if isinstance(item, dict) and isinstance(item.get("id"), str)
    } if isinstance(profiles, list) else set()
    governance = next(
        (item for item in profiles or []
         if isinstance(item, dict) and item.get("id") == "governance"), None
    ) if isinstance(profiles, list) else None
    checks = governance.get("required_checks") if isinstance(governance, dict) else None
    if not isinstance(checks, list) or CHECK_COMMAND not in checks:
        findings.append("governance validation profile does not require Native-v2 cutover proof")

    routes = data.get("task_routes")
    route_map = {
        item.get("id"): item for item in routes or []
        if isinstance(item, dict) and isinstance(item.get("id"), str)
    } if isinstance(routes, list) else {}
    prefixes = policy["branch_prefix_by_route"]
    if set(prefixes) != set(route_map):
        findings.append("Native-v2 branch-prefix profile does not exactly cover Registry routes")
    for route_id, route in route_map.items():
        validation = route.get("validation_profile")
        if not isinstance(validation, str) or validation not in profile_ids:
            findings.append(f"route validation profile unreadable: {route_id}")

    git_policy = policies.get("git_policy") if isinstance(policies, dict) else None
    if not isinstance(git_policy, dict):
        findings.append("Registry git_policy missing")
    else:
        if policy["default_branch"] != git_policy.get("default_base"):
            findings.append("Native-v2 default branch drifts from Registry git default_base")
        pattern = git_policy.get("branch_pattern")
        if not isinstance(pattern, str) or not pattern:
            findings.append("Registry branch_pattern missing")
        else:
            for route_id, prefix in prefixes.items():
                candidate = policy["fresh_branch_template"].format(prefix=prefix, issue=123)
                if re.fullmatch(pattern, candidate) is None:
                    findings.append(
                        f"Native-v2 fresh branch violates Registry git policy: {route_id} -> {candidate}")

    for key in (
        "generic_entry", "explicit_entry", "remote_main_launcher", "developer_entry",
        "workspace_entry", "result_publisher", "owner_mutation", "owner_scanner",
        "migration_entry",
    ):
        path = ROOT / str(policy[key])
        if not path.is_file():
            findings.append(f"Registry Native-v2 profile points to missing file: {policy[key]}")


def check() -> list[str]:
    entry = _text(ENTRY)
    bootstrap = _text(BOOTSTRAP)
    native = _text(NATIVE)
    findings: list[str] = []

    _check_registry(findings)

    if "bootstrap_remote_main" not in entry or "bootstrap_main" not in entry:
        findings.append("ordinary entry is not hard-routed to bootstrap_remote_main")
    if "native_v2.py" not in bootstrap:
        findings.append("bootstrap does not invoke native_v2.py")
    if "native_v2_workspace.py" not in bootstrap:
        findings.append("post-Claim launcher does not materialize Native-v2 workspace")
    if 'result["must_continue"] = True' not in bootstrap:
        findings.append("Native-v2 handoff does not require same-session continuation")

    for token in ("prepare_ready_v2.py", "self_discovery_core.py"):
        if token in bootstrap:
            findings.append(f"legacy executable path reachable from bootstrap: {token}")

    if "wc.resolve(" not in native:
        findings.append("Native-v2 production adapter does not call unified resolver")
    if native.count("wc.resolve(") < 2:
        findings.append("Native-v2 does not mechanically contain pre/post Claim resolver passes")
    if "publish_claim" not in native:
        findings.append("Native-v2 Claim v2 production mutation missing")
    if "fetch_remote_main_sha" not in native:
        findings.append("Native-v2 live remote-main fact missing")

    _calls(ENTRY)
    _calls(BOOTSTRAP)
    _calls(NATIVE)
    return findings


def main() -> int:
    try:
        findings = check()
    except (CutoverError, OSError, SyntaxError, KeyError, ValueError) as exc:
        print(f"NATIVE-V2-CUTOVER-BLOCK: {exc}")
        return 2
    if findings:
        print("NATIVE-V2-CUTOVER-BLOCK")
        for item in findings:
            print(f"- {item}")
        return 1
    print("NATIVE-V2-CUTOVER0: executable entry, Registry profile and Git policy are Native-v2-only")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
