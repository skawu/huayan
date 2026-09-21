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

import sys as _sys

# I5（#2745 门禁分治 E）：只读检查器不得生成 __pycache__ 字节码（否则自我触发 R031）。
_sys.dont_write_bytecode = True

import argparse
import hashlib
import json
import re
import sys
from datetime import datetime, timezone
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

# Base snapshot for the five Skill bodies.  Deliberately rebaselined for the
# F28 #2812 contract migration (strict Git Flow edges, canonical merge method,
# terminal branch classification, release tag gate, no disposable-worktree
# semantics): those bodies legitimately carry the migrated contract, so the
# frozen baseline tracks them; every other file under .agents and AGENTS.md must
# still be byte identical.  The invariant is now "no unrelated expansion" - the
# total may not grow beyond this F28 baseline (never "must be shorter than a
# multi-year-old snapshot").
BASE_BYTES: dict[str, int] = {
    "branch-lifecycle": 11946,
    "git-commit": 5717,
    "pr": 6310,
    "code-review": 13573,
    "owner-gate": 4558,
}
BASE_HASH: dict[str, str] = {
    "branch-lifecycle": "6b64eb6bffee350a5ccdf3842117c8c7fed9d1e3dd249f02cd64549561cedf4a",
    "git-commit": "f7711eeaed899d4c94932b3c9e1cdc35cb18a8eb52e6005e050c137a0f73b7e3",
    "pr": "c97f7015690db6cb5c2e5f2cd3a5798d0659fb4b3e29926318f0d14680caaa6b",
    "code-review": "1464295c5a10d22f0e53552cf52d0714b07ebe38b6cc4399fae4a4c29188fd8f",
    "owner-gate": "0e0b75e5b3b3c7f3389e9da998894b3a8e3bc87728de21ce24493ae1a8b45490",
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
# Rebaselined again for F28 #2812: the governance instruction scope gained the
# exact branch-lifecycle workflow path (scope.governance-assets.selectors.paths),
# which is part of this structure projection.  Mechanical, scope-migration-only.
BASE_STRUCT_HASH = "155e9d4757170bc70dc857046719a4b5adf1c67c9e3ca5480fd5745b575d2f52"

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
#
# F28 (#2812) CONTRACT MIGRATION (mechanical rebaseline, deliberate): the pre-F28
# flat taxonomy (``default_base`` / ``branch_pattern`` / ``branch_types`` /
# ``default_merge_method=squash``) can no longer express two long-lived truth
# branches, branch classes, legal edges or the canonical merge method.  The
# rebaseline below covers exactly that migration: commit types are now SEPARATE
# from branch classes, development/release truth branches are explicit, edges and
# the canonical ``merge`` method are machine facts, and ordinary direct writes to
# the two long-lived branches are prohibited as one contract.  No unrelated
# frozen fact was relaxed.
GIT_POLICY_FIELD_ORDER: tuple[str, ...] = (
    "development_truth_branch", "release_truth_branch", "commit_types",
    "branch_classes", "branch_patterns", "branch_edges",
    "canonical_merge_method", "forbidden_merge_methods",
    "one_issue_one_active_branch", "one_issue_one_open_pr", "draft_pr_required",
    "delete_source_branch_after_merge", "direct_long_lived_write_allowed",
    "routine_force_push_allowed", "published_branch_history_rewrite_allowed",
    "existing_branches_grandfathered",
)
GIT_POLICY_EXPECTED: dict[str, Any] = {
    "development_truth_branch": "develop",
    "release_truth_branch": "main",
    "commit_types": ["feat", "fix", "docs", "test", "build", "chore", "refactor",
                     "design", "governance"],
    "branch_classes": ["feature", "release", "hotfix"],
    "branch_patterns": {
        "feature": r"^feature/[1-9][0-9]*-[a-z0-9]+(?:-[a-z0-9]+)*$",
        "hotfix": r"^hotfix/[1-9][0-9]*-[a-z0-9]+(?:-[a-z0-9]+)*$",
        "release_product": r"^release/[0-9]+\.[0-9]+\.[0-9]+\.[0-9]+$",
        "release_ads": r"^release/ads-v[0-9]+\.[0-9]+$",
    },
    "branch_edges": {
        "feature": {"source_truth": "develop", "base": "develop",
                    "target": "develop", "merge_method": "merge"},
        "release": {"source_truth": "develop", "base": "develop",
                    "target": "main", "merge_method": "merge"},
        "hotfix": {"source_truth": "main", "base": "main", "target": "main",
                   "merge_method": "merge", "sync_to": "develop"},
        "main_sync": {"source": "main", "base": "main", "target": "develop",
                      "merge_method": "merge"},
    },
    "canonical_merge_method": "merge",
    "forbidden_merge_methods": ["squash", "rebase"],
    "one_issue_one_active_branch": True,
    "one_issue_one_open_pr": True,
    "draft_pr_required": True,
    "delete_source_branch_after_merge": True,
    "direct_long_lived_write_allowed": False,
    "routine_force_push_allowed": False,
    "published_branch_history_rewrite_allowed": False,
    "existing_branches_grandfathered": True,
}

#: F28 (#2812) Tag taxonomy: the single machine tag policy, same Registry.
TAG_POLICY_FIELD_ORDER: tuple[str, ...] = (
    "patterns", "annotated_required", "immutable", "release_truth_branch",
    "fresh_absence_required_before_create", "exact_main_target_required",
    "move_existing_tag_allowed", "delete_existing_tag_allowed",
)
TAG_POLICY_EXPECTED: dict[str, Any] = {
    "patterns": {
        "product": r"^v[0-9]+\.[0-9]+\.[0-9]+\.[0-9]+$",
        "ads": r"^ads-v[0-9]+\.[0-9]+$",
        "milestone": r"^milestone/[a-z0-9][a-z0-9._-]*/[a-z0-9][a-z0-9._-]*$",
    },
    "annotated_required": True,
    "immutable": True,
    "release_truth_branch": "main",
    "fresh_absence_required_before_create": True,
    "exact_main_target_required": True,
    "move_existing_tag_allowed": False,
    "delete_existing_tag_allowed": False,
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
    # F28 (#2812): the tag taxonomy is the SAME single machine policy store.
    tag_policy = registry.policies.get("tag_policy")
    if not isinstance(tag_policy, dict):
        reporter.error("GDB028", "governance_policies.tag_policy must be an object",
                       ".agents/registry.json")
        return
    tag_keys = list(tag_policy)
    if tag_keys != list(TAG_POLICY_FIELD_ORDER):
        reporter.error(
            "GDB029",
            f"tag_policy field order must be {list(TAG_POLICY_FIELD_ORDER)}: got {tag_keys}",
            ".agents/registry.json",
        )
    for field, expected in TAG_POLICY_EXPECTED.items():
        actual = tag_policy.get(field)
        if actual != expected:
            reporter.error(
                "GDB030", f"tag_policy.{field} must equal {expected!r}: got {actual!r}",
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
    if total > BASE_TOTAL:
        reporter.error(
            "GDB031",
            f"five-Skill total {total} exceeds the F28 baseline {BASE_TOTAL}: "
            "unrelated expansion is not allowed",
            ".agents/skills/",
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
    #: F28 (#2812) post-activation topology facts.
    branch_class: str = ""        # feature | release | hotfix | main_sync
    base: str = ""
    target: str = ""
    merge_method: str = ""
    new_work: bool = False        # created for NEW work after activation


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
class AuthorityDisposition:
    """One canonical Authority record for the candidate head (F28 exact head)."""

    role: str = ""
    state: str = ""              # REVIEW_PASS | ENGINEERING_HOLD | ACCEPTED ...
    head: str = ""
    positive: bool = False
    recorded_at: str = ""


@dataclass(frozen=True)
class MergeRequest:
    method: str = "merge"
    expected_head: str | None = None
    current_head: str = ""
    authorized_by: OwnerRecord | None = None
    authorization_record: OwnerRecord | None = None
    #: F28 (#2812): the required roles come from the Work/Issue contract, never
    #: from a hardcoded project role list.
    required_authority_roles: tuple[str, ...] = ()
    dispositions: tuple[AuthorityDisposition, ...] = ()
    acceptance_required: bool = False
    acceptance: AuthorityDisposition | None = None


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
    tag_policy: dict[str, Any] = field(default_factory=lambda: dict(TAG_POLICY_EXPECTED))
    force_override: OwnerRecord | None = None
    now_iso: str | None = None
    #: F28 (#2812) strict Git Flow / tag policy facts.  The stage-aware
    #: completion decision is deliberately NOT modelled here: its ONE semantic
    #: owner is the production Owner adapter (enforced statically by
    #: ``evaluate_completion_truth_owner``), so no second completion state
    #: machine can drift from production.
    mergeable: bool = False
    direct_long_lived_write: bool = False
    owner_blocker: bool = False
    dependency_blocker: bool = False
    scope_blocker: bool = False
    release_commit: str = ""
    tag_action: str = ""          # create | move | delete
    tag_claimed: bool = False     # an exact tag identity is asserted
    tag_name: str = ""
    tag_ref: str = ""
    tag_object_sha: str = ""
    tag_object_type: str = ""     # tag (annotated) | commit (lightweight)
    tag_target_commit: str = ""
    tag_absent: bool = False
    tags: tuple[str, ...] = ()


def _branch_allowed(branch: str, policy: dict[str, Any]) -> bool:
    """F28: NEW work must match a declared branch class pattern.

    Commit types never authorise branch prefixes, and the flat pre-F28 prefixes
    are only recognisable as explicitly grandfathered legacy carriers.
    """
    patterns = policy.get("branch_patterns") or {}
    for pattern in patterns.values():
        if pattern and re.match(str(pattern), str(branch)):
            return True
    return False


def evaluate_branch_name(state: DeliveryState) -> Decision:
    for b in state.branches:
        if _branch_allowed(b.name, state.git_policy):
            continue
        if (b.is_legacy and b.grandfathered
                and state.git_policy.get("existing_branches_grandfathered")):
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
    if req.expected_head is None or not req.expected_head:
        return Decision(False, "GDB317", "merge expected head missing")
    if req.expected_head != req.current_head:
        return Decision(False, "GDB318", f"expected head {req.expected_head} != current {req.current_head}")
    auth = evaluate_owner_record(req.authorization_record, state)
    if not auth.ok:
        return auth
    return Decision(True, "", "merge authorization valid")


# --------------------------------------------------------------------------- #
# F28 (#2812): strict Git Flow edges, exact-head merge eligibility, tag policy
# and the ONE stage-aware completion truth selector.
# --------------------------------------------------------------------------- #


def _edge_class_for(fact: BranchFact, policy: dict[str, Any]) -> str:
    if fact.branch_class:
        return str(fact.branch_class)
    patterns = policy.get("branch_patterns") or {}
    for name, pattern in patterns.items():
        if pattern and re.match(str(pattern), str(fact.name)):
            return "release" if str(name).startswith("release") else str(name)
    return ""


def evaluate_branch_edge(state: DeliveryState) -> Decision:
    """Post-activation class/base/target/merge-method legality (fail closed).

    Grandfathering waives the legacy branch NAME only.  A grandfathered legacy
    carrier must still declare exactly one modern semantic class
    (``feature`` / ``release`` / ``hotfix`` / ``main_sync``) and is then
    validated against that class's base / target / merge-method edge exactly
    like new work, so no legacy carrier can keep a pre-F28 topology.

    F28 (#2812): ``base`` / ``target`` / ``merge_method`` are REQUIRED machine
    facts, never inferred from the branch name and never defaulted to the rule
    value.  A missing (or blank) fact fails closed with GDB382 before the
    exact-match comparisons run, so an omitted fact can never silently skip
    topology validation.
    """
    policy = state.git_policy or {}
    edges = policy.get("branch_edges") or {}
    for fact in state.branches:
        cls = _edge_class_for(fact, policy)
        if fact.is_legacy:
            if not (fact.grandfathered
                    and policy.get("existing_branches_grandfathered")):
                return Decision(
                    False, "GDB341",
                    f"legacy branch {fact.name} requires explicit grandfathering")
            if fact.new_work:
                return Decision(
                    False, "GDB342",
                    f"grandfathering never authorises new work: {fact.name}")
            if not cls or cls not in edges:
                return Decision(
                    False, "GDB381",
                    f"grandfathered legacy carrier {fact.name} must declare one "
                    "modern semantic branch class (feature|release|hotfix|"
                    "main_sync): grandfathering waives the NAME only")
        rule = edges.get(cls) if cls else None
        if rule is None:
            return Decision(False, "GDB340",
                            f"illegal branch class/name: {fact.name}")
        # F28 (#2812): required topology facts must be explicit. A blank field is
        # a missing fact - never a silent skip and never a default from the rule.
        for field_name in ("base", "target", "merge_method"):
            if not str(getattr(fact, field_name) or "").strip():
                return Decision(
                    False, "GDB382",
                    f"missing required topology fact: {field_name} "
                    f"(branch {fact.name} must declare it explicitly)")
        if fact.base != rule.get("base"):
            return Decision(False, "GDB343",
                            f"{cls} base must be {rule.get('base')!r}: got {fact.base!r}")
        if fact.target != rule.get("target"):
            return Decision(False, "GDB344",
                            f"{cls} target must be {rule.get('target')!r}: got {fact.target!r}")
        if fact.merge_method != rule.get("merge_method"):
            return Decision(False, "GDB345",
                            f"{cls} merge method must be {rule.get('merge_method')!r}")
    return Decision(True, "", "branch edges legal")


def evaluate_long_lived_write(state: DeliveryState) -> Decision:
    policy = state.git_policy or {}
    if state.direct_long_lived_write and not policy.get("direct_long_lived_write_allowed"):
        return Decision(False, "GDB346",
                        "ordinary direct write to a long-lived truth branch is prohibited")
    return Decision(True, "", "no ordinary long-lived direct write")


def evaluate_merge_method(state: DeliveryState) -> Decision:
    req = state.merge
    if req is None:
        return Decision(True, "", "no merge requested")
    policy = state.git_policy or {}
    canonical = str(policy.get("canonical_merge_method") or "")
    forbidden = tuple(str(m) for m in (policy.get("forbidden_merge_methods") or ()))
    if not canonical:
        return Decision(False, "GDB347", "canonical merge method missing from policy")
    method = str(req.method or "")
    if method != canonical or method in forbidden:
        return Decision(False, "GDB348",
                        f"merge method {method!r} is not the canonical {canonical!r}")
    return Decision(True, "", f"merge method {method!r} is canonical")


def _tag_name_allowed(name: str, tag_policy: dict[str, Any]) -> bool:
    patterns = tag_policy.get("patterns") or {}
    return any(re.match(str(p), str(name)) for p in patterns.values() if p)


def _disposition_instant(record: AuthorityDisposition) -> datetime:
    """The canonical timezone-aware instant of one Authority record.

    ``Z`` and explicit ``+HH:MM`` / ``-HH:MM`` offsets are both supported and
    normalised to the same absolute instant, so ordering is by real chronology
    and never by string comparison.  A naive or malformed value fails closed.
    """
    raw = str(record.recorded_at or "").strip()
    text = f"{raw[:-1]}+00:00" if raw[-1:] in ("Z", "z") else raw
    try:
        parsed = datetime.fromisoformat(text)
    except ValueError as exc:
        raise ValueError(f"malformed recorded_at {raw!r}") from exc
    if parsed.tzinfo is None:
        raise ValueError(f"recorded_at is not timezone aware: {raw!r}")
    return parsed.astimezone(timezone.utc)


def latest_dispositions(
        required: tuple[str, ...],
        dispositions: tuple[AuthorityDisposition, ...]
) -> tuple[dict[str, AuthorityDisposition], tuple[str, str] | None]:
    """Deterministic per-role recency over real aware instants (fail closed).

    The caller's input order is NEVER chronology: each required role is ordered
    independently by its own absolute instant (``Z`` and explicit offsets are
    normalised), so reversing the input tuple cannot change the survivor.  A
    malformed / naive timestamp fails closed, and equal-INSTANT records that
    disagree about (state, positive, head) are an ambiguity that fails closed -
    equal instants with identical identity are duplicate-equivalent.
    """
    grouped: dict[str, list[AuthorityDisposition]] = {}
    for record in dispositions or ():
        role = str(record.role)
        if role in required:
            grouped.setdefault(role, []).append(record)
    latest: dict[str, AuthorityDisposition] = {}
    for role, records in grouped.items():
        try:
            instants = [_disposition_instant(r) for r in records]
        except ValueError as exc:
            return {}, ("GDB374",
                        f"{role} Authority disposition timestamp is unusable: "
                        f"{exc}")
        newest = max(instants)
        contenders = [r for r, instant in zip(records, instants)
                      if instant == newest]
        identities = {(r.state, r.positive, r.head) for r in contenders}
        if len(identities) > 1:
            return {}, ("GDB375",
                        f"{role} has equal-instant conflicting dispositions: "
                        "recency ambiguous (fail closed)")
        latest[role] = contenders[0]
    return latest, None


def delivery_source_facts(state: DeliveryState) -> list[BranchFact]:
    """The current canonical delivery source facts for a real merge request.

    Grandfathering waives a legacy branch NAME only, so every fact counts here:
    zero or multiple current facts can never prove one exact delivery source.
    """
    return [fact for fact in state.branches if str(fact.name or "").strip()]


def evaluate_merge_eligibility(state: DeliveryState) -> Decision:
    """F28 (#2812) - the ONE self-sufficient semantic merge gate (fail closed).

    ``github mergeable=true`` NEVER equals ``merge_eligible=true``, and no caller
    may be required to run another evaluator first: this gate composes
    repository mergeability (conflict / divergence / non-fast-forward),
    one-issue activity, branch topology, long-lived direct write, merge method
    and merge authorization itself, then requires exactly one current delivery
    branch fact, a non-Draft PR, the exact live head and the exact-head
    Authority / Acceptance / validation / review records.

    Recency is deterministic ordering on real timezone-aware instants (never the
    caller's list order); malformed or equal-instant-conflicting records fail
    closed.
    """
    req = state.merge
    if req is None:
        return Decision(True, "", "no merge requested")
    for compose in (evaluate_mergeability, evaluate_one_issue_activity,
                    evaluate_branch_edge, evaluate_long_lived_write,
                    evaluate_merge_method, evaluate_merge_authorization):
        produced = compose(state)
        for decision in (produced if isinstance(produced, list) else [produced]):
            if not decision.ok:
                return decision
    facts = delivery_source_facts(state)
    if len(facts) != 1:
        return Decision(
            False, "GDB379",
            "merge requires exactly one current canonical delivery source "
            f"branch fact: found {len(facts)}")
    if state.pr_is_draft:
        return Decision(
            False, "GDB380",
            "a Draft PR may exist without full validation, but a Draft PR is "
            "never merge eligible")
    if not state.mergeable:
        return Decision(False, "GDB349",
                        "GitHub mergeable=false: semantic eligibility not proven")
    required = tuple(str(r) for r in (req.required_authority_roles or ()))
    if not required:
        return Decision(False, "GDB350", "required_authority_roles must not be empty")
    latest, failure = latest_dispositions(required, req.dispositions)
    if failure:
        return Decision(False, failure[0], failure[1])
    for role in required:
        record = latest.get(role)
        if record is None:
            return Decision(False, "GDB351",
                            f"missing required Authority disposition for {role}")
        if record.head != state.current_head:
            return Decision(False, "GDB352",
                            f"{role} disposition binds {record.head}, not the live head")
        if not record.positive:
            return Decision(False, "GDB353",
                            f"{role} latest disposition is {record.state!r}: fail closed")
    if req.acceptance_required:
        accept = req.acceptance
        if accept is None:
            return Decision(False, "GDB354", "required Acceptance record is missing")
        if accept.head != state.current_head:
            return Decision(False, "GDB355", "Acceptance is not bound to the live head")
        if not accept.positive:
            return Decision(False, "GDB356",
                            f"Acceptance state {accept.state!r} is not positive")
    if req.expected_head != state.current_head:
        return Decision(False, "GDB318", "expected head != live head")
    if not state.validation.valid or state.validation.head != state.current_head:
        return Decision(False, "GDB357", "validation does not bind the live head")
    if not state.review.valid or state.review.blocking_findings:
        return Decision(False, "GDB358", "review is stale or has blocking findings")
    if state.review.head != state.current_head:
        return Decision(False, "GDB358",
                        "review record does not bind the exact live head")
    if state.owner_blocker or state.dependency_blocker or state.scope_blocker:
        return Decision(False, "GDB359",
                        "unresolved owner/dependency/scope blocker present")
    return Decision(True, "", "merge eligible on the exact live head")


def evaluate_tag_policy(state: DeliveryState) -> Decision:
    tag_policy = state.tag_policy or dict(TAG_POLICY_EXPECTED)
    if state.tag_action == "move" and not tag_policy.get("move_existing_tag_allowed"):
        return Decision(False, "GDB360", "moving an existing tag is prohibited")
    if state.tag_action == "delete" and not tag_policy.get("delete_existing_tag_allowed"):
        return Decision(False, "GDB361", "deleting an existing immutable tag is prohibited")
    for name in state.tags:
        if not _tag_name_allowed(str(name), tag_policy):
            return Decision(False, "GDB362", f"malformed tag name: {name}")
    if (state.tag_action == "create"
            and tag_policy.get("fresh_absence_required_before_create")
            and not state.tag_absent):
        return Decision(False, "GDB365",
                        "fresh tag absence must be proven before create")
    if state.tag_object_type == "commit" and tag_policy.get("annotated_required"):
        return Decision(False, "GDB363",
                        "lightweight tag cannot satisfy the release contract")
    if state.tag_object_type == "tag":
        if state.tag_target_commit != state.release_commit:
            return Decision(False, "GDB364",
                            "annotated tag does not resolve to the release commit")
    return Decision(True, "", "tag policy satisfied")


def evaluate_tag_identity(state: DeliveryState) -> Decision:
    """F28 (#2812) §14: a claimed tag identity must be bound to exact facts.

    A RELEASED projection can never be satisfied by ``tags=()`` or by a tag
    object type without a concrete name/ref/object-sha/target binding; the
    authoritative RELEASED decision itself lives in the production Owner
    selector (``native_v2_owner``), which requires the same identity.
    """
    if not state.tag_claimed:
        return Decision(True, "", "no tag identity claimed")
    missing = [label for label, value in (
        ("tag_name", state.tag_name),
        ("tag_ref", state.tag_ref),
        ("tag_object_sha", state.tag_object_sha),
        ("tag_target_commit", state.tag_target_commit),
    ) if not str(value or "").strip()]
    if missing:
        return Decision(False, "GDB376",
                        f"tag identity is incomplete: missing {missing}")
    if state.tag_ref != f"refs/tags/{state.tag_name}":
        return Decision(False, "GDB377",
                        "tag ref does not bind the claimed tag name")
    if state.tag_object_type == "commit":
        return Decision(False, "GDB363",
                        "lightweight tag cannot satisfy the release contract")
    if state.tag_object_type != "tag":
        return Decision(False, "GDB378",
                        "tag object type must be annotated (tag)")
    if str(state.tag_target_commit).lower() != str(state.release_commit).lower():
        return Decision(False, "GDB364",
                        "annotated tag does not resolve to the release commit")
    return Decision(True, "", "tag identity is exact, annotated and on target")


# --------------------------------------------------------------------------- #
# F28 (#2812): the stage-aware completion selector has exactly ONE semantic
# owner: the production Owner adapter.  This checker must never maintain a
# second completion / branch state machine, so it only asserts that single-owner
# invariant mechanically over the governance source tree.
# --------------------------------------------------------------------------- #

COMPLETION_SELECTOR_OWNER = "tools/ai-governance/native_v2_owner.py"
COMPLETION_SELECTOR_NAME = "evaluate_completion_truth"
STAGE_AWARE_SELECTOR_COUNT = 1
_SELECTOR_DEF_RE = re.compile(
    rf"^def {COMPLETION_SELECTOR_NAME}\(", re.MULTILINE)
_SELECTOR_SCAN_ROOT = "tools/ai-governance"
_SELECTOR_SCAN_SKIP = ("tools/ai-governance/tests/",)


def completion_selector_sources(root: Path) -> list[str]:
    """Repository-relative modules defining a completion truth selector."""
    base = root / _SELECTOR_SCAN_ROOT
    if not base.is_dir():
        return []
    hits: list[str] = []
    for path in sorted(base.rglob("*.py")):
        rel = path.relative_to(root).as_posix()
        if rel.startswith(_SELECTOR_SCAN_SKIP):
            continue
        try:
            text = path.read_text(encoding="utf-8")
        except OSError:
            continue
        if _SELECTOR_DEF_RE.search(text):
            hits.append(rel)
    return hits


def evaluate_completion_truth_owner(root: Path) -> Decision:
    """STAGE_AWARE_SELECTOR_COUNT=1: no second completion state machine."""
    hits = completion_selector_sources(root)
    if hits != [COMPLETION_SELECTOR_OWNER]:
        return Decision(
            False, "GDB372",
            "stage-aware completion selector ownership must be exactly "
            f"['{COMPLETION_SELECTOR_OWNER}']: found {hits}")
    return Decision(
        True, "GDB373",
        f"stage-aware completion selector owned by {COMPLETION_SELECTOR_OWNER}")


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
    decisions.append(evaluate_branch_edge(state))
    decisions.append(evaluate_long_lived_write(state))
    decisions.append(evaluate_merge_method(state))
    decisions.append(evaluate_merge_eligibility(state))
    decisions.append(evaluate_tag_policy(state))
    decisions.append(evaluate_tag_identity(state))
    decisions.extend(evaluate_post_merge(state))
    return decisions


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
