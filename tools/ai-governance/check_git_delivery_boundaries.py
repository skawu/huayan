#!/usr/bin/env python3
"""AT-07B Git delivery boundaries checker (Issue #1307).

Validates the frozen contract that converges ``branch-lifecycle``, ``git-commit``,
``pr``, ``code-review`` and ``owner-gate`` into single-owner delivery
responsibilities with explicit consumes/produces/handoff boundaries, plus the
frozen ``git_policy`` in the Registry and the AT-06 eight-scenario
Context -> Projection -> Adapter closure.

It is read-only and tool-neutral: it never writes, never compiles bytecode (run
with ``python -B``), never emits tool-private targets, and only reads canonical
files through the shared resolver APIs.

Frozen matrix (Issue #1307 ``# Checker冻结矩阵``):
  1.  the five Skills exist, are ``active`` and their paths are unchanged;
  2.  ``contract_version/ownership/consumes/produces/handoff_to`` match exactly;
  3.  ``ownership`` and ``produces`` are unique across the five delivery Skills
      and do not collide with the four AT-07A Core Skills;
  4.  each body contains ``Contract``/``Handoff`` and all active-Skill sections;
  5.  branch-lifecycle only produces ``branch-state`` and claims no commit / PR /
      review / validation / owner decision / merge in its normative body;
  6.  git-commit only produces ``commit-record`` and claims no branch create/sync,
      push, PR create/Ready, Validation PASS, Review, Merge, Issue close in its
      normative body;
  7.  pr only produces ``pr-record`` and claims no Validation/Review generation or
      Owner-approval in its normative body; Ready only under frozen evidence and
      merge only under explicit authorization + expected head;
  8.  code-review only produces ``review-record``, is read-only, freezes base/head,
      and a head change invalidates the review;
  9.  owner-gate only produces ``owner-gate-record``, uses only the frozen six
      states, never upgrades pending itself, and uses no PASS-like conclusion;
  10. handoff edges are exact, no unknown Skill, no self-loop;
  11. the three redirect entries (pr-review / ci-workflow-review / security-buddy)
      map correctly to code-review, stay redirect-only, and branch-cleanup stays
      ``restricted``;
  12. ``git_policy`` field order, values, branch_types and branch_pattern are
      frozen exactly; the governance Profile may ONLY gain this checker command;
  13. AT-07A contracts and the eight Routes / phases / profiles / scopes / rules /
      stop_conditions do not drift from the AT-06/07A base fingerprint;
  14. governance profile uniquely contains this checker, other profiles do not;
  15. AT-06 eight scenarios run Context -> Projection -> Adapter: none blocked,
      route-declared / phase-required / deferred / selected IDs and default /
      effective body counts match the AT-06/07A frozen results, payload ID sets
      match, and Adapter receipt hash/bytes match the Projection metadata;
  16. the five-Skill total bytes is below the base, per-file base/head/hash/delta
      is reported;
  17. CLI is deterministic; two runs produce byte-identical stdout/stderr; the
      checker writes nothing and creates no bytecode (tests snapshot the full
      tree as sorted relative-path -> sha256 before/after and assert equality);
  18. malformed metadata, ownership overstep, illegal handoff, illegal branch
      name, duplicate PR, direct-main write, force-push, stale review, forged
      owner approval, and receipt/profile drift each raise stable error codes.

Run:
  python -B tools/ai-governance/check_git_delivery_boundaries.py
"""
from __future__ import annotations

import argparse
import dataclasses
import hashlib
import json
import os
import re
import sys
from pathlib import Path
from typing import Any

SCRIPT_DIR = Path(__file__).resolve().parent
if str(SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR))

from agent_governance.adapter_render import (
    AdapterError,
    render_agent_adapter,
)
from agent_governance.context import resolve_agent_context
from agent_governance.diagnostics import Reporter
from agent_governance.markdown import has_heading, parse_metadata, section_text
from agent_governance.projection import resolve_agent_projection
from agent_governance.registry import (
    Registry,
    RegistryError,
    validate_registry,
)
from agent_governance.repository import read_text, resolve_repo_path

# AT-07A eight-scenario frozen results and scenarios are SHARED with the
# AT-06/07A checker so the two cannot drift (matrix 15).
from check_core_skill_boundaries import BASE_FROZEN as CSB_BASE_FROZEN
from check_core_skill_boundaries import SCENARIOS as CSB_SCENARIOS


class ContractError(Exception):
    """Raised when a governance contract fact is malformed or violates a hard gate."""

# ---------------------------------------------------------------------------
# Frozen contract (Issue #1307 ``# Machine-readable Skill Contract v1``).
# ---------------------------------------------------------------------------
DELIVERY_SKILLS = ("branch-lifecycle", "git-commit", "pr", "code-review", "owner-gate")

# AT-07A Core Skills' produces (matrix 3 collision check only).
CORE_PRODUCES = {"atomic-task-gate": "gate-record", "planning": "decomposition-plan",
                 "coding": "change-set-handoff", "validation": "validation-evidence"}

SKILL_CONTRACT: dict[str, dict[str, Any]] = {
    "branch-lifecycle": {
        "contract_version": "1",
        "ownership": "branch-state-lifecycle",
        "consumes": ("gate-record", "git-policy", "repository-state", "pr-state"),
        "produces": "branch-state",
        "handoff_to": ("coding", "git-commit", "pr", "branch-cleanup", "owner-gate"),
    },
    "git-commit": {
        "contract_version": "1",
        "ownership": "commit-formation",
        "consumes": ("change-set-handoff", "branch-state", "validation-evidence", "git-policy"),
        "produces": "commit-record",
        "handoff_to": ("pr", "coding", "owner-gate"),
    },
    "pr": {
        "contract_version": "1",
        "ownership": "pr-delivery-lifecycle",
        "consumes": ("commit-record", "validation-evidence", "review-record",
                     "owner-gate-record", "git-policy"),
        "produces": "pr-record",
        "handoff_to": ("code-review", "owner-gate", "branch-lifecycle", "branch-cleanup"),
    },
    "code-review": {
        "contract_version": "1",
        "ownership": "pr-review-findings",
        "consumes": ("pr-record", "linked-issue", "full-diff", "validation-evidence",
                     "active-rules"),
        "produces": "review-record",
        "handoff_to": ("coding", "validation", "pr", "owner-gate"),
    },
    "owner-gate": {
        "contract_version": "1",
        "ownership": "owner-decision-recording",
        "consumes": ("decision-request", "owner-authority", "risk-facts", "task-state"),
        "produces": "owner-gate-record",
        "handoff_to": ("atomic-task-gate", "branch-lifecycle", "coding", "validation",
                       "pr", "release-executor"),
    },
}

# Redirect compatibility entries (Issue # `` Redirect兼容冻结``), order-frozen.
REDIRECT_MAP: dict[str, str] = {
    "pr-review": "code-review",
    "ci-workflow-review": "code-review",
    "security-buddy": "code-review",
}

# Active-Skill sections that must be present in each delivery Skill body.
ACTIVE_SECTIONS = (
    "Purpose",
    "When to use",
    "Inputs",
    "Outputs",
    "Steps",
    "Validation",
    "GitHub write-back",
    "Forbidden",
    "Stop conditions",
)
# Normative sections scanned for ownership / fixed-command regressions.
NORMATIVE_SECTIONS = (
    "Purpose", "When to use", "Inputs", "Outputs", "Steps", "Validation",
    "GitHub write-back", "Contract", "Handoff",
)

# Base snapshot at ``origin/main@5764ab42`` (before this task). BASE_HASH is used
# for real base/head evidence: the five Skill bodies legitimately change; every
# other file under .agents and AGENTS.md must be byte-identical.
BASE_BYTES: dict[str, int] = {
    "branch-lifecycle": 7156,
    "git-commit": 6790,
    "pr": 2967,
    "code-review": 7300,
    "owner-gate": 2908,
}
BASE_HASH: dict[str, str] = {
    "branch-lifecycle": "2d9d1834b5b593d38a94bcfa92c9f3945438bc6812018a1acdb3805ac303ee66",
    "git-commit": "83ceb96b1408b4bb217cdd85ce56028f49404716bcbd8cedad43365d4453489a",
    "pr": "9b82fb8f0649ec3f62322c1621d31f89670199d984596e1d6e1e59055bf3f057",
    "code-review": "96437ecbb00fdc0af367590064c7bb639ade9a044bc693d8239ea589433f08c7",
    "owner-gate": "d764033e0c65e9f3d13ff5d586dca0dece186519f744f695fed9e9f0a6e9567c",
}
BASE_TOTAL = sum(BASE_BYTES.values())

# Frozen Registry structure projection hash (matrix 13): schema, status_values,
# phase_enum, all Skill lifecycles, all Rule fields, full instruction-scope
# objects, all Route structure, all non-governance Profile
# id/canonical_source/required_checks. governance_policies (incl. git_policy) is
# intentionally NOT part of this fingerprint; the governance Profile may only
# gain this checker command exactly once in original order.
# Frozen Registry structure projection hash (matrix 13). Rebaselined for
# #1309: current origin/main + AT-08 lifecycle checker (mechanical rebaseline only).
BASE_STRUCT_HASH = "1857bd70da556637e594d307077894af5c398d08a3794ae36d4693cab0aa99e6"

# Base governance required_checks (excluding this checker itself; GDB333 compares
# the registry's governance checks after removing this command). Rebaselined for
# #1309 to current origin/main + AT-08 lifecycle checker (mechanical rebaseline
# only); the lifecycle checker is now a permanent member of the governance
# profile. Any governance change must equal this list with exactly one insertion
# of the git-delivery boundary checker and must not delete / replace / reorder any
# existing check.
BASE_GOVERNANCE_CHECKS: tuple[str, ...] = (
    "python tools/ai-governance/check_agent_root_contract.py",
    "python tools/ai-governance/check_agent_adapter_render.py",
    'python -m unittest discover -s tools/ai-governance/tests -p "test_*.py"',
    "python -B tools/ai-governance/check_core_skill_boundaries.py",
    "python -B tools/ai-governance/check_agent_skill_lifecycle.py",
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
# Frozen git_policy (matrix 12), field order frozen.
GIT_POLICY_FIELD_ORDER: tuple[str, ...] = (
    "default_base", "branch_pattern", "branch_types", "one_issue_one_active_branch",
    "one_issue_one_open_pr", "draft_pr_required", "default_merge_method",
    "delete_source_branch_after_merge", "direct_main_write_allowed",
    "routine_force_push_allowed", "published_branch_history_rewrite_allowed",
    "existing_branches_grandfathered",
)
GIT_POLICY_EXPECTED: dict[str, Any] = {
    "default_base": "main",
    "branch_pattern": r"^(feat|fix|docs|test|build|chore|refactor|design|governance)/[1-9][0-9]*-[a-z0-9]+(?:-[a-z0-9]+)*$",
    "branch_types": ["feat", "fix", "docs", "test", "build", "chore", "refactor",
                     "design", "governance"],
    "one_issue_one_active_branch": True,
    "one_issue_one_open_pr": True,
    "draft_pr_required": True,
    "default_merge_method": "squash",
    "delete_source_branch_after_merge": True,
    "direct_main_write_allowed": False,
    "routine_force_push_allowed": False,
    "published_branch_history_rewrite_allowed": False,
    "existing_branches_grandfathered": True,
}

CONTRACT_FIELDS = ("contract_version", "ownership", "consumes", "produces", "handoff_to")

# ---------------------------------------------------------------------------
# Affirmative ownership-claim detection (mirrors AT-07A R2 semantics).
# ---------------------------------------------------------------------------
_NEGATION_RE = re.compile(
    r"(不|不得|不能|不会|不直接|禁止|无|绝不|从未|未|不可|不应|无需|不允许|无权|不得负责|不拥有)", re.IGNORECASE
)
_CLAIM_VERB_RE = re.compile(
    r"(负责|执行|完成|输出|声明|判定|进行|担任|批准|提交|合并|创建|编写|实施|拥有|主张)", re.IGNORECASE
)

OVERSIGHT_CLAIMS: dict[str, tuple[tuple[str, str], ...]] = {
    "branch-lifecycle": (
        (r"形成.{0,4}Commit|执行.{0,4}Commit|提交.{0,4}代码|进行.{0,4}Commit", "GDB040"),
        (r"创建.{0,4}PR|更新.{0,4}PR|提交.{0,4}PR", "GDB041"),
        (r"进行.{0,4}Review|执行.{0,4}Review|担任.{0,4}Review", "GDB042"),
        (r"执行.{0,4}Validation|输出.{0,4}Validation|生成.{0,4}Validation", "GDB043"),
        (r"批准.{0,4}Owner|担任.{0,4}Owner|输出.{0,4}Owner.{0,4}决定", "GDB044"),
        (r"执行.{0,4}合并|进行.{0,4}合并|完成.{0,4}合并|授权.{0,4}合并", "GDB045"),
    ),
    "git-commit": (
        (r"创建.{0,4}分支|同步.{0,4}分支|push.{0,4}分支|推送.{0,4}分支", "GDB050"),
        (r"push.{0,4}到.{0,4}main|推送.{0,4}main|推送到.{0,4}main", "GDB051"),
        (r"创建.{0,4}PR|提交.{0,4}PR.{0,2}到|输出.{0,4}PR.{0,2}Ready|修改.{0,4}Ready", "GDB052"),
        (r"Validation.{0,3}PASS|声明.{0,4}Validation|执行.{0,4}Validation", "GDB053"),
        (r"进行.{0,4}Review|执行.{0,4}Review|担任.{0,4}Review", "GDB054"),
        (r"执行.{0,4}Merge|执行.{0,4}合并|进行.{0,4}合并|完成.{0,4}合并", "GDB055"),
        (r"关闭.{0,4}Issue", "GDB056"),
        (r"删除.{0,4}源分支", "GDB057"),
    ),
    "pr": (
        (r"执行.{0,4}Validation|生成.{0,4}Validation|输出.{0,4}Validation|Validation.{0,3}PASS", "GDB060"),
        (r"输出.{0,4}Review.{0,4}结论|生成.{0,4}Review|执行.{0,4}Review", "GDB061"),
        (r"自行.{0,4}批准|批准.{0,4}Owner|担任.{0,4}Owner|把.{0,4}pending.{0,4}approved", "GDB062"),
    ),
    "code-review": (
        (r"修改.{0,4}代码|修改.{0,4}测试|实现.{0,4}代码", "GDB070"),
        (r"approve|批准.{0,4}PR|改变.{0,4}Ready|修改.{0,4}Ready", "GDB071"),
        (r"执行.{0,4}merge|执行.{0,4}合并|进行.{0,4}合并|完成.{0,4}合并", "GDB072"),
        (r"关闭.{0,4}Issue|关闭.{0,4}PR", "GDB073"),
    ),
    "owner-gate": (
        (r"把.{0,4}pending.{0,4}approved|将.{0,4}pending.{0,4}approved|自行.{0,4}approved", "GDB080"),
        (r"输出.{0,4}PASS.{0,4}结论|结论.{0,4}PASS|状态.{0,4}PASS", "GDB081"),
    ),
}

# Fixed tokens forbidden in pr's normative sections (matrix 7): pr must not claim
# a self-approval / unverified Ready.
PR_FIXED_READY_RE = re.compile(r"Ready.{0,8}无需|Ready.{0,8}不要求验证|自行.{0,8}Ready")

# Frozen owner-gate six states (matrix 9).
OWNER_GATE_STATES = ("not-required", "pending", "approved", "approved-with-boundary",
                     "blocked", "needs-clarification")

# Redirect files must not retain independent logic sections.
REDIRECT_FORBIDDEN_SECTIONS = ("When to use", "Inputs", "Outputs", "Steps", "Validation", "QA Scenarios")


def _strip_fenced(text: str) -> str:
    return re.sub(r"```[^`]*```", "", text, flags=re.DOTALL)


def _section_ranges(text: str, name: str) -> list[tuple[int, int]]:
    lines = text.splitlines()
    spans: list[tuple[int, int]] = []
    indexes = [
        i for i, ln in enumerate(lines)
        if re.match(r"^#{1,6}\s+" + re.escape(name) + r"\s*$", ln.strip())
    ]
    for i, idx in enumerate(indexes):
        end = indexes[i + 1] if i + 1 < len(indexes) else len(lines)
        spans.append((idx, end))
    return spans


def _normative_text(text: str) -> str:
    text = _strip_fenced(text)
    kept: list[str] = []
    lines = text.splitlines()
    forbidden_spans = _section_ranges(text, "Forbidden")
    for i, ln in enumerate(lines):
        in_forbidden = any(s <= i < e for s, e in forbidden_spans)
        if in_forbidden:
            continue
        if any(s <= i < e for s, e in _section_ranges(text, "Stop conditions")):
            continue
        kept.append(ln)
    return "\n".join(kept)


_TIMING_RE = re.compile(r"(前|时|后|当|若|如果|if|when|期间|阶段)[；;。，,、\s]*$")


def _has_affirmative_claim(haystack: str, claim_re: re.Pattern[str]) -> bool:
    for m in claim_re.finditer(haystack):
        line_start = haystack.rfind("\n", 0, m.start()) + 1
        line_end = haystack.find("\n", m.end())
        if line_end == -1:
            line_end = len(haystack)
        line = haystack[line_start:line_end]
        if _TIMING_RE.search(line.rstrip()):
            continue
        in_line_prefix = line[: m.start() - line_start]
        if _NEGATION_RE.search(in_line_prefix):
            continue
        return True
    return False


def _sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def _to_list(value: str) -> tuple[str, ...]:
    if not value:
        return ()
    return tuple(part.strip() for part in value.split("|") if part.strip())


def _metadata_list(values: dict[str, str], key: str) -> tuple[str, ...]:
    raw = values.get(key, "")
    if "|" in raw:
        return _to_list(raw)
    return (raw.strip(),) if raw.strip() else ()


def _governance_checks(data: dict) -> list[str]:
    for p in data.get("validation_profiles", []):
        if isinstance(p, dict) and p.get("id") == "governance":
            return [c for c in p.get("required_checks", []) if isinstance(c, str)]
    return []


# ---------------------------------------------------------------------------
# Per-matrix checkers.
# ---------------------------------------------------------------------------
def _matrix1_exists_active_path(root: Path, reporter: Reporter) -> dict[str, Path]:
    paths: dict[str, Path] = {}
    registry = Registry.load(root)
    skills = registry.by_id("skills")
    for skill_id in DELIVERY_SKILLS:
        entry = skills.get(skill_id)
        if entry is None:
            reporter.error("GDB001", f"delivery Skill missing from Registry: {skill_id}", ".agents/registry.json")
            continue
        if entry.get("status") != "active":
            reporter.error("GDB002", f"delivery Skill must be active: {skill_id}", ".agents/registry.json")
        path_value = entry.get("path")
        if path_value != f".agents/skills/{skill_id}/SKILL.md":
            reporter.error("GDB003", f"delivery Skill path must be .agents/skills/{skill_id}/SKILL.md", ".agents/registry.json")
        try:
            resolved = resolve_repo_path(root, path_value)
        except ValueError as exc:
            reporter.error("GDB004", str(exc), path_value)
            continue
        if not resolved.is_file():
            reporter.error("GDB005", f"delivery Skill file missing: {skill_id}", path_value)
            continue
        paths[skill_id] = resolved
    return paths


def _matrix2_metadata_matches(paths: dict[str, Path], reporter: Reporter) -> dict[str, dict[str, str]]:
    metadata: dict[str, dict[str, str]] = {}
    for skill_id, path in paths.items():
        text = read_text(path)
        parsed = parse_metadata(text)
        if parsed.style != "yaml":
            reporter.error("GDB020", f"delivery Skill must have YAML front matter: {skill_id}", str(path))
            continue
        values = parsed.values
        expected = SKILL_CONTRACT[skill_id]
        for field in CONTRACT_FIELDS:
            expected_value = expected[field]
            actual = values.get(field)
            if actual is None:
                reporter.error("GDB006", f"{skill_id} missing front matter field: {field}", str(path))
                continue
            if field in ("consumes", "handoff_to"):
                actual_list = _metadata_list(values, field)
                expected_list = tuple(expected_value)
            else:
                actual_list = (actual,)
                expected_list = (expected_value,) if isinstance(expected_value, str) else tuple(expected_value)
            if actual_list != expected_list:
                reporter.error(
                    "GDB007",
                    f"{skill_id} front matter {field} must equal {list(expected_list)}: got {list(actual_list)}",
                    str(path),
                )
        metadata[skill_id] = values
    return metadata


def _matrix3_unique_ownership_produces(paths: dict[str, Path], metadata: dict[str, dict[str, str]], reporter: Reporter) -> None:
    ownership_seen: dict[str, str] = {}
    produces_seen: dict[str, str] = {v: k for k, v in CORE_PRODUCES.items()}
    for skill_id, path in paths.items():
        values = metadata.get(skill_id, {})
        ownership = values.get("ownership")
        produces = values.get("produces")
        if ownership:
            if ownership in ownership_seen:
                reporter.error(
                    "GDB008", f"duplicate ownership '{ownership}' on {skill_id} and {ownership_seen[ownership]}", str(path)
                )
            else:
                ownership_seen[ownership] = skill_id
        if produces:
            if produces in produces_seen:
                reporter.error(
                    "GDB009", f"duplicate produces '{produces}' on {skill_id} and {produces_seen[produces]}", str(path)
                )
            else:
                produces_seen[produces] = skill_id


def _matrix4_sections(paths: dict[str, Path], reporter: Reporter) -> None:
    for skill_id, path in paths.items():
        text = read_text(path)
        for section in ACTIVE_SECTIONS:
            if not has_heading(text, section):
                reporter.error("GDB010", f"{skill_id} missing active section: {section}", str(path))
        for section in ("Contract", "Handoff"):
            if not has_heading(text, section):
                reporter.error("GDB011", f"{skill_id} missing contract section: {section}", str(path))


def _matrix5_9_ownership_edges(paths: dict[str, Path], reporter: Reporter) -> None:
    produce_owned: dict[str, str] = {
        "branch-lifecycle": "branch-state",
        "git-commit": "commit-record",
        "pr": "pr-record",
        "code-review": "review-record",
        "owner-gate": "owner-gate-record",
    }
    for skill_id, path in paths.items():
        text = read_text(path)
        if produce_owned[skill_id] not in text:
            reporter.error(
                "GDB012", f"{skill_id} must own its produce artifact '{produce_owned[skill_id]}'", str(path)
            )
        scan = _normative_text(text)
        for claim_re, code in OVERSIGHT_CLAIMS[skill_id]:
            pat = re.compile(claim_re, re.IGNORECASE)
            if _has_affirmative_claim(scan, pat):
                reporter.error(
                    code,
                    f"{skill_id} normative body re-claims other-Skill responsibility: {claim_re}",
                    str(path),
                )
    # matrix 7: pr must not claim unverified Ready.
    pr_path = paths.get("pr")
    if pr_path is not None:
        scan = _normative_text(read_text(pr_path))
        for match in PR_FIXED_READY_RE.finditer(scan):
            reporter.error("GDB063", f"pr must not claim unverified Ready: {match.group(0)}", str(pr_path))
    # matrix 9: owner-gate must enumerate all six states and use no affirmative
    # PASS-like conclusion (negated mentions of PASS are the correct declaration).
    og_path = paths.get("owner-gate")
    if og_path is not None:
        og_text = read_text(og_path)
        for state in OWNER_GATE_STATES:
            if state not in og_text:
                reporter.error("GDB082", f"owner-gate body must include frozen state: {state}", str(og_path))
        og_scan = _normative_text(og_text)
        pass_claim = re.compile(r"状态.{0,4}PASS|结论.{0,4}PASS|输出.{0,4}PASS|结果.{0,4}PASS", re.IGNORECASE)
        if _has_affirmative_claim(og_scan, pass_claim):
            reporter.error("GDB083", "owner-gate must not use an affirmative PASS-like conclusion", str(og_path))


def _matrix10_handoff_edges(paths: dict[str, Path], reporter: Reporter) -> None:
    known_skills = set(paths) | set(CORE_PRODUCES) | {"release-executor", "branch-cleanup"}
    for skill_id, path in paths.items():
        metadata = parse_metadata(read_text(path))
        handoff = _metadata_list(metadata.values, "handoff_to")
        expected = tuple(SKILL_CONTRACT[skill_id]["handoff_to"])
        if handoff != expected:
            reporter.error(
                "GDB016", f"{skill_id} handoff_to must be {list(expected)}: got {list(handoff)}", str(path)
            )
        for target in handoff:
            if target not in known_skills:
                reporter.error("GDB017", f"{skill_id} handoff to unknown Skill: {target}", str(path))
            if target == skill_id:
                reporter.error("GDB018", f"{skill_id} handoff self-loop: {target}", str(path))


def _matrix11_redirects(root: Path, reporter: Reporter) -> None:
    registry = Registry.load(root)
    skills = registry.by_id("skills")
    for redirect_id, target in REDIRECT_MAP.items():
        entry = skills.get(redirect_id)
        if entry is None:
            reporter.error("GDB019", f"redirect Skill missing: {redirect_id}", ".agents/registry.json")
            continue
        if entry.get("status") != "redirected":
            reporter.error("GDB021", f"redirect Skill must stay redirected: {redirect_id}", ".agents/registry.json")
        if entry.get("replaced_by") != target:
            reporter.error("GDB022", f"redirect replaced_by must be {target}: {redirect_id}", ".agents/registry.json")
        path_value = entry.get("path")
        try:
            resolved = resolve_repo_path(root, path_value)
        except (ValueError, TypeError):
            continue
        if not resolved.is_file():
            continue
        text = read_text(resolved)
        metadata = parse_metadata(text)
        if metadata.style == "yaml":
            own_replaced_by = metadata.values.get("replaced_by")
            if own_replaced_by != target:
                reporter.error(
                    "GDB023",
                    f"redirect file front-matter replaced_by must equal {target}: {redirect_id}",
                    path_value,
                )
        for forbidden in REDIRECT_FORBIDDEN_SECTIONS:
            if has_heading(text, forbidden):
                reporter.error("GDB024", f"redirect Skill must not retain section: {redirect_id}:{forbidden}", path_value)
    # branch-cleanup must stay restricted (matrix 11).
    branch_cleanup = skills.get("branch-cleanup")
    if branch_cleanup is None:
        reporter.error("GDB025", "branch-cleanup Skill missing", ".agents/registry.json")
    elif branch_cleanup.get("status") != "restricted":
        reporter.error("GDB026", "branch-cleanup must stay restricted", ".agents/registry.json")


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
            "required_checks": p.get("required_checks"),
        }
        for p in data.get("validation_profiles", [])
        if isinstance(p, dict) and p.get("id") != "governance"
    }
    return _sha256(json.dumps(snap, ensure_ascii=False, separators=(",", ":")).encode("utf-8"))


def _matrix12_git_policy_frozen(root: Path, reporter: Reporter) -> None:
    registry = Registry.load(root)
    for item in validate_registry(registry):
        if item.severity == "ERROR":
            reporter.error("GDB027", f"registry v4 validation: {item.code} {item.message}", ".agents/registry.json")
    data = registry.data
    # matrix 13: AT-07A structure projection must not drift.
    fingerprint = _struct_fingerprint(data)
    if fingerprint != BASE_STRUCT_HASH:
        reporter.error(
            "GDB033",
            f"Registry structure projection drifted from base {BASE_STRUCT_HASH[:12]}...: got {fingerprint[:12]}...",
            ".agents/registry.json",
        )
    # matrix 12: git_policy field order and values frozen.
    git_policy = registry.policies.get("git_policy")
    if not isinstance(git_policy, dict):
        reporter.error("GDB028", "governance_policies.git_policy must be an object", ".agents/registry.json")
        return
    actual_keys = list(git_policy)
    if actual_keys != list(GIT_POLICY_FIELD_ORDER):
        reporter.error(
            "GDB029",
            f"git_policy field order must be {list(GIT_POLICY_FIELD_ORDER)}: got {actual_keys}",
            ".agents/registry.json",
        )
    for field, expected in GIT_POLICY_EXPECTED.items():
        actual = git_policy.get(field)
        if actual != expected:
            reporter.error(
                "GDB030", f"git_policy.{field} must equal {expected!r}: got {actual!r}",
                ".agents/registry.json",
            )
    # governance may ONLY gain this checker; remaining checks equal base in order.
    gov = _governance_checks(data)
    checker_cmd = "python -B tools/ai-governance/check_git_delivery_boundaries.py"
    non_checker = [c for c in gov if "check_git_delivery_boundaries.py" not in c]
    checker_count = sum(1 for c in gov if "check_git_delivery_boundaries.py" in c)
    if checker_count != 1:
        reporter.error(
            "GDB034", f"governance must gain this checker exactly once (found {checker_count})",
            ".agents/registry.json",
        )
    if list(non_checker) != list(BASE_GOVERNANCE_CHECKS):
        reporter.error(
            "GDB333",
            "governance checks must equal base original list in order with only this "
            f"checker added: got {len(non_checker)} non-checker entries (base {len(BASE_GOVERNANCE_CHECKS)})",
            ".agents/registry.json",
        )


def _matrix14_profile_uniqueness(root: Path, reporter: Reporter) -> None:
    registry = Registry.load(root)
    checker_cmd = "python -B tools/ai-governance/check_git_delivery_boundaries.py"
    governance = None
    for profile in registry.entries("validation_profiles"):
        profile_id = profile.get("id")
        checks = [c for c in profile.get("required_checks", []) if isinstance(c, str)]
        if profile_id == "governance":
            governance = checks
            count = checks.count(checker_cmd)
            if count != 1:
                reporter.error(
                    "GDB035", f"governance profile must contain this checker exactly once (found {count})",
                    ".agents/registry.json",
                )
        elif checker_cmd in checks:
            reporter.error(
                "GDB036", f"non-governance profile must not contain this checker: {profile_id}",
                ".agents/registry.json",
            )
    if governance is None:
        reporter.error("GDB037", "governance profile missing", ".agents/registry.json")


def _matrix15_8_scenarios(root: Path, reporter: Reporter) -> None:
    registry = Registry.load(root)
    for route_id, phase, changed in CSB_SCENARIOS:
        frozen = CSB_BASE_FROZEN[route_id]
        context = resolve_agent_context(
            registry, route_id=route_id, phase=phase, changed_paths=[changed]
        )
        if context.blocked:
            reporter.error(
                "GDB200", f"AT-06 context blocked: route={route_id} phase={phase}: {context.diagnostics}",
                ".agents/registry.json",
            )
            continue
        if sorted(context.route_declared_skills) != frozen["declared"]:
            reporter.error("GDB201", f"{route_id} route-declared skills drifted", ".agents/registry.json")
        if sorted(context.phase_required_skills) != frozen["phase_req"]:
            reporter.error("GDB202", f"{route_id} phase-required skills drifted", ".agents/registry.json")
        if sorted(context.deferred_route_skills) != frozen["deferred"]:
            reporter.error("GDB203", f"{route_id} deferred skills drifted", ".agents/registry.json")
        if sorted(context.selected_conditional_skill_ids) != frozen["selected"]:
            reporter.error("GDB204", f"{route_id} selected conditional skills drifted", ".agents/registry.json")
        if context.default_full_body_count != frozen["default_body"]:
            reporter.error("GDB205", f"{route_id} default body count drifted", ".agents/registry.json")
        if context.effective_full_body_count != frozen["eff_body"]:
            reporter.error("GDB206", f"{route_id} effective body count drifted", ".agents/registry.json")

        projection = resolve_agent_projection(
            registry, route_id=route_id, phase=phase, changed_paths=[changed]
        )
        if projection.blocked:
            reporter.error(
                "GDB200", f"AT-06 projection blocked: route={route_id} phase={phase}: {projection.diagnostics}",
                ".agents/registry.json",
            )
            continue
        if sorted(a.id for a in projection.required_payload_assets) != frozen["payload_ids"]:
            reporter.error("GDB207", f"{route_id} payload asset IDs drifted", ".agents/registry.json")

        try:
            render = render_agent_adapter(
                registry, adapter_id="opencode-huayan-projection", route_id=route_id,
                phase=phase, changed_paths=[changed],
            )
        except (AdapterError, OSError, ValueError, TypeError) as exc:
            reporter.error("GDB208", f"{route_id} adapter render error: {exc}", ".agents/adapters/manifest.json")
            continue
        if render.blocked:
            reporter.error(
                "GDB200", f"AT-06 adapter blocked: route={route_id} phase={phase}: {render.diagnostics}",
                ".agents/adapters/manifest.json",
            )
            continue
        receipt = render.receipt or {}
        expected = {
            "projection_schema_version": projection.projection_schema_version,
            "route": route_id,
            "phase": phase,
            "projection_payload_hash": projection.required_payload_text_hash,
            "projection_payload_unique_bytes": projection.required_payload_unique_bytes,
        }
        receipt_field = {
            "projection_schema_version": "projection_schema_version",
            "route": "route",
            "phase": "phase",
            "projection_payload_hash": "projection_payload_hash",
            "projection_payload_unique_bytes": "projection_payload_unique_bytes",
        }
        for kind, rec_key in receipt_field.items():
            present = rec_key in receipt and receipt[rec_key] is not None
            if not present:
                reporter.error(
                    "GDB209",
                    f"{route_id} adapter receipt missing field: {rec_key} ({kind})",
                    ".agents/adapters/manifest.json",
                )
                continue
            if receipt[rec_key] != expected[kind]:
                reporter.error(
                    "GDB210",
                    f"{route_id} adapter receipt {kind} mismatch: got {receipt[rec_key]!r} "
                    f"expected {expected[kind]!r}",
                    ".agents/adapters/manifest.json",
                )


def _matrix16_bytes_delta(paths: dict[str, Path], reporter: Reporter) -> dict[str, tuple[int, int]]:
    current: dict[str, int] = {}
    deltas: dict[str, tuple[int, int]] = {}
    for skill_id, path in paths.items():
        size = path.stat().st_size
        head_hash = _sha256(path.read_bytes())
        current[skill_id] = size
        deltas[skill_id] = (BASE_BYTES[skill_id], size)
        changed = "changed" if head_hash != BASE_HASH[skill_id] else "unchanged"
        reporter.info(
            "GDB090",
            f"{skill_id} base_hash={BASE_HASH[skill_id][:12]} head_hash={head_hash[:12]} ({changed})",
            f".agents/skills/{skill_id}/SKILL.md",
        )
    total = sum(current.values())
    if total >= BASE_TOTAL:
        reporter.error(
            "GDB031", f"five-Skill total {total} must be below base {BASE_TOTAL}", ".agents/skills/"
        )
    return deltas


# ---------------------------------------------------------------------------
# R2: Pure, fixture-able, zero-network Git delivery state gates (Issue #1307).
#
# These evaluators are fail-closed pure functions over structured facts. They
# never touch GitHub/network/disk, never create a second fact source, and accept
# any injectable fixture. Each decision maps to a unique stable GDB30x code.
# ---------------------------------------------------------------------------
from dataclasses import dataclass, field


@dataclass(frozen=True)
class Decision:
    ok: bool
    code: str
    reason: str


@dataclass(frozen=True)
class BranchFact:
    name: str
    is_legacy: bool = False
    grandfathered: bool = False


@dataclass(frozen=True)
class OwnerRecord:
    state: str = "not-required"
    maker: str = ""
    source: str = ""
    applies_to: str = ""
    expires_at: str | None = None
    boundary: str = ""


@dataclass(frozen=True)
class Evidence:
    head: str = ""
    valid: bool = False
    blocking_findings: bool = True


@dataclass(frozen=True)
class MergeRequest:
    method: str = "squash"
    expected_head: str | None = None
    current_head: str = ""
    authorized_by: OwnerRecord | None = None
    authorization_record: OwnerRecord | None = None


@dataclass(frozen=True)
class PostMergeFact:
    issue_closed: bool = False
    source_branch_exists: bool = False
    merged: bool = False


@dataclass(frozen=True)
class DeliveryState:
    issue_id: str = ""
    branches: list[BranchFact] = field(default_factory=list)
    open_prs: int = 0
    supersedes_clear: bool = False
    old_pr_closed: bool = False
    behind_main: bool = False
    conflict: bool = False
    diverged: bool = False
    non_fast_forward: bool = False
    force: bool = False
    force_with_lease: bool = False
    pr_is_draft: bool = True
    current_head: str = ""
    review: Evidence = field(default_factory=Evidence)
    validation: Evidence = field(default_factory=Evidence)
    merge: MergeRequest | None = None
    post_merge: PostMergeFact | None = None
    git_policy: dict[str, Any] = field(default_factory=lambda: dict(GIT_POLICY_EXPECTED))
    force_override: OwnerRecord | None = None
    now_iso: str | None = None


def _branch_allowed(branch: str, policy: dict[str, Any]) -> bool:
    pattern = policy.get("branch_pattern", "")
    if not pattern:
        return False
    return re.match(pattern, branch) is not None


def evaluate_branch_name(state: DeliveryState) -> Decision:
    for b in state.branches:
        if _branch_allowed(b.name, state.git_policy):
            continue
        if b.is_legacy and state.git_policy.get("existing_branches_grandfathered") and b.grandfathered:
            continue
        return Decision(False, "GDB300", f"illegal branch name: {b.name}")
    return Decision(True, "", "branch names accepted")


def evaluate_one_issue_activity(state: DeliveryState) -> list[Decision]:
    out: list[Decision] = []
    active = [b for b in state.branches if not b.is_legacy]
    superseded = state.supersedes_clear and state.old_pr_closed
    if state.git_policy.get("one_issue_one_active_branch") and len(active) > 1 and not superseded:
        out.append(Decision(False, "GDB302", f"multiple active branches for issue {state.issue_id}"))
    if state.git_policy.get("one_issue_one_open_pr") and state.open_prs > 1:
        out.append(Decision(False, "GDB303", f"multiple open PRs for issue {state.issue_id}"))
    if len(active) > 1 and not superseded:
        out.append(Decision(False, "GDB304", "replacement branch lacks clear supersedes or old PR not closed"))
    if not out:
        out.append(Decision(True, "", "one-issue activity acceptable"))
    return out


def evaluate_mergeability(state: DeliveryState) -> Decision:
    if state.conflict:
        return Decision(False, "GDB305", "merge conflict present")
    if state.diverged:
        return Decision(False, "GDB306", "branch diverged from base")
    if state.non_fast_forward:
        return Decision(False, "GDB307", "non-fast-forward update blocked")
    if state.behind_main:
        return Decision(True, "GDB328", "behind main: informational, not blocking")
    return Decision(True, "", "mergeable")


_FORCE_OP_TOKEN = {
    "force": "force-push",
    "force_with_lease": "force-with-lease",
}


def evaluate_force(state: DeliveryState) -> Decision:
    if not (state.force or state.force_with_lease):
        return Decision(True, "", "no force push")
    op = "force_with_lease" if state.force_with_lease else "force"
    override = state.force_override
    base = evaluate_owner_record(override, state, check_scope=False)
    if not base.ok:
        if override is None:
            code = "GDB308" if op == "force" else "GDB309"
            return Decision(False, code, "force / force-with-lease blocked: no Owner Gate override")
        return base
    if state.issue_id and override.applies_to != state.issue_id:
        return Decision(False, "GDB331", f"force override applies to {override.applies_to}, not current issue {state.issue_id}")
    token = _FORCE_OP_TOKEN[op]
    boundary_norm = override.boundary.lower()
    if token not in boundary_norm:
        return Decision(False, "GDB332", f"force override boundary {override.boundary!r} does not cover {token}")
    return Decision(True, "", f"force allowed under explicit Owner override ({token})")


def _pr_head_or(state: DeliveryState) -> str:
    return state.current_head or state.validation.head or state.review.head


def evaluate_ready_gate(state: DeliveryState) -> Decision:
    if state.pr_is_draft:
        return Decision(True, "", "Draft PR may be created without full validation")
    head = _pr_head_or(state)
    if not state.validation.valid or state.validation.head != head:
        return Decision(False, "GDB313", "validation missing or bound to a different head")
    if not state.review.valid or state.review.blocking_findings:
        return Decision(False, "GDB312", "Ready requires a NO-BLOCKING-FINDINGS review-record")
    if state.validation.head != state.review.head:
        return Decision(False, "GDB314", "validation and review must bind the same current head")
    return Decision(True, "", "Ready gate satisfied")


def _owner_expired(record: OwnerRecord, now_iso: str | None) -> bool:
    if not record.expires_at or not now_iso:
        return False
    return now_iso > record.expires_at


def evaluate_owner_record(record: OwnerRecord | None, state: DeliveryState,
                          check_scope: bool = True) -> Decision:
    """Unified Owner-record validation.

    When ``check_scope=True`` (merge path) the applies-to / boundary mismatch
    surfaces as GDB322. When ``check_scope=False`` (force path) the scope is left
    to the caller so it can emit operation-specific GDB331/GDB332 codes.
    """
    if record is None:
        return Decision(False, "GDB319", "owner-gate-record missing")
    if record.state not in OWNER_GATE_STATES:
        return Decision(False, "GDB319", f"illegal owner state: {record.state}")
    if record.state in ("approved", "approved-with-boundary"):
        if not record.maker.strip():
            return Decision(False, "GDB320", "approved owner record missing decision maker")
        if not record.source.strip():
            return Decision(False, "GDB321", "approved owner record missing GitHub source")
        if not record.applies_to.strip() or not record.boundary.strip():
            return Decision(False, "GDB322", "approved owner record missing applies-to/boundary")
        if _owner_expired(record, state.now_iso):
            return Decision(False, "GDB323", "owner record expired")
        if check_scope and state.issue_id and record.applies_to != state.issue_id:
            return Decision(False, "GDB322", "owner record over boundary (applies_to mismatch)")
        return Decision(True, "", "owner authorization valid")
    if record.state == "pending":
        return Decision(False, "GDB324", "pending owner record cannot authorize")
    if record.state == "blocked":
        return Decision(False, "GDB329", "blocked owner record is legal but does not grant merge authorization")
    if record.state in ("not-required", "needs-clarification"):
        return Decision(False, "GDB330", f"owner state {record.state} does not grant merge authorization")
    return Decision(False, "GDB319", f"illegal owner state: {record.state}")


def evaluate_merge_authorization(state: DeliveryState) -> Decision:
    req = state.merge
    if req is None:
        return Decision(True, "", "no merge requested")
    if req.method != "squash":
        return Decision(False, "GDB315", "merge must be squash")
    if req.expected_head is None or not req.expected_head:
        return Decision(False, "GDB317", "merge expected head missing")
    if req.expected_head != req.current_head:
        return Decision(False, "GDB318", f"expected head {req.expected_head} != current {req.current_head}")
    auth = evaluate_owner_record(req.authorization_record, state)
    if not auth.ok:
        return auth
    return Decision(True, "", "merge authorization valid")


def evaluate_post_merge(state: DeliveryState) -> list[Decision]:
    if state.post_merge is None:
        return [Decision(True, "", "no post-merge facts")]
    out: list[Decision] = []
    if not state.post_merge.merged:
        out.append(Decision(False, "GDB325", "post-merge requires PR merged"))
    if not state.post_merge.issue_closed:
        out.append(Decision(False, "GDB325", "issue not closed after merge"))
    if state.post_merge.source_branch_exists:
        out.append(Decision(False, "GDB326", "source branch still exists: hand off to branch-cleanup"))
    else:
        out.append(Decision(True, "GDB327", "source branch auto-deleted after merge"))
    if any(not d.ok for d in out):
        return out
    return [Decision(True, "", "post-merge acceptable")]


def evaluate_delivery(state: DeliveryState) -> list[Decision]:
    """Run the full fail-closed Git delivery gate chain over injected facts."""
    decisions: list[Decision] = []
    decisions.append(evaluate_branch_name(state))
    decisions.extend(evaluate_one_issue_activity(state))
    decisions.append(evaluate_mergeability(state))
    decisions.append(evaluate_force(state))
    decisions.append(evaluate_ready_gate(state))
    decisions.append(evaluate_merge_authorization(state))
    decisions.extend(evaluate_post_merge(state))
    return decisions


# ---------------------------------------------------------------------------
# Workspace isolation guard (Issue #2272)
#
# PRIMARY_MODE must reuse the current Huayan checkout and must NOT create extra
# disposable worktrees for single-Child delivery tasks. A task is only allowed to
# request an isolated workspace when it carries an explicit, issue-scoped
# isolation reason AND the external cleanup has been registered. The guard is
# fail-closed: any unknown / malformed state is treated as a violation.
# ---------------------------------------------------------------------------
REPO_INTERNAL_DIRS = frozenset({
    ".git",
    ".agents",
    "build",
    "archive",
    "dependence",
    "deploy",
    "cmake",
    "apps",
    "assets",
    "docs",
    "services",
    "src",
    "tools",
    "tests",
    "third_party",
    "vendor",
})


@dataclasses.dataclass(frozen=True)
class WorkspaceFact:
    """Frozen snapshot of the execution workspace used by the isolation guard."""

    current_dir: str
    repo_root: str
    requested_worktree: str | None
    isolation_reason: str | None
    task_status: str | None
    external_cleanup_registered: bool
    os_name: str


def _norm_path(path: str) -> str:
    """Normalize a path for prefix/segment comparison (platform-safe)."""
    if path is None:
        return ""
    p = path.replace("\\", "/")
    # Strip UNC / repeated leading slashes.
    p = re.sub(r"^/+", "/", p)
    p = p.rstrip("/")
    return p


def _is_repo_internal(path: str, repo_root: str) -> bool:
    """True when *path* lives inside the repository tree (internal).

    The repo root itself is NOT considered internal (an operation targeting the
    root is the whole checkout, not a sub-component).
    """
    if not path:
        return False
    norm = _norm_path(path)
    root = _norm_path(repo_root)
    if not root or norm == root:
        return False
    try:
        common = os.path.commonpath([norm, root])
    except ValueError:
        return False
    if _norm_path(common) != root:
        return False
    # Segment membership so a sibling directory named like the repo is rejected.
    rel = norm[len(root):].lstrip("/")
    if not rel:
        return False
    top = rel.split("/")[0]
    return top in REPO_INTERNAL_DIRS


def evaluate_workspace_mode(state: WorkspaceFact) -> Decision:
    """Fail-closed evaluation of the PRIMARY_MODE workspace isolation contract.

    Returns a Decision with one of GDB400..GDB408. Unknown/malformed facts raise
    a ContractError so the caller can treat them as hard violations.
    """
    os_name = (state.os_name or "").strip().lower()
    cur = _norm_path(state.current_dir)
    root = _norm_path(state.repo_root)
    req = _norm_path(state.requested_worktree) if state.requested_worktree else None

    # GDB400: must be inside the repository tree, not an external directory.
    if not cur or not root:
        raise ContractError("GDB400: workspace facts are malformed (empty current_dir/repo_root)")
    if not _is_repo_internal(state.current_dir, state.repo_root):
        return Decision(
            ok=False,
            code="GDB400",
            reason="PRIMARY_MODE requires the task to run inside the Huayan checkout; "
                   "an external working directory is forbidden.",
        )

    # GDB401: explicit isolation reason is mandatory when a worktree is requested.
    if req:
        if not state.isolation_reason or not state.isolation_reason.strip():
            return Decision(
                ok=False,
                code="GDB401",
                reason="PRIMARY_MODE forbids creating an extra worktree without an "
                       "explicit, issue-scoped isolation reason.",
            )
        # GDB402: the requested worktree must also be internal to the repo.
        if not _is_repo_internal(state.requested_worktree, state.repo_root):
            return Decision(
                ok=False,
                code="GDB402",
                reason="Requested worktree must live inside the Huayan checkout; "
                       "an external isolated directory is forbidden.",
            )
        # GDB403: the requested worktree must differ from the current checkout.
        if req == cur:
            return Decision(
                ok=False,
                code="GDB403",
                reason="Requested worktree equals the current checkout; no extra "
                       "isolation is needed (PRIMARY_MODE reuse applies).",
            )
        # GDB404: external cleanup registration is mandatory for any isolation.
        if not state.external_cleanup_registered:
            return Decision(
                ok=False,
                code="GDB404",
                reason="Requested isolation requires a registered external cleanup "
                       "plan before the worktree may be created.",
            )
        # GDB405: a task must be in-progress to justify isolation; completed/closed
        # tasks must not spin up new isolated workspaces.
        status = (state.task_status or "").strip().lower()
        if status in ("completed", "closed", "done"):
            return Decision(
                ok=False,
                code="GDB405",
                reason="Task is already completed/closed; PRIMARY_MODE must not create "
                       "a new isolated workspace at closure time.",
            )
        # GDB406: OS must be a supported primary platform.
        if os_name not in ("windows", "linux", "darwin"):
            return Decision(
                ok=False,
                code="GDB406",
                reason=f"Unsupported OS '{state.os_name}' for PRIMARY_MODE isolation.",
            )
        # GDB407: all gates passed — isolation is explicitly authorized.
        return Decision(
            ok=True,
            code="GDB407",
            reason="Isolated workspace authorized: explicit reason present, internal "
                   "target, external cleanup registered, task in progress.",
        )

    # No worktree requested: PRIMARY_MODE reuse of the checkout is the default.
    return Decision(
        ok=True,
        code="GDB408",
        reason="PRIMARY_MODE: reusing the current Huayan checkout, no extra worktree.",
    )


def _matrix_workspace(root: Path, reporter: Reporter) -> None:
    """Load the injected workspace fact (if any) and evaluate it.

    The frozen matrix is never mutated by this guard; it only appends a
    GDB400..GDB408 level to the reporter for the workspace isolation contract.
    No env injection -> informational GDB408 only.
    """
    raw = os.environ.get("HUAYAN_WORKSPACE_FACT")
    if not raw:
        reporter.info(
            "GDB408",
            "PRIMARY_MODE: no workspace fact injected; reusing current checkout.",
            str(root),
        )
        return
    try:
        data = json.loads(raw)
        state = WorkspaceFact(
            current_dir=str(data.get("current_dir", "")),
            repo_root=str(data.get("repo_root", "")),
            requested_worktree=data.get("requested_worktree"),
            isolation_reason=data.get("isolation_reason"),
            task_status=data.get("task_status"),
            external_cleanup_registered=bool(data.get("external_cleanup_registered", False)),
            os_name=str(data.get("os_name", "")),
        )
    except (ValueError, TypeError) as exc:
        reporter.error("GDB400", f"malformed HUAYAN_WORKSPACE_FACT: {exc}", str(root))
        return
    try:
        decision = evaluate_workspace_mode(state)
    except ContractError as exc:
        reporter.error("GDB400", str(exc), str(root))
        return
    if decision.ok:
        reporter.info(decision.code, decision.reason, str(root))
    else:
        reporter.error(decision.code, decision.reason, str(root))


def check(root: Path) -> Reporter:
    reporter = Reporter()
    try:
        paths = _matrix1_exists_active_path(root, reporter)
        metadata = _matrix2_metadata_matches(paths, reporter)
    except RegistryError as exc:
        reporter.error("GDB000", str(exc), ".agents/registry.json")
        return reporter
    _matrix3_unique_ownership_produces(paths, metadata, reporter)
    _matrix4_sections(paths, reporter)
    _matrix5_9_ownership_edges(paths, reporter)
    _matrix10_handoff_edges(paths, reporter)
    _matrix11_redirects(root, reporter)
    _matrix12_git_policy_frozen(root, reporter)
    _matrix14_profile_uniqueness(root, reporter)
    _matrix15_8_scenarios(root, reporter)
    deltas = _matrix16_bytes_delta(paths, reporter)
    for skill_id, (base, current) in sorted(deltas.items()):
        reporter.info(
            "GDB032", f"{skill_id} base={base} head={current} delta={current - base}",
            f".agents/skills/{skill_id}/SKILL.md",
        )
    _matrix_workspace(root, reporter)
    return reporter


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Check Git delivery Skill contract boundaries (Issue #1307)")
    parser.add_argument("--repo-root", type=Path, default=Path.cwd())
    args = parser.parse_args(argv)
    reporter = check(args.repo_root.resolve())
    reporter.emit()
    return reporter.exit_code()


if __name__ == "__main__":
    raise SystemExit(main())
