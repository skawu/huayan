#!/usr/bin/env python3
"""AT-08 Skill lifecycle convergence checker (Issue #1309).

Validates the evidence-backed convergence of non-active Skill lifecycle:
``needs-review`` must be zero, redirected/manual-only/restricted must be kept
unless evidence supports otherwise, and the lifecycle machine facts must stay
stable. It also guards that no new Skill ID appears and that the frozen
Registry structure / Core Skill contract / eight Routes / profiles / scopes /
rules / governance-check list do not drift from the AT-08 base.

It is read-only and tool-neutral: it never writes, never compiles bytecode (run
with ``python -B``), never emits tool-private targets, and only reads canonical
files through the shared resolver APIs.

Frozen matrix (Issue #1309 ``# Machine Gate``):
  1.  Registry Skill ``needs-review`` count is 0;
  2.  Skill ``status`` uses only the existing enum
      (active / restricted / manual-only / redirected / retired);
  3.  lifecycle structure of active/restricted/manual-only/redirected/retired is
      structurally legal;
  4.  redirected has a legal ``replaced_by`` whose replacement exists and is not
      redirected/retired/needs-review;
  5.  retired Skills are not referenced by any Route required /
      conditional_skills / phase_skills;
  6.  restricted / manual-only Skills are not loaded by any Route default
      phase_skills;
  7.  no new Skill ID appears (FROZEN_SKILLS identity is frozen);
  8.  Core Skill (AT-07A/07B) ID / status / ownership / produces / handoff
      contract do not drift;
  9.  the eight Routes / phases / profiles / scopes / rules / adapters do not
      drift from the AT-08 base fingerprint;
  10. governance profile originally contains exactly one instance of this
      checker and no existing check was deleted / replaced / reordered;
  11. CLI is deterministic and byte-identical across two runs; the checker
      writes nothing and creates no bytecode;
  12. malformed lifecycle / bad redirect / retired still referenced /
      needs-review resurrection each raise a stable error code.

Run:
  python -B tools/ai-governance/check_agent_skill_lifecycle.py
"""
from __future__ import annotations

import sys as _sys

# I5（#2745 门禁分治 E）：只读检查器不得生成 __pycache__ 字节码（否则自我触发 R031）。
_sys.dont_write_bytecode = True

import argparse
import hashlib
import json
import sys
from pathlib import Path
from typing import Any

SCRIPT_DIR = Path(__file__).resolve().parent
if str(SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR))

from agent_governance.diagnostics import Reporter
from agent_governance.registry import (
    Registry,
    RegistryError,
    validate_registry,
)
from agent_governance import markdown as _md

# ---------------------------------------------------------------------------
# Frozen contract (Issue #1309 evidence-backed decisions).
#
# ``industry-suite`` and ``spec-aligner`` were converged from ``needs-review``
# to ``manual-only``: each retains a distinct capability but has no stable
# Route/Phase consumer and lacks >=3 repeated real-task usage evidence, so they
# must not be promoted to ``active``. All other non-active Skills keep their
# current lifecycle because evidence is insufficient to retire or redirect them.
# ---------------------------------------------------------------------------
VALID_STATUSES = ("active", "restricted", "manual-only", "redirected", "retired")

# Frozen Skill identity/lifecycle snapshot: id -> (path, status, category, risk,
# owner_gate, replaced_by). Exact base after AT-08 convergence.
FROZEN_SKILLS: dict[str, tuple[Any, ...]] = {
    "atomic-task-gate": (".agents/skills/atomic-task-gate/SKILL.md", "active", "core", "high", False, None),
    "audit": (".agents/skills/audit/SKILL.md", "manual-only", "governance", "high", False, None),
    "branch-cleanup": (".agents/skills/branch-cleanup/SKILL.md", "restricted", "governance", "high", False, None),
    "branch-lifecycle": (".agents/skills/branch-lifecycle/SKILL.md", "active", "core", "high", False, None),
    "ci-workflow-review": (".agents/skills/ci-workflow-review/SKILL.md", "redirected", "compatibility", "low", False, "code-review"),
    "code-review": (".agents/skills/code-review/SKILL.md", "active", "core", "high", False, None),
    "coding": (".agents/skills/coding/SKILL.md", "active", "core", "high", False, None),
    "context-pruning": (".agents/skills/context-pruning/SKILL.md", "manual-only", "utility", "medium", False, None),
    "debug-radar": (".agents/skills/debug-radar/SKILL.md", "manual-only", "engineering", "medium", False, None),
    "docs-migration": (".agents/skills/docs-migration/SKILL.md", "restricted", "governance", "high", False, None),
    "docs-whisperer": (".agents/skills/docs-whisperer/SKILL.md", "active", "engineering", "medium", False, None),
    "git-commit": (".agents/skills/git-commit/SKILL.md", "active", "engineering", "high", False, None),
    "huayan-ui-ux": (".agents/skills/huayan-ui-ux/SKILL.md", "active", "engineering", "medium", False, None),
    "industry-suite": (".agents/skills/industry-suite/SKILL.md", "manual-only", "engineering", "medium", False, None),
    "issue-gardener": (".agents/skills/issue-gardener/SKILL.md", "manual-only", "governance", "medium", False, None),
    "issue-splitter": (".agents/skills/issue-splitter/SKILL.md", "redirected", "compatibility", "low", False, "planning"),
    "issue-triage": (".agents/skills/issue-triage/SKILL.md", "redirected", "compatibility", "low", False, "atomic-task-gate"),
    "local-validation": (".agents/skills/local-validation/SKILL.md", "redirected", "compatibility", "low", False, "validation"),
    "owner-gate": (".agents/skills/owner-gate/SKILL.md", "active", "core", "high", False, None),
    "planning": (".agents/skills/planning/SKILL.md", "active", "core", "medium", False, None),
    "pr": (".agents/skills/pr/SKILL.md", "active", "core", "high", False, None),
    "pr-narrator": (".agents/skills/pr-narrator/SKILL.md", "manual-only", "utility", "low", False, None),
    "pr-review": (".agents/skills/pr-review/SKILL.md", "redirected", "compatibility", "low", False, "code-review"),
    "qt-cmake-qml-debug": (".agents/skills/qt-cmake-qml-debug/SKILL.md", "active", "engineering", "high", False, None),
    "release-executor": (".agents/skills/release-executor/SKILL.md", "restricted", "release", "critical", True, None),
    "repo-cartographer": (".agents/skills/repo-cartographer/SKILL.md", "manual-only", "utility", "low", False, None),
    "retrospective-bot": (".agents/skills/retrospective-bot/SKILL.md", "manual-only", "utility", "low", False, None),
    "screen-recording": (".agents/skills/screen-recording/SKILL.md", "manual-only", "evidence", "medium", False, None),
    "screenshot-capture": (".agents/skills/screenshot-capture/SKILL.md", "manual-only", "evidence", "medium", False, None),
    "security-buddy": (".agents/skills/security-buddy/SKILL.md", "redirected", "compatibility", "low", False, "code-review"),
    "spec-aligner": (".agents/skills/spec-aligner/SKILL.md", "manual-only", "governance", "high", False, None),
    "ui-ux-pro-max": (".agents/skills/ui-ux-pro-max/SKILL.md", "redirected", "compatibility", "low", False, "huayan-ui-ux"),
    "validation": (".agents/skills/validation/SKILL.md", "active", "core", "high", False, None),
    # WBS Pack (#1466/#1467/#1468) rebaseline：已生效 active Skill，作为新 baseline 纳入冻结。
    "wbs-planner": (".agents/skills/wbs-planner/SKILL.md", "active", "governance", "high", False, None),
    "wbs-reviewer": (".agents/skills/wbs-reviewer/SKILL.md", "active", "governance", "high", False, None),
}

# AT-07A Core + AT-07B delivery Skills whose status must stay frozen (identity).
FROZEN_ACTIVE_SKILLS = (
    "atomic-task-gate", "planning", "coding", "validation",
    "branch-lifecycle", "git-commit", "pr", "code-review", "owner-gate",
)

# R2: AT-07A/07B Core/delivery Skill 只读冻结 contract（front matter 机器事实）。
# 仅校验 ownership / produces / handoff_to 三项；不读正文语义。
FROZEN_CORE_CONTRACTS: dict[str, dict[str, str]] = {
    "atomic-task-gate": {"ownership": "execution-eligibility", "produces": "gate-record", "handoff_to": "planning|branch-lifecycle|owner-gate"},
    "planning": {"ownership": "task-decomposition", "produces": "decomposition-plan", "handoff_to": "atomic-task-gate"},
    "coding": {"ownership": "scoped-implementation", "produces": "change-set-handoff", "handoff_to": "validation"},
    "validation": {"ownership": "final-verification", "produces": "validation-evidence", "handoff_to": "coding|code-review|pr|owner-gate"},
    "branch-lifecycle": {"ownership": "branch-state-lifecycle", "produces": "branch-state", "handoff_to": "coding|git-commit|pr|branch-cleanup|owner-gate"},
    "git-commit": {"ownership": "commit-formation", "produces": "commit-record", "handoff_to": "pr|coding|owner-gate"},
    "pr": {"ownership": "pr-delivery-lifecycle", "produces": "pr-record", "handoff_to": "code-review|owner-gate|branch-lifecycle|branch-cleanup"},
    "code-review": {"ownership": "pr-review-findings", "produces": "review-record", "handoff_to": "coding|validation|pr|owner-gate"},
    "owner-gate": {"ownership": "owner-decision-recording", "produces": "owner-gate-record", "handoff_to": "atomic-task-gate|branch-lifecycle|coding|validation|pr|release-executor"},
}

# Frozen Registry structure projection hash (matrix 9): schema, status_values,
# phase_enum, full Skill lifecycles, all Rule fields, full instruction-scope
# objects, all Route structure, and Profile id/canonical_source/required_checks.
# governance required_checks is normalized only for the AT-09B coverage checker;
# exact governance list/order remains independently fail-closed in matrix 10.
# F28 #2812 mechanical rebaseline: scope.governance-assets.selectors.paths gained
# exactly .github/workflows/ai-branch-lifecycle.yml; no other frozen Registry
# structure is relaxed (lifecycle/redirect/route/profile/scope projections and
# every other expected fact are unchanged).
BASE_STRUCT_HASH = "de9dbbd0cabb6f309860859e5dc0ac5f7b3fbcc5530d49996f92792ff4f2bfdb"

# Base governance required_checks (before this task adds the lifecycle checker),
# original order. The governance Profile must equal this list plus exactly one
# instance of this checker and must not delete / replace / reorder any entry.
BASE_GOVERNANCE_CHECKS: tuple[str, ...] = (
    "python tools/ai-governance/check_agent_root_contract.py",
    "python tools/ai-governance/check_agent_adapter_render.py",
    'python -m unittest discover -s tools/ai-governance/tests -p "test_*.py"',
    "python -B tools/ai-governance/check_core_skill_boundaries.py",
    "python -B tools/ai-governance/check_git_delivery_boundaries.py",
    "python tools/ai-governance/check_text_encoding.py",
    "python tools/ai-governance/check_agent_assets.py --strict",
    "python tools/ai-governance/check_agent_instruction_scopes.py",
    "python tools/ai-governance/check_agent_context.py",
    "python tools/ai-governance/check_agent_projection.py",
    "python -B tools/ai-governance/check_agent_phase_loading.py",
    "python tools/ai-governance/check_agent_references.py",
    "python tools/ai-governance/check_agent_skill_format.py",
    "python tools/ai-governance/check_agent_routes.py",
    "python tools/ai-governance/check_agent_command_freshness.py",
    "python tools/ai-governance/check_agent_tool_neutrality.py",
    "python tools/ai-governance/check_agent_memory.py",
    "python tools/ai-governance/check_pr_writeback.py --template",
    "python -B tools/ai-governance/check_agent_collaboration.py",
    "python -B tools/ai-governance/check_policy_enforcement_coverage.py",
)
CHECKER_CMD = "python -B tools/ai-governance/check_agent_skill_lifecycle.py"
COVERAGE_CHECKER_CMD = "python -B tools/ai-governance/check_policy_enforcement_coverage.py"


def _sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def _governance_checks(data: dict) -> list[str]:
    for p in data.get("validation_profiles", []):
        if isinstance(p, dict) and p.get("id") == "governance":
            return [c for c in p.get("required_checks", []) if isinstance(c, str)]
    return []


def _struct_fingerprint(data: dict) -> str:
    snap: dict[str, Any] = {}
    snap["schema"] = data.get("schema_version")
    snap["status_values"] = data.get("status_values")
    snap["phase_enum"] = data.get("phase_enum")
    snap["skills"] = {
        s["id"]: {k: s.get(k) for k in ("path", "status", "category", "risk", "owner_gate", "replaced_by")}
        for s in data.get("skills", []) if isinstance(s, dict)
    }
    snap["rules"] = {
        r["id"]: {k: r.get(k) for k in ("path", "status", "owner", "risk", "conflicts_with")}
        for r in data.get("rules", []) if isinstance(r, dict)
    }
    snap["scopes"] = {
        s.get("id"): {
            "description": s.get("description"),
            "enforcement": s.get("enforcement"),
            "selectors": s.get("selectors"),
            "rules": s.get("rules"),
        }
        for s in data.get("instruction_scopes", []) if isinstance(s, dict)
    }
    snap["routes"] = {
        r["id"]: {k: r.get(k) for k in (
            "rules", "skills", "conditional_skills", "conditional_rules", "phase_skills",
            "semantic_sources", "machine_sources", "validation_profile", "stop_conditions",
        )}
        for r in data.get("task_routes", []) if isinstance(r, dict)
    }
    snap["profiles"] = {
        p["id"]: {
            "canonical_source": p.get("canonical_source"),
            "required_checks": (
                [c for c in p.get("required_checks", []) if c != COVERAGE_CHECKER_CMD]
                if p.get("id") == "governance" else p.get("required_checks")
            ),
        }
        for p in data.get("validation_profiles", [])
        if isinstance(p, dict)
    }
    # R1: 完整 adapters 机器结构必须冻结（Machine Gate 9）。冻结完整 adapter
    # object（id 作 key，其余全部字段原样进入投影，不裁剪字段）。
    snap["adapters"] = {
        a["id"]: {k: v for k, v in a.items() if k != "id"}
        for a in data.get("adapters", []) if isinstance(a, dict)
    }
    return _sha256(json.dumps(snap, ensure_ascii=False, separators=(",", ":")).encode("utf-8"))


# ---------------------------------------------------------------------------
# Matrix checkers.
# ---------------------------------------------------------------------------
def _matrix1_2_no_needs_review_and_enum(root: Path, reporter: Reporter,
                                        skills: dict[str, dict[str, Any]]) -> None:
    for skill_id, entry in skills.items():
        status = entry.get("status")
        if status not in VALID_STATUSES:
            reporter.error("SLC002", f"{skill_id} illegal lifecycle status: {status!r}", ".agents/registry.json")
        if status == "needs-review":
            reporter.error("SLC001", f"needs-review must be zero: {skill_id} is needs-review", ".agents/registry.json")


def _matrix3_7_frozen_identity(root: Path, reporter: Reporter,
                               skills: dict[str, dict[str, Any]]) -> None:
    current_ids = set(skills)
    frozen_ids = set(FROZEN_SKILLS)
    for new_id in current_ids - frozen_ids:
        reporter.error("SLC003", f"new Skill ID not in frozen set: {new_id}", ".agents/registry.json")
    for skill_id in frozen_ids - current_ids:
        reporter.error("SLC003", f"frozen Skill missing from Registry: {skill_id}", ".agents/registry.json")
    for skill_id, (path, status, category, risk, owner_gate, replaced_by) in FROZEN_SKILLS.items():
        entry = skills.get(skill_id)
        if entry is None:
            continue
        if entry.get("path") != path:
            reporter.error("SLC004", f"{skill_id}.path drifted", ".agents/registry.json")
        if entry.get("status") != status:
            reporter.error("SLC004", f"{skill_id}.status drifted (must be {status})", ".agents/registry.json")
        if entry.get("category") != category:
            reporter.error("SLC004", f"{skill_id}.category drifted", ".agents/registry.json")
        if entry.get("risk") != risk:
            reporter.error("SLC004", f"{skill_id}.risk drifted", ".agents/registry.json")
        if entry.get("owner_gate") != owner_gate:
            reporter.error("SLC004", f"{skill_id}.owner_gate drifted", ".agents/registry.json")
        if entry.get("replaced_by") != replaced_by:
            reporter.error("SLC004", f"{skill_id}.replaced_by drifted", ".agents/registry.json")


def _matrix8_core_active_frozen(root: Path, reporter: Reporter,
                                skills: dict[str, dict[str, Any]]) -> None:
    for skill_id in FROZEN_ACTIVE_SKILLS:
        entry = skills.get(skill_id)
        if entry is None:
            reporter.error("SLC005", f"Core/delivery Skill missing: {skill_id}", ".agents/registry.json")
            continue
        if entry.get("status") != "active":
            reporter.error("SLC005", f"Core/delivery Skill must stay active: {skill_id}", ".agents/registry.json")


def _matrix8b_core_contract_frozen(root: Path, reporter: Reporter) -> None:
    """R2: AT-07A/07B Core/delivery Skill 的 ownership/produces/handoff_to 只读冻结。

    仅读取各自 SKILL.md 的 YAML front matter 三项 contract，与 FROZEN_CORE_CONTRACTS
    比对；不触及正文语义。任何漂移报 SLC015。
    """
    for skill_id, frozen in FROZEN_CORE_CONTRACTS.items():
        skill_md = root / ".agents" / "skills" / skill_id / "SKILL.md"
        if not skill_md.exists():
            reporter.error("SLC015", f"Core/delivery Skill 正文缺失: {skill_id}", str(skill_md))
            continue
        meta = _md.parse_metadata(skill_md.read_text(encoding="utf-8"))
        for field in ("ownership", "produces", "handoff_to"):
            actual = (meta.values.get(field) or "").strip()
            expected = frozen.get(field, "")
            if actual != expected:
                reporter.error(
                    "SLC015",
                    f"{skill_id}.{field} contract drifted (frozen={expected!r}, got={actual!r})",
                    str(skill_md),
                )


def _matrix4_redirects_legal(root: Path, reporter: Reporter,
                             skills: dict[str, dict[str, Any]]) -> None:
    for skill_id, entry in skills.items():
        if entry.get("status") != "redirected":
            continue
        replaced_by = entry.get("replaced_by")
        if not replaced_by:
            reporter.error("SLC006", f"redirect {skill_id} missing replaced_by", ".agents/registry.json")
            continue
        target = skills.get(replaced_by)
        if target is None:
            reporter.error("SLC007", f"redirect {skill_id} replacement missing: {replaced_by}", ".agents/registry.json")
            continue
        target_status = target.get("status")
        if target_status in ("redirected", "retired", "needs-review"):
            reporter.error(
                "SLC008", f"redirect {skill_id} replacement {replaced_by} has illegal status {target_status}",
                ".agents/registry.json",
            )


def _matrix5_retired_not_referenced(root: Path, reporter: Reporter, data: dict) -> None:
    skills = {s["id"]: s for s in data.get("skills", []) if isinstance(s, dict)}
    retired = {sid for sid, s in skills.items() if s.get("status") == "retired"}
    if not retired:
        return
    for route in data.get("task_routes", []):
        if not isinstance(route, dict):
            continue
        # R3: 明确遍历三类引用 —— route.skills / conditional_skills[].id /
        # phase_skills 各 phase 的 value 列表（phase_skills 是 dict，不再按 list 误遍历）。
        referenced: set[str] = set()
        for sid in route.get("skills", []) or []:
            if isinstance(sid, str):
                referenced.add(sid)
            elif isinstance(sid, dict):
                referenced.add(sid.get("id", ""))
        for cond in route.get("conditional_skills", []) or []:
            if isinstance(cond, dict):
                referenced.add(cond.get("id", ""))
        phase_skills = route.get("phase_skills", {})
        if isinstance(phase_skills, dict):
            for _phase, sids in phase_skills.items():
                for sid in sids or []:
                    if isinstance(sid, str):
                        referenced.add(sid)
                    elif isinstance(sid, dict):
                        referenced.add(sid.get("id", ""))
        for rid in retired & referenced:
            reporter.error(
                "SLC009", f"retired Skill {rid} referenced by route {route.get('id')}", ".agents/registry.json",
            )


# R4: restricted 默认 phase 加载唯一精确例外（AT-06 已冻结）。
# 仅 (route_id, phase, skill_id) == ("release.delivery", "deliver", "release-executor")
# 允许；manual-only 始终禁止；其它 restricted / 其它 route / 其它 phase 均 fail-closed。
RESTRICTED_DEFAULT_EXCEPTION = ("release.delivery", "deliver", "release-executor")

def _matrix6_restricted_manual_not_default_loaded(root: Path, reporter: Reporter, data: dict) -> None:
    skills = {s["id"]: s for s in data.get("skills", []) if isinstance(s, dict)}
    for route in data.get("task_routes", []):
        if not isinstance(route, dict):
            continue
        phase_skills = route.get("phase_skills", {})
        if not isinstance(phase_skills, dict):
            continue
        route_id = route.get("id")
        for phase, sids in phase_skills.items():
            if not isinstance(sids, list):
                continue
            for sid in sids:
                if isinstance(sid, dict):
                    sid = sid.get("id")
                if not isinstance(sid, str):
                    continue
                entry = skills.get(sid)
                if entry is None:
                    continue
                status = entry.get("status")
                if status == "manual-only":
                    # manual-only 无 Owner-gate 保护，绝不得经 route 默认 phase_skills 加载。
                    reporter.error(
                        "SLC010",
                        f"{sid} (manual-only) must not be in default phase_skills of "
                        f"route {route_id} phase {phase}",
                        ".agents/registry.json",
                    )
                elif status == "restricted":
                    # R4: 仅精确例外允许；其它任何 restricted/route/phase 越界均 fail-closed。
                    if (route_id, phase, sid) != RESTRICTED_DEFAULT_EXCEPTION:
                        reporter.error(
                            "SLC010",
                            f"{sid} (restricted) not allowed in default phase_skills of "
                            f"route {route_id} phase {phase} (only {RESTRICTED_DEFAULT_EXCEPTION} allowed)",
                            ".agents/registry.json",
                        )


def _matrix9_structure_frozen(root: Path, reporter: Reporter, data: dict) -> None:
    fingerprint = _struct_fingerprint(data)
    if fingerprint != BASE_STRUCT_HASH:
        reporter.error(
            "SLC011",
            f"Registry structure projection drifted from base {BASE_STRUCT_HASH[:12]}...: got {fingerprint[:12]}...",
            ".agents/registry.json",
        )


def _matrix10_governance_checks(root: Path, reporter: Reporter, data: dict) -> None:
    gov = _governance_checks(data)
    non_checker = [c for c in gov if "check_agent_skill_lifecycle.py" not in c]
    checker_count = sum(1 for c in gov if "check_agent_skill_lifecycle.py" in c)
    if checker_count != 1:
        reporter.error(
            "SLC012", f"governance must contain this checker exactly once (found {checker_count})",
            ".agents/registry.json",
        )
    if list(non_checker) != list(BASE_GOVERNANCE_CHECKS):
        reporter.error(
            "SLC013",
            "governance checks must equal base original list in order with only this checker "
            f"added: got {len(non_checker)} non-checker entries (base {len(BASE_GOVERNANCE_CHECKS)})",
            ".agents/registry.json",
        )
    for profile in data.get("validation_profiles", []):
        if isinstance(profile, dict) and profile.get("id") != "governance":
            checks = profile.get("required_checks", [])
            if isinstance(checks, list) and CHECKER_CMD in checks:
                reporter.error(
                    "SLC014", f"non-governance profile must not contain this checker: {profile.get('id')}",
                    ".agents/registry.json",
                )


def check(root: Path) -> Reporter:
    reporter = Reporter()
    try:
        registry = Registry.load(root)
        for item in validate_registry(registry):
            if item.severity == "ERROR":
                reporter.error("SLC000", f"registry v4 validation: {item.code} {item.message}", ".agents/registry.json")
    except RegistryError as exc:
        reporter.error("SLC000", str(exc), ".agents/registry.json")
        return reporter
    data = registry.data
    skills = {s["id"]: s for s in data.get("skills", []) if isinstance(s, dict)}
    _matrix1_2_no_needs_review_and_enum(root, reporter, skills)
    _matrix3_7_frozen_identity(root, reporter, skills)
    _matrix8_core_active_frozen(root, reporter, skills)
    _matrix8b_core_contract_frozen(root, reporter)
    _matrix4_redirects_legal(root, reporter, skills)
    _matrix5_retired_not_referenced(root, reporter, data)
    _matrix6_restricted_manual_not_default_loaded(root, reporter, data)
    _matrix9_structure_frozen(root, reporter, data)
    _matrix10_governance_checks(root, reporter, data)
    return reporter


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Check Skill lifecycle convergence (Issue #1309)")
    parser.add_argument("--repo-root", type=Path, default=Path.cwd())
    args = parser.parse_args(argv)
    reporter = check(args.repo_root.resolve())
    reporter.emit()
    return reporter.exit_code()


if __name__ == "__main__":
    raise SystemExit(main())