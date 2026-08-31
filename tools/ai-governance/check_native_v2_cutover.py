#!/usr/bin/env python3
"""Static hard-cutover proof for ordinary Huayan production entry.

The proof covers executable call paths, Registry discoverability and real profile
consumption. Legacy v1 may remain for migration/history only; ordinary execution
and repository-specific adapter configuration must be recoverable from current
remote default branch alone.
"""
from __future__ import annotations

import ast
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
ENTRY = ROOT / "tools/ai-governance/self_discovery.py"
BOOTSTRAP = ROOT / "tools/ai-governance/bootstrap_remote_main.py"
NATIVE = ROOT / "tools/ai-governance/native_v2.py"
PROFILE_MODULE = ROOT / "tools/ai-governance/agent_governance/native_v2_profile.py"
WORK_CONTROL = ROOT / "tools/ai-governance/agent_governance/work_control_v2.py"
WORKSPACE = ROOT / "tools/ai-governance/native_v2_workspace.py"
RESULT = ROOT / "tools/ai-governance/native_v2_result.py"
OWNER_MUTATION = ROOT / "tools/ai-governance/native_v2_owner.py"
OWNER_SCANNER = ROOT / "tools/ai-governance/owner_v2.py"
ROLES = ROOT / "tools/ai-governance/native_v2_roles.py"
SELF_DISCOVERY_CORE = ROOT / "tools/ai-governance/self_discovery_core.py"
TEMP_GUARD = ROOT / "tools/ai-governance/temp_workspace_guard.py"
VALIDATION_TIERS = ROOT / "tools/ai-governance/validation_tiers.py"
VALIDATION_RUNNER = ROOT / "tools/ai-governance/validation_runner.py"
GITIGNORE = ROOT / ".gitignore"
VALIDATION_SKILL = ROOT / ".agents/skills/validation/SKILL.md"
RULES_AUTONOMOUS = ROOT / ".agents/rules/autonomous-execution.md"
AGENTS_MD = ROOT / "AGENTS.md"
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


def _check_profile_consumption(findings: list[str]) -> None:
    native = _text(NATIVE)
    profile = _text(PROFILE_MODULE)
    core = _text(WORK_CONTROL)
    bootstrap = _text(BOOTSTRAP)
    workspace = _text(WORKSPACE)
    result = _text(RESULT)
    owner_mutation = _text(OWNER_MUTATION)
    owner_scanner = _text(OWNER_SCANNER)

    if "native_v2_control_plane" not in profile or "load_profile" not in profile:
        findings.append("Native-v2 profile adapter does not consume Registry control-plane profile")
    if "native_v2_profile" not in native or "PROFILE." not in native:
        findings.append("Native-v2 production adapter does not consume Registry-backed profile")
    for token in ('FULL_REPO = "skawu/huayan"', 'OWNER = "skawu"', "PROJECT_NUMBER = 2", "_ROUTE_PREFIX = {"):
        if token in native:
            findings.append(f"Native-v2 production adapter retains repository hardcode: {token}")
    if "commits/main" in native:
        findings.append("Native-v2 production adapter hardcodes default branch in GitHub commit read")
    if "field_titles=PROJECT_FIELD_TITLES" not in native:
        findings.append("Structural Admission does not consume Registry Project field mapping")
    if "PROFILE.canonical_branch" not in native:
        findings.append("fresh branch identity is not derived from Registry profile")
    if "validation_profile_by_route" not in native:
        findings.append("Native-v2 selection does not consume route validation profile")
    if "default_branch=DEFAULT_BRANCH" not in native:
        findings.append("Resolver input does not receive Registry default branch")

    if "refs/heads/main" in bootstrap or "origin/main" in bootstrap:
        findings.append("remote control-plane bootstrap still hardcodes main")
    if "ls-remote" not in bootstrap or "--symref" not in bootstrap:
        findings.append("bootstrap does not discover live remote default branch")

    if "PROFILE.default_branch" not in workspace:
        findings.append("workspace adapter does not consume Registry default branch")
    if "nv.DEFAULT_BRANCH" not in result:
        findings.append("Result v2 adapter does not consume Registry default branch")
    if "native_v2.DEFAULT_BRANCH" not in owner_mutation:
        findings.append("Owner mutation adapter does not consume Registry default branch")
    if "nv.DEFAULT_BRANCH" not in owner_scanner:
        findings.append("Owner scanner does not consume Registry default branch")

    for token in ("skawu/huayan", "Huayan 产品开发", "Project #2"):
        if token in core:
            findings.append(f"IO-free Work Control core contains repository/product hardcode: {token}")
    if "default_branch: str" not in core or "inp.default_branch" not in core:
        findings.append("IO-free resolver does not receive default branch as adapter input")


def _check_v3_operating_model(findings: list[str]) -> None:
    """B8: mechanically reject dual trigger semantics, a role-partitioned
    Developer queue, and missing occupancy/closable hooks.

    The Registry must carry BOTH machine projections, the projection must match
    the frozen module constants (never a second table), and the production
    self-discovery core must consume the router plus the agent-global occupancy
    helper. Deprecated aliases must normalize to the same path only.
    """
    data = _registry()
    policies = data.get("governance_policies") or {}
    if not isinstance(policies, dict):
        findings.append("Registry governance_policies missing")
        return

    trigger_projection = policies.get("native_v2_role_triggers")
    if not isinstance(trigger_projection, dict):
        findings.append("Registry native_v2_role_triggers projection missing")
    else:
        expected = {
            "作为产品负责人，执行当前工作": "HR-01",
            "作为架构负责人，执行当前工作": "HR-02",
            "作为项目交付负责人，执行当前工作": "HR-03",
            "作为工程体系负责人，执行当前工作": "HR-04",
            "作为质量与发布负责人，执行当前工作": "HR-05",
            "作为项目高级开发工程师，执行当前工作": "HR-DEV-01",
        }
        if trigger_projection.get("triggers") != expected:
            findings.append("Registry role-trigger table drifts from canonical V3 mapping")
        if trigger_projection.get("deprecated_normalization") != \
                "same-role-aware-native-v2-path":
            findings.append("deprecated aliases are not pinned to the same Native-v2 path")
        if not trigger_projection.get("deprecated_generic_triggers"):
            findings.append("deprecated generic triggers are not machine-identifiable")

    model = policies.get("native_v2_operating_model")
    if not isinstance(model, dict):
        findings.append("Registry native_v2_operating_model projection missing")
    else:
        if model.get("role_queues_are_views_only") is not True:
            findings.append("V3 model does not pin role queues to derived views")
        if model.get("developer_queue_scope") != "global":
            findings.append("Developer queue is not global (role-partitioned queue rejected)")
        if model.get("one_active_task_per_agent") is not True:
            findings.append("V3 model does not enforce one-active-task per agent")
        if model.get("developer_closure_statement") != "Result v2 / waiting-review":
            findings.append("V3 model developer-closure statement drifted")

    roles_text = _text(ROLES)
    for token in ("def route_trigger", "def agent_occupancy",
                  "def developer_closable", "def global_developer_ready_queue",
                  "def role_queue_view", "def workspace_release_decision",
                  "def execution_closure_progress"):
        if token not in roles_text:
            findings.append(f"V3 operating-model module missing hook: {token}")

    core = _text(SELF_DISCOVERY_CORE)
    if "nvr.route_trigger(" not in core:
        findings.append("self-discovery core does not consume the V3 role router")
    if "agent_global_occupancy(" not in core:
        findings.append("self-discovery core lacks agent-global occupancy hook")
    if 'state == "breach"' not in core:
        findings.append("self-discovery core does not BLOCK on one-active-task breach")

    # A second mutable role queue store/carrier must never exist.
    for banned in ("role_queue.json", "role-queue.json", "developer_queue.json"):
        if (ROOT / banned).exists():
            findings.append(f"second mutable role/developer queue store present: {banned}")

    # S2-B1 runtime boundary: the production entry must publish the dispatch-
    # bound developer-execution-context (non-terminal continuation) and must
    # never again expose a handoff/pending pseudostate.  The continuation entry
    # must carry the mechanical no-delta failure code.
    if "build_developer_execution_context" not in _text(
            ROOT / "tools/ai-governance/bootstrap_remote_main.py"):
        findings.append("production entry does not publish the "
                        "developer-execution-context")
    for token in ("NATIVE-V2-HANDOFF", "EXECUTE-IMPLEMENTATION-PENDING"):
        if token in _text(ROOT / "tools/ai-governance/bootstrap_remote_main.py"):
            findings.append(f"production entry still exposes {token}")
    continuation_text = _text(ROOT / "tools/ai-governance/native_v2_continuation.py")
    for token in ("def verify_continuation", "CODE_CONTROL_CHANGED",
                  "CODE_CLAIM_FOREIGN", "CONTINUATION-VERIFIED"):
        if token not in continuation_text:
            findings.append(f"continuation entry missing hook: {token}")
    execute_text = _text(ROOT / "tools/ai-governance/native_v2_execute.py")
    if "EXECUTE-IMPLEMENTATION-EMPTY" not in execute_text:
        findings.append("closure engine lacks the mechanical no-delta failure "
                        "(EXECUTE-IMPLEMENTATION-EMPTY)")


def _check_temp_workspace_contract(findings: list[str]) -> None:
    """Q16: the machine contract for the agent temporary workspace."""
    if not TEMP_GUARD.exists():
        findings.append("Q16 temp-workspace guard module missing")
        return
    guard_text = _text(TEMP_GUARD)
    for token in ("def safety_gate", "TEMP_ROOT = \"temp/\"",
                  "def tracked_temp_paths", "def staged_temp_paths",
                  "def committed_temp_paths", "--gate"):
        if token not in guard_text:
            findings.append(f"Q16 guard missing hook/token: {token}")

    policies = (_registry().get("governance_policies") or {})
    policy = policies.get("agent_temporary_workspace")
    if not isinstance(policy, dict):
        findings.append("Registry agent_temporary_workspace policy missing")
        return
    if policy.get("root") != "temp/":
        findings.append("Q16 policy root drift")
    if policy.get("authority") is not False:
        findings.append("Q16 policy must pin authority=false")
    if policy.get("persistent") is not True:
        findings.append("Q16 policy must allow persistent temp")
    if policy.get("recovery") != "github-and-remote-branch-only":
        findings.append("Q16 recovery must be GitHub+remote only")
    for item in ("tracked", "staged", "force-added", "committed", "pr-diff",
                 "release-artifact"):
        if item not in (policy.get("prohibited") or []):
            findings.append(f"Q16 prohibition missing: {item}")
    if policy.get("safety_gate") != "tools/ai-governance/temp_workspace_guard.py":
        findings.append("Q16 policy safety_gate drift")

    if "temp/" not in _text(GITIGNORE):
        findings.append("Q16 .gitignore temp/ protection missing")
    agents = _text(AGENTS_MD)
    if "temp/" not in agents or "authority=false" not in agents:
        findings.append("Q16 AGENTS.md short rule missing")
    rules = _text(RULES_AUTONOMOUS)
    for token in ("J9 Agent 临时工作区", "temp_workspace_guard.py",
                  "authority=false", "pre-Result"):
        if token not in rules:
            findings.append(f"Q16 autonomous-execution token missing: {token}")

    # live repository must be clean of tracked/staged temp right now
    try:
        sys.path.insert(0, str(ROOT / "tools/ai-governance"))
        import temp_workspace_guard as guard
        tracked = guard.tracked_temp_paths(ROOT)
        staged = guard.staged_temp_paths(ROOT)
        if tracked:
            findings.append(f"Q16 live tracked temp present: {tracked[:3]}")
        if staged:
            findings.append(f"Q16 live staged temp present: {staged[:3]}")
        if not guard.gitignore_protects(ROOT):
            findings.append("Q16 live .gitignore temp/ protection not effective")
    except Exception as exc:  # noqa: BLE001 - fail-closed on any guard failure
        findings.append(f"Q16 live guard check failed: {exc}")


def _check_validation_efficiency(findings: list[str]) -> None:
    """Q17: risk-proportional tiers + observable long-run contract."""
    if not VALIDATION_TIERS.exists() or not VALIDATION_RUNNER.exists():
        findings.append("Q17 validation tier/runner module missing")
        return
    tiers_text = _text(VALIDATION_TIERS)
    for token in ("\"focused\"", "\"impacted-profile\"", "\"full-profile\"",
                  "\"production-acceptance\"", "def select_tiers",
                  "def correction_scope", "def already_covered_eligible",
                  "FULL_ESCALATION_TRIGGERS"):
        if token not in tiers_text:
            findings.append(f"Q17 tier vocabulary/hook missing: {token}")

    runner_text = _text(VALIDATION_RUNNER)
    for token in ("START", "HEARTBEAT", "PASS", "FAIL", "BLOCK", "process=running"):
        if token not in runner_text:
            findings.append(f"Q17 runner observable token missing: {token}")
    if "ETA" in runner_text.replace("never an ETA", "").replace(
            "no ETA", "").replace("forbidden", ""):
        # any other mention of ETA suggests invented estimates
        findings.append("Q17 runner mentions ETA outside the ban")

    policies = (_registry().get("governance_policies") or {})
    vp = policies.get("validation_execution_policy")
    if not isinstance(vp, dict):
        findings.append("Registry validation_execution_policy missing")
        return
    if vp.get("required_checks_role") != "catalog":
        findings.append("Q17 required_checks must be a catalog, not always-run")
    if list(vp.get("default_atomic_path") or []) != ["focused", "impacted-profile"]:
        findings.append("Q17 default atomic path drift")
    if (vp.get("long_run_observability") or {}).get("heartbeat_max_seconds", 99) > 30:
        findings.append("Q17 heartbeat must be <= 30 seconds")
    if (vp.get("long_run_observability") or {}).get("eta") != "forbidden":
        findings.append("Q17 ETA must be forbidden")

    skill = _text(VALIDATION_SKILL)
    for token in ("Execution Tiers & Observability", "focused -> impacted-profile",
                  "full-profile", "HEARTBEAT", "禁止发明 ETA"):
        if token not in skill:
            findings.append(f"Q17 validation SKILL token missing: {token}")

    rules = _text(RULES_AUTONOMOUS)
    for token in ("J10 风险比例验证与可观测性", "validation_runner.py",
                  "禁止 ETA", "required_checks` 永远是 catalog"):
        if token not in rules:
            findings.append(f"Q17 autonomous-execution token missing: {token}")


def check() -> list[str]:
    entry = _text(ENTRY)
    bootstrap = _text(BOOTSTRAP)
    native = _text(NATIVE)
    findings: list[str] = []

    _check_registry(findings)
    _check_profile_consumption(findings)
    _check_v3_operating_model(findings)
    _check_temp_workspace_contract(findings)
    _check_validation_efficiency(findings)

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
        findings.append("Native-v2 live remote default-branch fact missing")

    for path in (ENTRY, BOOTSTRAP, NATIVE, PROFILE_MODULE, WORK_CONTROL, WORKSPACE,
                 RESULT, OWNER_MUTATION, OWNER_SCANNER):
        _calls(path)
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
    print("NATIVE-V2-CUTOVER0: executable entry, Registry profile consumption and Git policy are Native-v2-only")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
