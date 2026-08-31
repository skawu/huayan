#!/usr/bin/env python3
"""Static hard-cutover proof for ordinary Huayan production entry.

The proof covers both executable call paths and Registry discoverability. Legacy
v1 implementation may remain for migration/history tests, but it must not be
reachable from ordinary execution and the final Native-v2 production profile
must be mechanically discoverable from current main alone.
"""
from __future__ import annotations

import ast
import json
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
    "project_number": 2,
    "default_branch": "main",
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
    policy = (data.get("governance_policies") or {}).get("native_v2_control_plane")
    if policy != EXPECTED_PROFILE:
        findings.append("Registry native_v2_control_plane profile missing or drifted")
        return

    machine_facts = (data.get("authority") or {}).get("machine_facts")
    if not isinstance(machine_facts, list) or "tools/ai-governance/" not in machine_facts:
        findings.append("Registry authority.machine_facts does not include tools/ai-governance/")

    profiles = data.get("validation_profiles")
    governance = None
    if isinstance(profiles, list):
        governance = next(
            (item for item in profiles
             if isinstance(item, dict) and item.get("id") == "governance"), None)
    checks = governance.get("required_checks") if isinstance(governance, dict) else None
    if not isinstance(checks, list) or CHECK_COMMAND not in checks:
        findings.append("governance validation profile does not require Native-v2 cutover proof")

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

    forbidden_bootstrap = (
        "prepare_ready_v2.py",
        "self_discovery_core.py",
        "machine-state/v1",
        "huayan-execution:v1",
        "claim:v1",
    )
    for token in forbidden_bootstrap:
        if token.endswith(".py") and token in bootstrap:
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
    except (CutoverError, OSError, SyntaxError) as exc:
        print(f"NATIVE-V2-CUTOVER-BLOCK: {exc}")
        return 2
    if findings:
        print("NATIVE-V2-CUTOVER-BLOCK")
        for item in findings:
            print(f"- {item}")
        return 1
    print("NATIVE-V2-CUTOVER0: ordinary executable entry and Registry profile are Native-v2-only")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
