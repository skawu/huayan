#!/usr/bin/env python3
"""Validate V2.1 hard-policy source -> fail-closed executor coverage (Issue #1498)."""
from __future__ import annotations

import argparse
import json
import re
import shlex
import sys
from pathlib import Path
from typing import Any

sys.dont_write_bytecode = True
SCRIPT_DIR = Path(__file__).resolve().parent
if str(SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR))
from agent_governance.diagnostics import Reporter  # noqa: E402

REGISTRY_PATH = ".agents/registry.json"
CHECKER_CMD = "python -B tools/ai-governance/check_policy_enforcement_coverage.py"
UNITTEST_CMD = 'python -m unittest discover -s tools/ai-governance/tests -p "test_*.py"'
SMOKE_PATH = ".github/workflows/ai-governance-smoke.yml"
SMOKE_STEP_ID = "policy_coverage"
CORE_CMD = "python -B tools/ai-governance/check_core_skill_boundaries.py"
GIT_CMD = "python -B tools/ai-governance/check_git_delivery_boundaries.py"
LIFECYCLE_CMD = "python -B tools/ai-governance/check_agent_skill_lifecycle.py"
ROOT_CMD = "python tools/ai-governance/check_agent_root_contract.py"
ASSETS_CMD = "python tools/ai-governance/check_agent_assets.py --strict"
SCOPE_CMD = "python tools/ai-governance/check_agent_instruction_scopes.py"
PHASE_CMD = "python -B tools/ai-governance/check_agent_phase_loading.py"
COLLAB_CMD = "python -B tools/ai-governance/check_agent_collaboration.py"

BASE_GOVERNANCE_CHECKS: tuple[str, ...] = (
    ROOT_CMD,
    "python tools/ai-governance/check_agent_adapter_render.py",
    UNITTEST_CMD,
    CORE_CMD, GIT_CMD, LIFECYCLE_CMD,
    "python tools/ai-governance/check_text_encoding.py",
    ASSETS_CMD, SCOPE_CMD,
    "python tools/ai-governance/check_agent_context.py",
    "python tools/ai-governance/check_agent_projection.py",
    PHASE_CMD,
    "python tools/ai-governance/check_agent_references.py",
    "python tools/ai-governance/check_agent_skill_format.py",
    "python tools/ai-governance/check_agent_routes.py",
    "python tools/ai-governance/check_agent_command_freshness.py",
    "python tools/ai-governance/check_agent_tool_neutrality.py",
    "python tools/ai-governance/check_agent_memory.py",
    "python tools/ai-governance/check_pr_writeback.py --template",
    COLLAB_CMD,
)
# F28 (#2812) CONTRACT MIGRATION (mechanical rebaseline, deliberate): coverage is
# now required for the strict Git Flow machine policy fields, including the
# separated commit types / branch classes / edges / canonical merge method and the
# long-lived direct-write prohibition.
GIT_POLICY_KEYS = (
    "development_truth_branch", "release_truth_branch", "commit_types",
    "branch_classes", "branch_patterns", "branch_edges",
    "canonical_merge_method", "forbidden_merge_methods",
    "one_issue_one_active_branch", "one_issue_one_open_pr", "draft_pr_required",
    "delete_source_branch_after_merge", "direct_long_lived_write_allowed",
    "routine_force_push_allowed", "published_branch_history_rewrite_allowed",
    "existing_branches_grandfathered",
)
# F28 (#2812) TAG POLICY ENFORCEMENT: the release tag policy is machine-enforced
# too.  Every declared ``tag_policy`` field must be covered by a hard policy whose
# source is the exact registry field, enforced by the git-delivery checker; the
# tag ACTION fields additionally point at the existing manual release surface
# (``skill:release-executor``).  No second tag checker / Skill is introduced.
TAG_POLICY_KEYS = (
    "patterns", "annotated_required", "immutable", "release_truth_branch",
    "fresh_absence_required_before_create", "exact_main_target_required",
    "move_existing_tag_allowed", "delete_existing_tag_allowed",
)
TAG_ACTION_KEYS = frozenset({
    "annotated_required", "immutable", "fresh_absence_required_before_create",
    "exact_main_target_required", "move_existing_tag_allowed",
    "delete_existing_tag_allowed",
})
CORE_SKILLS = (
    "atomic-task-gate", "planning", "coding", "validation",
    "branch-lifecycle", "git-commit", "pr", "code-review", "owner-gate",
)
REQUIRED_CLASSES = frozenset({
    "authority", "task-gate", "owner-decision", "external-capability", "semantic-change",
    "scoped-instruction", "phase-loading", "core-skill", "skill-lifecycle", "git-policy",
    "validation", "collaboration", "checker-side-effects", "wbs-governance",
})
STATIC_CLASS = {
    "authority.root":"authority", "authority.registry":"authority",
    "task.atomic-gate":"task-gate", "task.scope-stop":"task-gate",
    "owner.boundary":"owner-decision", "external.capability":"external-capability",
    "semantic.change":"semantic-change", "scope.additive":"scoped-instruction",
    "scope.conflict":"scoped-instruction", "phase.deferred":"phase-loading",
    "phase.body-limit":"phase-loading", "lifecycle.skills":"skill-lifecycle",
    "git.stale-validation-review":"git-policy", "git.expected-head":"git-policy",
    "git.merge-cleanup":"git-policy", "validation.four-state-evidence":"validation",
    "collaboration.explicit-relay":"collaboration", "checker.side-effects":"checker-side-effects",
    "wbs.governance":"wbs-governance", "wbs.planner":"wbs-governance", "wbs.reviewer":"wbs-governance",
}
REQUIRED_POLICY_IDS = frozenset(
    set(STATIC_CLASS)
    | {f"core.{x}" for x in CORE_SKILLS}
    | {f"git.{x}" for x in GIT_POLICY_KEYS}
    | {f"tag.{x}" for x in TAG_POLICY_KEYS}
)
OWNER_ALLOWED_CLASSES = frozenset({"owner-decision", "external-capability", "semantic-change"})
ENFORCING_TYPES = frozenset({"checker", "workflow", "owner-gate", "protection"})
KNOWN_EXECUTOR_TYPES = ENFORCING_TYPES | {"evidence"}


def required_class(pid: str) -> str | None:
    if pid.startswith("core.") and pid[5:] in CORE_SKILLS:
        return "core-skill"
    if pid.startswith("git.") and pid[4:] in GIT_POLICY_KEYS:
        return "git-policy"
    if pid.startswith("tag.") and pid[4:] in TAG_POLICY_KEYS:
        return "git-policy"
    return STATIC_CLASS.get(pid)


def required_binding(pid: str) -> tuple[list[str], list[tuple[str, str]]]:
    if pid.startswith("core."):
        skill = pid[5:]
        cmd = CORE_CMD if skill in {"atomic-task-gate","planning","coding","validation"} else GIT_CMD
        return [f"skill:{skill}"], [("checker", cmd)]
    if pid.startswith("git.") and pid[4:] in GIT_POLICY_KEYS:
        key = pid[4:]
        executors = [("checker", GIT_CMD)]
        if key == "delete_source_branch_after_merge":
            # F28 (#2812): the branch-lifecycle workflow is the runtime
            # enforcement / readback surface for post-merge source cleanup.
            executors.append(("workflow", "ai-branch-lifecycle.yml#classify"))
        return [f"registry:governance_policies.git_policy.{key}"], executors
    if pid.startswith("tag.") and pid[4:] in TAG_POLICY_KEYS:
        key = pid[4:]
        executors = [("checker", GIT_CMD)]
        if key in TAG_ACTION_KEYS:
            executors.append(("evidence", "skill:release-executor"))
        return [f"registry:governance_policies.tag_policy.{key}"], executors
    table = {
        "authority.root":(["file:AGENTS.md"],[("checker",ROOT_CMD)]),
        "authority.registry":(["file:.agents/registry.json"],[("checker",ASSETS_CMD)]),
        "task.atomic-gate":(["skill:atomic-task-gate"],[("checker",CORE_CMD)]),
        "task.scope-stop":(["file:AGENTS.md","skill:atomic-task-gate"],[("checker",ROOT_CMD)]),
        "owner.boundary":(["skill:owner-gate"],[("checker",GIT_CMD),("owner-gate","skill:owner-gate")]),
        "external.capability":(["rule:security"],[("owner-gate","skill:owner-gate")]),
        "semantic.change":(["file:AGENTS.md"],[("owner-gate","skill:owner-gate")]),
        "scope.additive":(["registry:instruction_scopes"],[("checker",SCOPE_CMD)]),
        "scope.conflict":(["registry:rules"],[("checker",SCOPE_CMD)]),
        "phase.deferred":(["registry:task_routes"],[("checker",PHASE_CMD)]),
        "phase.body-limit":(["registry:task_routes"],[("checker",PHASE_CMD)]),
        "lifecycle.skills":(["registry:skills"],[("checker",LIFECYCLE_CMD)]),
        "git.stale-validation-review":(["skill:code-review","skill:pr"],[("checker",GIT_CMD)]),
        "git.expected-head":(["skill:pr"],[("checker",GIT_CMD)]),
        "git.merge-cleanup":(["skill:pr","skill:branch-lifecycle"],[("checker",GIT_CMD)]),
        "validation.four-state-evidence":(["skill:validation"],[("checker",CORE_CMD)]),
        "collaboration.explicit-relay":(["rule:ai-collaboration"],[("checker",COLLAB_CMD),("workflow","ai-governance-smoke.yml#collaboration")]),
        "checker.side-effects":(["rule:security"],[("checker",UNITTEST_CMD)]),
        "wbs.governance":(["rule:wbs-governance"],[("checker",UNITTEST_CMD)]),
        "wbs.planner":(["skill:wbs-planner"],[("checker",LIFECYCLE_CMD)]),
        "wbs.reviewer":(["skill:wbs-reviewer"],[("checker",UNITTEST_CMD)]),
    }
    return table[pid]


def _load(root: Path, reporter: Reporter) -> dict[str, Any] | None:
    try:
        data = json.loads((root / REGISTRY_PATH).read_text(encoding="utf-8"))
        if not isinstance(data, dict): raise ValueError("registry root must be object")
        return data
    except (OSError, UnicodeError, json.JSONDecodeError, ValueError) as exc:
        reporter.error("PC001", f"registry/coverage malformed: {exc}", REGISTRY_PATH); return None


def _entries(data: dict[str, Any], key: str) -> dict[str, dict[str, Any]]:
    raw=data.get(key,[])
    return {x["id"]:x for x in raw if isinstance(x,dict) and isinstance(x.get("id"),str)} if isinstance(raw,list) else {}


def _gov_checks(data: dict[str, Any]) -> list[str]:
    for p in data.get("validation_profiles",[]):
        if isinstance(p,dict) and p.get("id")=="governance":
            v=p.get("required_checks",[]); return [x for x in v if isinstance(x,str)] if isinstance(v,list) else []
    return []


def _registry_path(data: dict[str,Any], dotted: str) -> bool:
    cur:Any=data
    for part in dotted.split("."):
        if not part or not isinstance(cur,dict) or part not in cur:return False
        cur=cur[part]
    return True


def _source_exists(root: Path, data: dict[str,Any], ref: str) -> bool:
    if ref.startswith("file:"):
        rel=ref[5:]; return bool(rel and not rel.startswith("/") and ".." not in Path(rel).parts and (root/rel).is_file())
    if ref.startswith("rule:"):
        x=_entries(data,"rules").get(ref[5:]); return bool(x and isinstance(x.get("path"),str) and (root/x["path"]).is_file())
    if ref.startswith("skill:"):
        x=_entries(data,"skills").get(ref[6:]); return bool(x and isinstance(x.get("path"),str) and (root/x["path"]).is_file())
    if ref.startswith("scope:"): return ref[6:] in _entries(data,"instruction_scopes")
    if ref.startswith("route:"): return ref[6:] in _entries(data,"task_routes")
    if ref.startswith("registry:"): return _registry_path(data,ref[9:])
    return False


def _checker_exists(root: Path, command: str) -> bool:
    if command == UNITTEST_CMD:
        return (root / "tools/ai-governance/tests").is_dir()
    try: parts=shlex.split(command)
    except ValueError:return False
    if not parts or not parts[0].startswith("python"):return False
    script=next((x for x in parts[1:] if x.endswith(".py")),None)
    return bool(script and not script.startswith("/") and ".." not in Path(script).parts and (root/script).is_file())


def _matrix(data: dict[str,Any], policies:list[dict[str,Any]], reporter:Reporter)->dict[str,dict[str,Any]]:
    by_id={}
    for p in policies:
        pid=p.get("id")
        if not isinstance(pid,str) or not pid: reporter.error("PC001","coverage policy missing id",REGISTRY_PATH);continue
        if pid in by_id:reporter.error("PC002",f"duplicate policy id: {pid}",REGISTRY_PATH)
        else:by_id[pid]=p
    missing=sorted(REQUIRED_POLICY_IDS-set(by_id))
    if missing:reporter.error("PC002",f"missing required policy ids: {', '.join(missing)}",REGISTRY_PATH)
    extra=sorted(set(by_id)-REQUIRED_POLICY_IDS)
    if extra:reporter.error("PC002",f"unsupported/self-declared policy ids: {', '.join(extra)}",REGISTRY_PATH)
    classes={p.get("class") for p in policies if isinstance(p.get("class"),str)}
    mc=sorted(REQUIRED_CLASSES-classes)
    if mc:reporter.error("PC002",f"missing required policy classes: {', '.join(mc)}",REGISTRY_PATH)
    unknown=sorted(classes-REQUIRED_CLASSES)
    if unknown:reporter.error("PC002",f"unsupported policy classes: {', '.join(unknown)}",REGISTRY_PATH)
    for pid in REQUIRED_POLICY_IDS:
        p=by_id.get(pid); expected=required_class(pid)
        if p is not None and p.get("class")!=expected:reporter.error("PC002",f"policy class mismatch: {pid} must be {expected}",REGISTRY_PATH)
    return by_id


def _policy(root:Path,data:dict[str,Any],p:dict[str,Any],reporter:Reporter)->None:
    pid=p.get("id"); pclass=p.get("class")
    refs=p.get("source_refs")
    if not isinstance(refs,list) or not refs or not all(isinstance(x,str) and x for x in refs):reporter.error("PC003",f"policy {pid} has no stable source_refs",REGISTRY_PATH);refs=[]
    for ref in refs:
        if not _source_exists(root,data,ref):reporter.error("PC003",f"dangling source_ref for {pid}: {ref}",REGISTRY_PATH)
    if pid in REQUIRED_POLICY_IDS:
        src,reqex=required_binding(pid)
        for ref in src:
            if ref not in refs:reporter.error("PC003",f"required source binding missing for {pid}: {ref}",REGISTRY_PATH)
    else:reqex=[]
    if p.get("failure_mode")!="block":reporter.error("PC004",f"hard policy must failure_mode=block: {pid}",REGISTRY_PATH)
    exs=p.get("executors")
    if not isinstance(exs,list) or not exs:reporter.error("PC004",f"hard policy has no executor: {pid}",REGISTRY_PATH);return
    actual=set(); enforcing=0; gov=_gov_checks(data)
    for ex in exs:
        if not isinstance(ex,dict) or not isinstance(ex.get("type"),str) or not isinstance(ex.get("ref"),str):reporter.error("PC013",f"malformed executor for {pid}",REGISTRY_PATH);continue
        et,ref=ex["type"],ex["ref"]; actual.add((et,ref))
        if et not in KNOWN_EXECUTOR_TYPES:reporter.error("PC013",f"unknown executor type for {pid}: {et}",REGISTRY_PATH);continue
        if et in ENFORCING_TYPES:enforcing+=1
        if et=="checker" and (ref not in gov or not _checker_exists(root,ref)):reporter.error("PC005",f"dangling/non-profile checker executor for {pid}: {ref}",REGISTRY_PATH)
        elif et=="workflow":
            if "#" not in ref:reporter.error("PC006",f"workflow executor missing #step-id for {pid}: {ref}",REGISTRY_PATH);continue
            name,step=ref.split("#",1); wf=root/".github"/"workflows"/name
            try:text=wf.read_text(encoding="utf-8")
            except (OSError,UnicodeError):text=""
            if not step or re.search(rf"^\s*(?:-\s*)?id:\s*{re.escape(step)}\s*$",text,re.MULTILINE) is None:reporter.error("PC006",f"dangling workflow executor for {pid}: {ref}",REGISTRY_PATH)
        elif et=="owner-gate" and (pclass not in OWNER_ALLOWED_CLASSES or ref!="skill:owner-gate" or not _source_exists(root,data,ref)):reporter.error("PC007",f"owner-gate executor not allowed for {pid}/{pclass}: {ref}",REGISTRY_PATH)
        elif et=="protection":reporter.error("PC013",f"unsupported protection executor without repository proof: {pid}:{ref}",REGISTRY_PATH)
    if not enforcing:reporter.error("PC004",f"hard policy cannot be evidence-only: {pid}",REGISTRY_PATH)
    for binding in reqex:
        if binding not in actual:reporter.error("PC005",f"required executor binding missing for {pid}: {binding}",REGISTRY_PATH)


def _group_guards(data:dict[str,Any],by_id:dict[str,dict[str,Any]],reporter:Reporter)->None:
    gp=data.get("governance_policies"); git=gp.get("git_policy") if isinstance(gp,dict) else None
    if not isinstance(git,dict):reporter.error("PC008","governance_policies.git_policy missing",REGISTRY_PATH)
    else:
        for k in GIT_POLICY_KEYS:
            p=by_id.get(f"git.{k}"); ref=f"registry:governance_policies.git_policy.{k}"
            if p is None or ref not in p.get("source_refs",[]):reporter.error("PC008",f"git_policy key not covered: {k}",REGISTRY_PATH)
    tag = gp.get("tag_policy") if isinstance(gp,dict) else None
    if not isinstance(tag,dict):reporter.error("PC014","governance_policies.tag_policy missing",REGISTRY_PATH)
    else:
        for k in TAG_POLICY_KEYS:
            p=by_id.get(f"tag.{k}"); ref=f"registry:governance_policies.tag_policy.{k}"
            if p is None or ref not in p.get("source_refs",[]):reporter.error("PC014",f"tag_policy key not covered: {k}",REGISTRY_PATH)
    for s in CORE_SKILLS:
        p=by_id.get(f"core.{s}")
        if p is None or f"skill:{s}" not in p.get("source_refs",[]):reporter.error("PC009",f"core ownership/handoff coverage missing: {s}",REGISTRY_PATH)
    for pid,src in {"wbs.governance":"rule:wbs-governance","wbs.planner":"skill:wbs-planner","wbs.reviewer":"skill:wbs-reviewer"}.items():
        p=by_id.get(pid)
        if p is None or src not in p.get("source_refs",[]):reporter.error("PC010",f"WBS coverage missing: {pid}",REGISTRY_PATH)


def _wiring(root:Path,data:dict[str,Any],reporter:Reporter)->None:
    gov=_gov_checks(data)
    if gov!=[*BASE_GOVERNANCE_CHECKS,CHECKER_CMD]:reporter.error("PC011","governance profile must preserve base order and append coverage checker exactly once",REGISTRY_PATH)
    for p in data.get("validation_profiles",[]):
        if isinstance(p,dict) and p.get("id")!="governance" and CHECKER_CMD in p.get("required_checks",[]):reporter.error("PC011",f"coverage checker leaked into non-governance profile: {p.get('id')}",REGISTRY_PATH)
    try:smoke=(root/SMOKE_PATH).read_text(encoding="utf-8")
    except (OSError,UnicodeError):smoke=""
    req=(f"id: {SMOKE_STEP_ID}",f"run: {CHECKER_CMD}","POLICY_COVERAGE: ${{ steps.policy_coverage.outcome }}",'"policy_coverage=$POLICY_COVERAGE"')
    missing=[x for x in req if x not in smoke]
    if missing:reporter.error("PC012",f"AI governance smoke coverage wiring incomplete: {', '.join(missing)}",SMOKE_PATH)


def check(root:Path)->Reporter:
    reporter=Reporter(); root=Path(root).resolve(); data=_load(root,reporter)
    if data is None:return reporter
    cov=data.get("enforcement_coverage")
    if not isinstance(cov,dict) or cov.get("version")!=1 or not isinstance(cov.get("policies"),list):reporter.error("PC001","enforcement_coverage version=1/policies[] required",REGISTRY_PATH);return reporter
    raw=cov["policies"]; policies=[x for x in raw if isinstance(x,dict)]
    if len(raw)!=len(policies):reporter.error("PC001","all coverage policies must be objects",REGISTRY_PATH)
    by_id=_matrix(data,policies,reporter)
    for p in policies:_policy(root,data,p,reporter)
    _group_guards(data,by_id,reporter); _wiring(root,data,reporter); return reporter


def main(argv:list[str]|None=None)->int:
    ap=argparse.ArgumentParser(description="Check V2.1 Policy-as-Code enforcement coverage")
    ap.add_argument("--root",type=Path,default=SCRIPT_DIR.parent.parent); args=ap.parse_args(argv)
    r=check(args.root); r.emit(); return r.exit_code()

if __name__=="__main__":raise SystemExit(main())
