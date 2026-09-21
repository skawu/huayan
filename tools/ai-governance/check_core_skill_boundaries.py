#!/usr/bin/env python3
"""AT-07A core Core Skill boundaries checker (Issue #1303, R1..R6).

Validates the frozen contract that converges ``atomic-task-gate``, ``planning``,
``coding`` and ``validation`` into single-owner responsibilities with explicit
consumes/produces/handoff boundaries, plus the frozen Registry structure and the
AT-06 eight-scenario Context -> Projection -> Adapter closure.

It is read-only and tool-neutral: it never writes, never compiles bytecode (run
with ``python -B``), never emits tool-private targets, and only reads canonical
files through the shared resolver APIs.

Frozen matrix (Issue #1303 ``# Checker冻结矩阵`` + review R1..R6):
  1.  four Skills exist, are ``active`` and their paths are unchanged;
  2.  ``contract_version/ownership/consumes/produces/handoff_to`` match exactly;
  3.  ``ownership`` and ``produces`` are unique across the four Skills;
  4.  each body contains ``Contract``/``Handoff`` and all active-Skill sections;
  5.  Gate only produces ``gate-record`` and claims no splitting/branch/
      implement/final-verification/commit/PR/review/merge in its normative body;
  6.  Planning owns only ``decomposition-plan`` and claims no claimability
      verdict / Gate re-run / direct implementation in its normative body;
  7.  Coding only produces ``change-set-handoff``; no fixed
      ``build.cmd``/``build.sh``/raw CMake/CTest command in any normative section;
      claims no Validation PASS / PR Ready / Commit / PR / Review / Merge /
      Owner waiver;
  8.  Validation produces ``validation-evidence`` and the four-state result,
      claims no implement / fix-under-test / PR-Ready mutation / Code Review /
      Merge owner / waiver approval;
  9.  handoff edges are exact, no unknown Skill, no self-loop;
  10. the three redirect entries map correctly, stay redirect-only, and each
      redirect file's own front-matter ``replaced_by`` matches the Registry
      target;
  11. Registry schema v4 and the full structure projection (schema, all Skill
      lifecycles, all Rules, all instruction scopes, all Route
      rules/skills/conditionals/phase_skills/sources/profile/stop_conditions,
      all non-governance Profiles) match the base fingerprint exactly; the
      governance Profile may ONLY gain this checker command;
  12. governance profile uniquely contains this checker command, other profiles
      do not;
  13. AT-06 eight scenarios run Context -> Projection -> Adapter: none blocked,
      route-declared / phase-required / deferred / selected IDs and default /
      effective body counts match the base frozen results, payload ID sets match,
      and Adapter receipt hash/bytes match the Projection metadata;
  14. allowed change is only the four Skill body hash/bytes/chars and the payload
      hash/bytes it produces (BASE_HASH delta evidence);
  15. the four Skill total bytes is below the base, per-file delta is reported;
  16. same input -> same output; two CLI runs produce byte-identical stdout/stderr;
  17. checker writes nothing and creates no bytecode; tests snapshot the full tree
      as sorted relative-path -> sha256 before/after and assert equality;
  18. malformed metadata, duplicate ownership/produces, illegal handoff, redirect
      drift, fixed-command regression, body ownership regression, and structure /
      scenario drift each raise stable error codes.
 19. (Issue #2235/#2236) CSB090 fail-closed guard: the unified build-entry hard
      gate anchors (build.cmd 唯一公开产品构建入口 / 禁止自拼裸构建链 / 构建体系
      缺陷不得绕过) must remain present in the active Rule and the three
      product-facing Core Skills (coding/validation/code-review); removal or
      reverse-rewrite is caught, not silently accepted. BASE_BYTES/BASE_HASH/
      BASE_TOTAL were rebaselined to the authorized build-entry contract sizes.

Run:
  python -B tools/ai-governance/check_core_skill_boundaries.py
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

# ---------------------------------------------------------------------------
# Frozen contract (Issue #1303 ``# Machine-readable Skill Contract v1``).
# ---------------------------------------------------------------------------
CORE_SKILLS = ("atomic-task-gate", "planning", "coding", "validation")

SKILL_CONTRACT: dict[str, dict[str, Any]] = {
    "atomic-task-gate": {
        "contract_version": "1",
        "ownership": "execution-eligibility",
        "consumes": ("issue-facts", "registry-route", "owner-gate-status",
                     "dependency-status", "open-pr-state"),
        "produces": "gate-record",
        "handoff_to": ("planning", "branch-lifecycle", "owner-gate"),
    },
    "planning": {
        "contract_version": "1",
        "ownership": "task-decomposition",
        "consumes": ("gate-record", "parent-facts", "repository-facts"),
        "produces": "decomposition-plan",
        "handoff_to": ("atomic-task-gate",),
    },
    "coding": {
        "contract_version": "1",
        "ownership": "scoped-implementation",
        "consumes": ("gate-record", "branch-state", "preflight-scope",
                     "repository-facts"),
        "produces": "change-set-handoff",
        "handoff_to": ("validation",),
    },
    "validation": {
        "contract_version": "1",
        "ownership": "final-verification",
        "consumes": ("change-set-handoff", "validation-profile",
                     "task-acceptance", "repository-diff"),
        "produces": "validation-evidence",
        "handoff_to": ("coding", "code-review", "pr", "owner-gate"),
    },
}

# Redirect compatibility entries (Issue ``# Redirect兼容冻结``), order-frozen.
REDIRECT_MAP: dict[str, str] = {
    "issue-triage": "atomic-task-gate",
    "issue-splitter": "planning",
    "local-validation": "validation",
}

# Active-Skill sections that must be present in each Core Skill body.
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
# Normative sections scanned for ownership / fixed-command regressions. Forbidden
# is excluded because the correct negative declaration lives there.
NORMATIVE_SECTIONS = (
    "Purpose",
    "When to use",
    "Inputs",
    "Outputs",
    "Steps",
    "Validation",
    "GitHub write-back",
    "Contract",
    "Handoff",
)

# Base snapshot at ``origin/main@df41eaed`` (before this task). ``BASE_HASH`` is
# used for real base/head evidence: the current head hash may differ only because
# the four Skill bodies legitimately changed; every other file under .agents and
# AGENTS.md must be byte-identical.
# Rebaselined for Issue #2235/#2236: coding/validation gained the unified
# build-entry hard-gate contract (build.cmd 唯一公开产品构建入口；禁止自拼裸
# 构建链；构建体系缺陷不得绕过). The allowed growth is intentional and is the
# new authorized baseline; CSB031/CSB032/CSB080 still guard against any further
# unauthorized growth of the four Skill bodies.
BASE_BYTES: dict[str, int] = {
    "atomic-task-gate": 7358,
    "planning": 6373,
    "coding": 7468,
    "validation": 7350,
}
BASE_HASH: dict[str, str] = {
    "atomic-task-gate": "3b7f04cfb75d6cafb3b5c379a5100e556b3c86dfed4c000db75006cfaa329cd9",
    "planning": "287a0719490be3226d81330b003ff92d2c8d124440730996c1feda8264e8f3a5",
    "coding": "315d29b647e1edc3f85f9d91bc720ea0ad89276bfc380d496ebcb5f41d0a198a",
    "validation": "9cbb6785202247c002199424511fcc1b18f476f2b91de7ae96bb5eebf46dbc26",
}
BASE_TOTAL = sum(BASE_BYTES.values())

# Frozen Registry structure projection hash (F1): schema_version, status_values,
# phase_enum, all Skill lifecycles, all Rule actual fields (owner/conflicts_with),
# full instruction-scope objects, all Route structure, all non-governance Profile
# id/canonical_source/required_checks. The ONLY authorized drift is the
# governance Profile gaining this checker command exactly once in original order.
# Frozen Registry structure projection hash (matrix 5 baseline). Rebaselined for
# #1309: current origin/main + AT-08 lifecycle checker (mechanical rebaseline only,
# same base as git-delivery F1).
# F28 #2812 mechanical rebaseline: scope.governance-assets.selectors.paths gained
# exactly .github/workflows/ai-branch-lifecycle.yml; no other frozen Registry
# structure is relaxed (matrix 5 projection algorithm and every other guard keep
# their previous expected facts).
BASE_STRUCT_HASH = "155e9d4757170bc70dc857046719a4b5adf1c67c9e3ca5480fd5745b575d2f52"

# Base governance required_checks, original order. Rebaselined for #1309 to current
# origin/main + AT-08 lifecycle checker (mechanical rebaseline only): current
# governance profile with exactly this checker (check_core_skill_boundaries.py)
# excluded. Any governance change must equal this list with exactly one insertion
# of this boundary checker and must not delete / replace / reorder any existing check.
BASE_GOVERNANCE_CHECKS: tuple[str, ...] = (
    "python tools/ai-governance/check_agent_root_contract.py",
    "python tools/ai-governance/check_agent_adapter_render.py",
    'python -m unittest discover -s tools/ai-governance/tests -p "test_*.py"',
    "python -B tools/ai-governance/check_git_delivery_boundaries.py",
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
# AT-06 eight-scenario frozen Context/Projection results at base. payload hash /
# bytes are intentionally NOT frozen (they legitimately change with the four
# Skill bodies); the structural IDs and body counts are frozen.
BASE_FROZEN: dict[str, dict[str, Any]] = {
    "governance.agent-assets": {
        "phase": "implement", "changed": "AGENTS.md",
        "declared": ["atomic-task-gate", "branch-lifecycle", "git-commit", "pr", "validation"],
        "phase_req": [], "deferred": ["atomic-task-gate", "branch-lifecycle", "git-commit", "pr", "validation"],
        "selected": [], "default_body": 0, "eff_body": 0,
        "payload_ids": ["documentation-governance", "git-review", "root_contract", "security"],
    },
    "code.cpp": {
        "phase": "implement", "changed": "apps/designer/src/main.cpp",
        "declared": ["atomic-task-gate", "branch-lifecycle", "coding", "git-commit", "pr", "validation"],
        "phase_req": ["coding"], "deferred": ["atomic-task-gate", "branch-lifecycle", "git-commit", "pr", "validation"],
        "selected": [], "default_body": 1, "eff_body": 1,
        "payload_ids": ["coding", "git-review", "root_contract", "security"],
    },
    "ui.qml": {
        "phase": "implement", "changed": "apps/designer/qml/Test.qml",
        "declared": ["atomic-task-gate", "branch-lifecycle", "coding", "git-commit", "pr", "validation"],
        "phase_req": ["coding"], "deferred": ["atomic-task-gate", "branch-lifecycle", "git-commit", "pr", "validation"],
        "selected": [], "default_body": 1, "eff_body": 1,
        "payload_ids": ["coding", "git-review", "qt-cmake-qml", "root_contract", "security"],
    },
    "build.cmake": {
        "phase": "validate", "changed": "cmake/HuayanMacros.cmake",
        "declared": ["atomic-task-gate", "branch-lifecycle", "coding", "git-commit", "pr", "validation"],
        "phase_req": ["validation"], "deferred": ["atomic-task-gate", "branch-lifecycle", "coding", "git-commit", "pr"],
        "selected": [], "default_body": 1, "eff_body": 1,
        "payload_ids": ["git-review", "root_contract", "security", "validation"],
    },
    "docs.formal": {
        "phase": "validate", "changed": "docs/README.md",
        "declared": ["atomic-task-gate", "branch-lifecycle", "docs-whisperer", "git-commit", "pr", "validation"],
        "phase_req": ["validation"], "deferred": ["atomic-task-gate", "branch-lifecycle", "docs-whisperer", "git-commit", "pr"],
        "selected": [], "default_body": 1, "eff_body": 1,
        "payload_ids": ["documentation-governance", "git-review", "root_contract", "security", "validation"],
    },
    "architecture.design": {
        "phase": "plan", "changed": "docs/adr/HY-013.md",
        "declared": ["atomic-task-gate", "branch-lifecycle", "docs-whisperer", "git-commit", "pr", "validation"],
        "phase_req": ["docs-whisperer"],
        "deferred": ["atomic-task-gate", "branch-lifecycle", "git-commit", "pr", "validation"],
        "selected": [], "default_body": 1, "eff_body": 1,
        "payload_ids": ["docs-whisperer", "documentation-governance", "git-review", "root_contract", "security"],
    },
    "review.pr": {
        "phase": "review", "changed": ".agents/README.md",
        "declared": ["code-review"], "phase_req": ["code-review"], "deferred": [],
        "selected": [], "default_body": 1, "eff_body": 1,
        "payload_ids": ["code-review", "git-review", "root_contract", "security"],
    },
    "release.delivery": {
        "phase": "deliver", "changed": "deploy/values.yaml",
        "declared": ["atomic-task-gate", "branch-lifecycle", "git-commit", "owner-gate", "pr", "release-executor", "validation"],
        "phase_req": ["owner-gate", "release-executor"],
        "deferred": ["atomic-task-gate", "branch-lifecycle", "git-commit", "pr", "validation"],
        "selected": [], "default_body": 2, "eff_body": 2,
        "payload_ids": ["git-review", "owner-gate", "release-executor", "root_contract", "security"],
    },
}

SCENARIOS: tuple[tuple[str, str, str], ...] = tuple(
    (rid, v["phase"], v["changed"]) for rid, v in BASE_FROZEN.items()
)

# Fixed-command tokens forbidden in Coding's normative sections (matrix 7 / R3.2).
CODING_FIXED_COMMAND_RE = re.compile(
    r"build\.cmd\s+dev|build\.sh\s+dev|cmake\s+--build\b|ctest\s+--test-dir\b"
)
# Redirect files must not retain independent logic sections.
REDIRECT_FORBIDDEN_SECTIONS = ("When to use", "Inputs", "Outputs", "Steps", "Validation", "QA Scenarios")

CONTRACT_FIELDS = ("contract_version", "ownership", "consumes", "produces", "handoff_to")

# ---------------------------------------------------------------------------
# Affirmative ownership-claim detection (R2).
# A body "claims" a responsibility only when an affirmative action verb is
# immediately prefixed by a non-negation qualifier. Negations inside ``Forbidden``
# or phrases like "不负责/不声明/不得/禁止" are the correct declaration and are
# never treated as a claim. Fenced code is excluded.
# ---------------------------------------------------------------------------
# Only true negations cancel a claim. "只/仅" are NOT negation: "只负责合并" /
# "仅负责修改 PR Ready" are affirmative ownership claims (F3).
_NEGATION_RE = re.compile(
    r"(不|不得|不能|不会|不直接|禁止|无|绝不|从未|不可|不应|无需|不允许|无权|不得负责|不拥有)", re.IGNORECASE
)
_CLAIM_VERB_RE = re.compile(
    r"(负责|执行|完成|输出|声明|判定|进行|担任|批准|提交|合并|创建|编写|实施|拥有|主张)", re.IGNORECASE
)

# Per-Skill forbidden affirmative claims. Each is a regex whose match inside the
# Skill's normative body (excluding Forbidden and fenced code) is a violation.
OVERSIGHT_CLAIMS: dict[str, tuple[tuple[str, str], ...]] = {
    "atomic-task-gate": (
        (r"拆分计划", "CSB040"), (r"创建.{0,6}分支", "CSB041"),
        (r"实现代码|进行实现|负责实现", "CSB042"), (r"最终验证", "CSB043"),
        (r"提交.{0,6}PR|创建.{0,6}PR|提交代码|执行Commit|执行commit", "CSB044"),
        (r"进行Review|执行Review|担任Review|完成合并|执行合并|进行合并", "CSB045"),
    ),
    "planning": (
        (r"输出.{0,4}claimable|判定.{0,4}claimable|claimable.{0,4}判定|claimable.{0,4}verdict", "CSB050"),
        (r"重新执行.{0,4}Gate|重新运行.{0,4}Gate|重跑.{0,4}Gate", "CSB051"),
        (r"直接进入实现|直接实现|执行实现", "CSB052"),
    ),
    "coding": (
        (r"声明.{0,4}Validation.{0,3}PASS|Validation.{0,3}PASS", "CSB060"),
        (r"声明.{0,4}PR.{0,2}Ready|输出.{0,4}Ready|修改.{0,4}Ready|Ready.{0,4}判断", "CSB061"),
        (r"执行.{0,4}Commit|提交.{0,4}代码", "CSB062"),
        (r"创建.{0,4}PR|提交.{0,4}PR", "CSB063"),
        (r"进行.{0,4}Review|担任.{0,4}Review|完成.{0,4}合并|执行.{0,4}合并|进行.{0,4}合并", "CSB064"),
        (r"批准.{0,4}Owner.{0,4}waiver|批准.{0,4}豁免|担任.{0,4}Owner", "CSB065"),
    ),
    "validation": (
        (r"实现代码|负责实现|进行实现|修补.{0,4}被测|修改.{0,4}被测", "CSB070"),
        (r"修改.{0,4}PR.{0,2}Ready|直接.{0,4}Ready", "CSB071"),
        (r"担任.{0,4}Review|执行.{0,4}Review|担任.{0,4}Merge.{0,4}Owner", "CSB072"),
        (r"批准.{0,4}Owner.{0,4}waiver|批准.{0,4}豁免", "CSB073"),
    ),
}


def _strip_fenced(text: str) -> str:
    """Remove fenced code blocks so their content is never scanned for claims."""
    return re.sub(r"```[^`]*```", "", text, flags=re.DOTALL)


def _section_ranges(text: str, name: str) -> list[tuple[int, int]]:
    """Return (start,end) line spans for all headings whose title equals name."""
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
    """Return the body with Forbidden and fenced code removed (R2 scan space)."""
    text = _strip_fenced(text)
    kept: list[str] = []
    lines = text.splitlines()
    forbidden_spans = _section_ranges(text, "Forbidden")
    current_forbidden = -1
    for i, ln in enumerate(lines):
        in_forbidden = any(s <= i < e for s, e in forbidden_spans)
        if in_forbidden:
            continue
        # stop-conditions and 3O alignment are descriptive, not claim space
        if any(s <= i < e for s, e in _section_ranges(text, "Stop conditions")):
            continue
        kept.append(ln)
    return "\n".join(kept)


# Scenario / trigger-time tokens: a match on a line that states WHEN the Skill
# applies ("创建任务分支前", "当...时") is a trigger description, not a claim.
_TIMING_RE = re.compile(r"(前|时|后|当|若|如果|if|when|期间|阶段)[；;。，,、\s]*$")

def _has_affirmative_claim(haystack: str, claim_re: re.Pattern[str]) -> bool:
    for m in claim_re.finditer(haystack):
        # find the line containing the match; a trigger-time line is a scene
        # description (e.g. When to use "创建任务分支前"), not an ownership claim.
        line_start = haystack.rfind("\n", 0, m.start()) + 1
        line_end = haystack.find("\n", m.end())
        if line_end == -1:
            line_end = len(haystack)
        line = haystack[line_start:line_end]
        if _TIMING_RE.search(line.rstrip()):
            continue
        # negation is only meaningful within the SAME line, before the claim; a
        # negator in a previous paragraph must not cancel this claim.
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


def _struct_fingerprint(data: dict) -> str:
    """F1: canonical Registry structure projection.

    Covers schema_version, status_values, phase_enum, full Skill lifecycles, full
    Rule actual fields, full instruction-scope objects, all Route frozen fields,
    and all non-governance Profile id/canonical_source/required_checks. Any of
    these drifting - even while staying structurally valid - changes the hash.
    """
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
    for skill_id in CORE_SKILLS:
        entry = skills.get(skill_id)
        if entry is None:
            reporter.error("CSB001", f"Core Skill missing from Registry: {skill_id}", ".agents/registry.json")
            continue
        if entry.get("status") != "active":
            reporter.error("CSB002", f"Core Skill must be active: {skill_id}", ".agents/registry.json")
        path_value = entry.get("path")
        if path_value != f".agents/skills/{skill_id}/SKILL.md":
            reporter.error("CSB003", f"Core Skill path must be .agents/skills/{skill_id}/SKILL.md", ".agents/registry.json")
        try:
            resolved = resolve_repo_path(root, path_value)
        except ValueError as exc:
            reporter.error("CSB004", str(exc), path_value)
            continue
        if not resolved.is_file():
            reporter.error("CSB005", f"Core Skill file missing: {skill_id}", path_value)
            continue
        paths[skill_id] = resolved
    return paths


def _matrix2_metadata_matches(paths: dict[str, Path], reporter: Reporter) -> dict[str, dict[str, str]]:
    metadata: dict[str, dict[str, str]] = {}
    for skill_id, path in paths.items():
        text = read_text(path)
        parsed = parse_metadata(text)
        if parsed.style != "yaml":
            reporter.error("CSB020", f"Core Skill must have YAML front matter: {skill_id}", str(path))
            continue
        values = parsed.values
        expected = SKILL_CONTRACT[skill_id]
        for field in CONTRACT_FIELDS:
            expected_value = expected[field]
            actual = values.get(field)
            if actual is None:
                reporter.error("CSB006", f"{skill_id} missing front matter field: {field}", str(path))
                continue
            if field == "consumes":
                actual_list = _metadata_list(values, field)
                expected_list: tuple[str, ...] = expected_value
            elif field == "handoff_to":
                actual_list = _metadata_list(values, field)
                expected_list = tuple(expected_value)
            else:
                actual_list = (actual,)
                expected_list = (expected_value,) if isinstance(expected_value, str) else tuple(expected_value)
            if actual_list != expected_list:
                reporter.error(
                    "CSB007",
                    f"{skill_id} front matter {field} must equal {list(expected_list)}: got {list(actual_list)}",
                    str(path),
                )
        metadata[skill_id] = values
    return metadata


def _matrix3_unique_ownership_produces(paths: dict[str, Path], metadata: dict[str, dict[str, str]], reporter: Reporter) -> None:
    ownership_seen: dict[str, str] = {}
    produces_seen: dict[str, str] = {}
    for skill_id, path in paths.items():
        values = metadata.get(skill_id, {})
        ownership = values.get("ownership")
        produces = values.get("produces")
        if ownership:
            if ownership in ownership_seen:
                reporter.error(
                    "CSB008", f"duplicate ownership '{ownership}' on {skill_id} and {ownership_seen[ownership]}", str(path)
                )
            else:
                ownership_seen[ownership] = skill_id
        if produces:
            if produces in produces_seen:
                reporter.error(
                    "CSB009", f"duplicate produces '{produces}' on {skill_id} and {produces_seen[produces]}", str(path)
                )
            else:
                produces_seen[produces] = skill_id


def _matrix4_sections(paths: dict[str, Path], reporter: Reporter) -> None:
    for skill_id, path in paths.items():
        text = read_text(path)
        for section in ACTIVE_SECTIONS:
            if not has_heading(text, section):
                reporter.error("CSB010", f"{skill_id} missing active section: {section}", str(path))
        for section in ("Contract", "Handoff"):
            if not has_heading(text, section):
                reporter.error("CSB011", f"{skill_id} missing contract section: {section}", str(path))


def _matrix5_8_ownership_edges(paths: dict[str, Path], reporter: Reporter) -> None:
    produce_owned: dict[str, str] = {
        "atomic-task-gate": "gate-record",
        "planning": "decomposition-plan",
        "coding": "change-set-handoff",
        "validation": "validation-evidence",
    }
    for skill_id, path in paths.items():
        text = read_text(path)
        if produce_owned[skill_id] not in text:
            reporter.error(
                "CSB012", f"{skill_id} must own its produce artifact '{produce_owned[skill_id]}'", str(path)
            )
        # R2: section-aware affirmative ownership-claim regression on normative body.
        scan = _normative_text(text)
        for claim_re, code in OVERSIGHT_CLAIMS[skill_id]:
            pat = re.compile(claim_re, re.IGNORECASE)
            if _has_affirmative_claim(scan, pat):
                reporter.error(
                    code,
                    f"{skill_id} normative body re-claims other-Skill responsibility: {claim_re}",
                    str(path),
                )


def _matrix7_coding_no_fixed_command(paths: dict[str, Path], reporter: Reporter) -> None:
    # R3.2: scan ALL normative sections (excluding Forbidden negative decls),
    # so a fixed command cannot resurface into Purpose/Outputs/Contract/Handoff/
    # GitHub write-back.
    path = paths.get("coding")
    if path is None:
        return
    text = read_text(path)
    scan = _normative_text(text)
    for match in CODING_FIXED_COMMAND_RE.finditer(scan):
        reporter.error(
            "CSB014", f"coding must not hard-code fixed build command: {match.group(0)}", str(path)
        )


def _matrix8_validation_four_state(paths: dict[str, Path], reporter: Reporter) -> None:
    # R3.1: validation must express ALL four states and only as the uniform
    # first-level enumeration.
    path = paths.get("validation")
    if path is None:
        return
    text = read_text(path)
    for state in ("PASS", "FAIL", "NOT-RUN", "BLOCKED"):
        if state not in text:
            reporter.error(
                "CSB015", f"validation body must include state {state} (four-state result)", str(path)
            )


def _matrix9_handoff_edges(paths: dict[str, Path], reporter: Reporter) -> None:
    known_skills = set(paths) | {"branch-lifecycle", "owner-gate", "code-review", "pr"}
    for skill_id, path in paths.items():
        metadata = parse_metadata(read_text(path))
        handoff = _metadata_list(metadata.values, "handoff_to")
        expected = tuple(SKILL_CONTRACT[skill_id]["handoff_to"])
        if handoff != expected:
            reporter.error(
                "CSB016", f"{skill_id} handoff_to must be {list(expected)}: got {list(handoff)}", str(path)
            )
        for target in handoff:
            if target not in known_skills:
                reporter.error("CSB017", f"{skill_id} handoff to unknown Skill: {target}", str(path))
            if target == skill_id:
                reporter.error("CSB018", f"{skill_id} handoff self-loop: {target}", str(path))


def _matrix10_redirects(root: Path, reporter: Reporter) -> None:
    registry = Registry.load(root)
    skills = registry.by_id("skills")
    for redirect_id, target in REDIRECT_MAP.items():
        entry = skills.get(redirect_id)
        if entry is None:
            reporter.error("CSB019", f"redirect Skill missing: {redirect_id}", ".agents/registry.json")
            continue
        if entry.get("status") != "redirected":
            reporter.error("CSB021", f"redirect Skill must stay redirected: {redirect_id}", ".agents/registry.json")
        if entry.get("replaced_by") != target:
            reporter.error("CSB022", f"redirect replaced_by must be {target}: {redirect_id}", ".agents/registry.json")
        path_value = entry.get("path")
        try:
            resolved = resolve_repo_path(root, path_value)
        except (ValueError, TypeError):
            continue
        if not resolved.is_file():
            continue
        text = read_text(resolved)
        # R3.3: the redirect file's own front-matter replaced_by must equal the
        # Registry target.
        metadata = parse_metadata(text)
        if metadata.style == "yaml":
            own_replaced_by = metadata.values.get("replaced_by")
            if own_replaced_by != target:
                reporter.error(
                    "CSB023",
                    f"redirect file front-matter replaced_by must equal {target}: {redirect_id}",
                    path_value,
                )
        for forbidden in REDIRECT_FORBIDDEN_SECTIONS:
            if has_heading(text, forbidden):
                reporter.error("CSB024", f"redirect Skill must not retain section: {redirect_id}:{forbidden}", path_value)


def _matrix11_registry_frozen(root: Path, reporter: Reporter) -> None:
    registry = Registry.load(root)
    for item in validate_registry(registry):
        if item.severity == "ERROR":
            reporter.error("CSB025", f"registry v4 validation: {item.code} {item.message}", ".agents/registry.json")
    # R4: structural fingerprint must match base exactly (governance excluded).
    data = registry.data
    fingerprint = _struct_fingerprint(data)
    if fingerprint != BASE_STRUCT_HASH:
        reporter.error(
            "CSB033",
            f"Registry structure projection drifted from base {BASE_STRUCT_HASH[:12]}...: got {fingerprint[:12]}...",
            ".agents/registry.json",
        )
    # F1: governance may ONLY gain this checker once; the remaining checks must
    # equal the base original list IN ORIGINAL ORDER (deleting / replacing /
    # reordering any existing check is a violation, even if the checker stays).
    gov = _governance_checks(data)
    checker_cmd = "python -B tools/ai-governance/check_core_skill_boundaries.py"
    non_checker = [c for c in gov if "check_core_skill_boundaries.py" not in c]
    checker_count = sum(1 for c in gov if "check_core_skill_boundaries.py" in c)
    if checker_count != 1:
        reporter.error(
            "CSB034", f"governance must gain this checker exactly once (found {checker_count})",
            ".agents/registry.json",
        )
    if list(non_checker) != list(BASE_GOVERNANCE_CHECKS):
        reporter.error(
            "CSB081",
            "governance checks must equal base original list in order with only this "
            f"checker added: got {len(non_checker)} non-checker entries (base {len(BASE_GOVERNANCE_CHECKS)})",
            ".agents/registry.json",
        )


def _matrix12_profile_uniqueness(root: Path, reporter: Reporter) -> None:
    registry = Registry.load(root)
    checker_cmd = "python -B tools/ai-governance/check_core_skill_boundaries.py"
    governance = None
    for profile in registry.entries("validation_profiles"):
        profile_id = profile.get("id")
        checks = [c for c in profile.get("required_checks", []) if isinstance(c, str)]
        if profile_id == "governance":
            governance = checks
            count = checks.count(checker_cmd)
            if count != 1:
                reporter.error(
                    "CSB026", f"governance profile must contain the boundary checker exactly once (found {count})",
                    ".agents/registry.json",
                )
        elif checker_cmd in checks:
            reporter.error(
                "CSB027", f"non-governance profile must not contain the boundary checker: {profile_id}",
                ".agents/registry.json",
            )
    if governance is None:
        reporter.error("CSB028", "governance profile missing", ".agents/registry.json")


def _matrix13_8_scenarios(root: Path, reporter: Reporter) -> None:
    # R4: real Context -> Projection -> Adapter execution for all eight scenarios,
    # with structural IDs / body counts / payload IDs compared to the frozen base.
    registry = Registry.load(root)
    for route_id, phase, changed in SCENARIOS:
        frozen = BASE_FROZEN[route_id]
        context = resolve_agent_context(
            registry, route_id=route_id, phase=phase, changed_paths=[changed]
        )
        if context.blocked:
            reporter.error(
                "CSB029", f"AT-06 context blocked: route={route_id} phase={phase}: {context.diagnostics}",
                ".agents/registry.json",
            )
            continue
        if sorted(context.route_declared_skills) != frozen["declared"]:
            reporter.error("CSB035", f"{route_id} route-declared skills drifted", ".agents/registry.json")
        if sorted(context.phase_required_skills) != frozen["phase_req"]:
            reporter.error("CSB036", f"{route_id} phase-required skills drifted", ".agents/registry.json")
        if sorted(context.deferred_route_skills) != frozen["deferred"]:
            reporter.error("CSB037", f"{route_id} deferred skills drifted", ".agents/registry.json")
        if sorted(context.selected_conditional_skill_ids) != frozen["selected"]:
            reporter.error("CSB038", f"{route_id} selected conditional skills drifted", ".agents/registry.json")
        if context.default_full_body_count != frozen["default_body"]:
            reporter.error("CSB039", f"{route_id} default body count drifted", ".agents/registry.json")
        if context.effective_full_body_count != frozen["eff_body"]:
            reporter.error("CSB046", f"{route_id} effective body count drifted", ".agents/registry.json")

        projection = resolve_agent_projection(
            registry, route_id=route_id, phase=phase, changed_paths=[changed]
        )
        if projection.blocked:
            reporter.error(
                "CSB029", f"AT-06 projection blocked: route={route_id} phase={phase}: {projection.diagnostics}",
                ".agents/registry.json",
            )
            continue
        if sorted(a.id for a in projection.required_payload_assets) != frozen["payload_ids"]:
            reporter.error("CSB047", f"{route_id} payload asset IDs drifted", ".agents/registry.json")

        # Adapter layer (F2): render the projection adapter and fail-closed verify
        # that every required receipt field is PRESENT and CONSISTENT with the
        # projection / request: projection schema version, route, phase, payload
        # hash, payload bytes. A missing field is a violation, not just a mismatch.
        try:
            render = render_agent_adapter(
                registry, adapter_id="opencode-huayan-projection", route_id=route_id,
                phase=phase, changed_paths=[changed],
            )
        except (AdapterError, OSError, ValueError, TypeError) as exc:
            reporter.error("CSB048", f"{route_id} adapter render error: {exc}", ".agents/adapters/manifest.json")
            continue
        if render.blocked:
            reporter.error(
                "CSB029", f"AT-06 adapter blocked: route={route_id} phase={phase}: {render.diagnostics}",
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
                    "CSB082",
                    f"{route_id} adapter receipt missing field: {rec_key} ({kind})",
                    ".agents/adapters/manifest.json",
                )
                continue
            if receipt[rec_key] != expected[kind]:
                reporter.error(
                    "CSB083",
                    f"{route_id} adapter receipt {kind} mismatch: got {receipt[rec_key]!r} "
                    f"expected {expected[kind]!r}",
                    ".agents/adapters/manifest.json",
                )


def _matrix15_bytes_delta(paths: dict[str, Path], reporter: Reporter) -> dict[str, tuple[int, int]]:
    # BASE_HASH is the real base/head evidence: the four Skill bodies are the only
    # authorized change, so the head hash is reported against the base hash (the
    # total must still shrink). A head hash equal to base means no change; a
    # differing hash with shrunk/equal total is the expected, authorized delta.
    current: dict[str, int] = {}
    deltas: dict[str, tuple[int, int]] = {}
    for skill_id, path in paths.items():
        size = path.stat().st_size
        head_hash = _sha256(path.read_bytes())
        current[skill_id] = size
        deltas[skill_id] = (BASE_BYTES[skill_id], size)
        changed = "changed" if head_hash != BASE_HASH[skill_id] else "unchanged"
        reporter.info(
            "CSB080",
            f"{skill_id} base_hash={BASE_HASH[skill_id][:12]} head_hash={head_hash[:12]} ({changed})",
            f".agents/skills/{skill_id}/SKILL.md",
        )
    total = sum(current.values())
    # Issue #2235/#2236 rebaselined BASE_TOTAL to the new authorized build-entry
    # contract sizes. The guard now fails closed only when the four-Skill total
    # EXCEEDS the authorized baseline (any further undocumented growth is blocked).
    if total > BASE_TOTAL:
        reporter.error(
            "CSB031", f"four-Skill total {total} exceeds authorized base {BASE_TOTAL}", ".agents/skills/"
        )
    return deltas


def _matrix_risk_proportional_validation(root: Path, reporter: Reporter) -> None:
    """CSB043/044/045 (Issue #2216 / #2232): fail-closed protection of the
    canonical Risk-Proportional Validation contract.

    The checker does NOT re-implement the selection engine; it only fails-closed
    guards the canonical contract text in the allowed files, so that a deletion,
    reverse-rewrite or weakening of the frozen clauses is caught rather than
    silently accepted. The guarded invariants (per Issue #2232 Work Contract §5):

    - Validation Plan / Executed Result strict layering (two explicit tables);
    - ``already-covered`` requires the strict 5-condition reuse, no broad
      equivalence shortcut ("来源相似、环境近似、语义等价" forbidden as substitute);
    - Reviewer/PO/Coordinator must not become a second Validation Owner.
    """
    validation_path = root / ".agents" / "skills" / "validation" / "SKILL.md"
    review_path = root / ".agents" / "skills" / "code-review" / "SKILL.md"
    evidence_path = root / ".agents" / "rules" / "evidence-format.md"

    # CSB043 — validation Skill is the core canonical policy source. Fail-closed on
    # the frozen canonical clauses: Plan/Result layering, already-covered 5-condition
    # strict reuse, broad-equivalence prohibition, and review-not-second-owner.
    if not validation_path.exists():
        reporter.error("CSB043", "validation SKILL.md 缺失 Risk-Proportional policy 检测目标", str(validation_path))
    else:
        text = validation_path.read_text(encoding="utf-8")
        # Each tuple: (regex, failure name). A missing clause fires CSB043.
        required = [
            (r"Validation Plan", "Validation Plan 表头存在"),
            (r"Executed Result", "Executed Result 表头存在"),
            (r"applicable", "三态 applicable"),
            (r"not-applicable", "三态 not-applicable"),
            (r"already-covered", "三态 already-covered / 既有证据复用"),
            (r"不生成.{0,4}新的 Result|不进入执行集|不生成 Result 行", "Plan-only 不生成新 Result（分层）"),
            (r"同一 current head|同一.*current head", "already-covered 条件1 同一 current head"),
            (r"同一有效 environment|同一.*environment", "already-covered 条件2 同一 environment"),
            (r"可信 PASS|可信.*PASS", "already-covered 条件3 可信 PASS"),
            (r"没有改动触及|未触及", "already-covered 条件4 PASS 后无改动触及输入/依赖/契约"),
            (r"Evidence pointer 可追溯", "already-covered 条件5 Evidence pointer 可追溯"),
            (r"来源相似.{0,12}语义等价|环境近似.{0,12}语义等价|语义等价", "禁止宽泛等价替代 5 条件"),
            (r"不得成为第二 Validation Owner|不成为第二", "Review 不得成为第二 Validation Owner"),
            (r"精准重跑|precise rerun", "修复后精准重跑 precise rerun"),
        ]
        for pat, name in required:
            if not re.search(pat, text, re.IGNORECASE):
                reporter.error("CSB043", f"validation canonical RPV contract 缺失：{name}", str(validation_path))

    # CSB044 — code-review must carry the frozen Risk-Proportional local clause set
    # (Issue #2216 §6 / #2232 §5): review only judges evidence adequacy and must
    # NOT become a second validation owner; the same strict reuse policy must be
    # present and not reversely rewritten into a mechanical full-run mandate.
    if not review_path.exists():
        reporter.error("CSB044", "code-review SKILL.md 缺失 Risk-Proportional boundary 检测目标", str(review_path))
    else:
        rtext = review_path.read_text(encoding="utf-8")
        review_required = [
            (r"Risk-Proportional Validation Policy|风险比例选择语义", "RPV 冻结章节标题"),
            (r"applicable", "三态 applicable"),
            (r"not-applicable", "三态 not-applicable"),
            (r"already-covered", "三态 already-covered / 既有证据复用"),
            (r"同一 current head|同一.*current head", "already-covered 条件1 同一 current head"),
            (r"同一有效 environment|同一.*environment", "already-covered 条件2 同一 environment"),
            (r"可信 PASS", "already-covered 条件3 可信 PASS"),
            (r"没有改动触及|未触及", "already-covered 条件4 PASS 后无改动触及输入/依赖/契约"),
            (r"Evidence pointer 可追", "already-covered 条件5 Evidence pointer 可追溯"),
            (r"来源相似.{0,12}语义等价|环境近似.{0,12}语义等价|语义等价", "禁止宽泛等价替代 5 条件"),
            (r"不得成为第二 Validation Owner|不成为第二", "Review 不得成为第二 Validation Owner"),
            (r"精准重跑|precise rerun", "修复后精准重跑 precise rerun"),
            (r"再跑一遍|全量重跑|重复执行", "无 evidence gap 不重复/全量（review 不重跑为第二 Owner）"),
        ]
        for pat, name in review_required:
            if not re.search(pat, rtext, re.IGNORECASE):
                reporter.error("CSB044", f"code-review canonical RPV contract 缺失：{name}", str(review_path))

    # CSB045 — evidence-format must carry the explicit Validation Plan + Executed
    # Result dual-table structure and the strict already-covered 5-condition reuse,
    # plus the broad-equivalence prohibition. Missing structure/reuse fires CSB045.
    if not evidence_path.exists():
        reporter.error("CSB045", "evidence-format.md 缺失 Risk-Proportional disposition 检测目标", str(evidence_path))
    else:
        etext = evidence_path.read_text(encoding="utf-8")
        evidence_required = [
            (r"Validation Plan", "Validation Plan 层次/表"),
            (r"Executed Result", "Executed Result 层次/表"),
            (r"Disposition", "disposition 字段"),
            (r"applicable", "disposition applicable"),
            (r"not-applicable", "disposition not-applicable"),
            (r"already-covered", "disposition already-covered"),
            (r"同一 current head|同一.*current head", "already-covered 条件1 同一 current head"),
            (r"同一有效 environment|同一.*environment", "already-covered 条件2 同一 environment"),
            (r"可信 PASS", "already-covered 条件3 可信 PASS"),
            (r"没有改动触及|未触及", "already-covered 条件4 PASS 后无改动触及输入/依赖/契约"),
            (r"Evidence pointer 可追溯", "already-covered 条件5 Evidence pointer 可追溯"),
            (r"来源相似.{0,12}语义等价|环境近似.{0,12}语义等价|语义等价", "禁止宽泛等价替代 5 条件"),
            (r"Check ID \| Disposition \| Reason \| Evidence pointer", "Validation Plan 表头结构"),
            (r"Check ID \| Method", "Executed Result 表头结构"),
        ]
        for pat, name in evidence_required:
            if not re.search(pat, etext, re.IGNORECASE):
                reporter.error("CSB045", f"evidence-format canonical RPV contract 缺失：{name}", str(evidence_path))


# CSB090 (Issue #2235/#2236/#2241) fail-closed negatives: any *reverse* semantic
# that re-opens a second product-build path must be blocked. These are high-confidence
# patterns — they require an explicit permission/exception word tied to using raw
# commands AS the product build / acceptance evidence or BYPASSING build.cmd, so
# ordinary prose (e.g. "allowed as internal/diagnostic evidence under narrow
# exception") does not fire.
_REVERSE_BUILD_ENTRY_PATTERNS = [
    # permission/exception to use raw commands AS product build or acceptance evidence
    r"(允许|可以|可|例外可使用|例外：).{0,12}(代替|替代).{0,12}(产品构建|正式构建|验收证据|PASS|build\.cmd)",
    r"(允许|可以|可|例外可使用|例外：).{0,12}作为(产品构建|正式构建|验收证据|PASS)\b",
    r"(作为|代替|替代).{0,12}(产品构建|验收证据|PASS).{0,12}(允许|可以|可|不限|不受限)",
    # explicit bypass of build.cmd via raw self-assembled chain
    r"(绕过|不用|不通过).{0,20}build\.cmd.{0,20}(直接|自行|自拼|裸).{0,20}(cmake|ninja|msbuild|ctest|编译器|链接器)",
    r"(绕过|不用|不通过).{0,20}build\.cmd.{0,40}(cmake|ninja|msbuild|ctest).{0,20}(编译|产品|构建)",
    r"(例外|允许|可以|可).{0,20}(直接|自行|自拼).{0,20}(cmake|ninja|msbuild|ctest).{0,20}(编译|产品|构建|验收)",
    r"(自拼|自行组合|自行拼装).{0,40}(产品|构建|验收|编译).{0,40}(允许|可以|可|不禁止|不受限)",
    r"(自拼|自行组合|自行拼装).{0,40}(cmake|ninja|msbuild|ctest).{0,20}(作为|代替|替代).{0,20}(正式|验收|产品构建)",
    r"(cmake|ninja|msbuild|ctest).{0,30}(允许|可以|可).{0,30}(直接编译|作为正式|验收证据|产品构建)",
    r"允许.{0,30}(绕过|不用).{0,20}统一(构建)?入口",
    # --- #2242 exact reverse semantics (Issue #2242) ---
    # these require an explicit reverse *statement*; legitimate negations such as
    # "build.cmake 窄例外不适用于普通产品任务" / "构建体系缺陷不得通过手工 PATH 绕过"
    # / "Code Review 仍须核对构建 evidence provenance" must NOT fire.
    r"build\.cmd\s*(不再|不是).{0,4}唯一",
    r"产品(编译|任务|构建).{0,10}(可以|可|允许)\s*(不走|绕过|不通过)\s*build\.cmd",
    r"build\.cmake\s*窄例外.{0,20}((?<!不)适用于|(?<!不)用于普通|扩权|开放).{0,10}普通产品任务",
    r"构建体系缺陷.{0,20}(可以|可|允许).{0,20}(手工 PATH|裸命令|第二脚本|绕过)",
    r"Code Review.{0,10}(不再|撤销|不).{0,10}(核对|检查).{0,10}(构建 evidence|evidence provenance|构建证据)",
]


def _matrix_build_entry_gate(root: Path, reporter: Reporter) -> None:
    """CSB090 (Issue #2235/#2236/#2241): fail-closed guard that the unified
    build-entry hard gate is present in the active Rule + the three Core Skills
    that must forbid self-assembled product build chains.

    Fail-closed covers two complementary directions:
    1. Positive anchors must still exist (removal / downgrade is caught).
    2. Reverse/negative semantic (re-opening a second product-build path via
       explicit permission/exception wording) is caught even if the positive
       anchors are left nominally intact.

    The guard only inspects the allowed governance files; it does NOT re-run or
    re-judge the build itself.
    """
    rule_path = root / ".agents" / "rules" / "qt-cmake-qml-rules.md"
    coding_path = root / ".agents" / "skills" / "coding" / "SKILL.md"
    validation_path = root / ".agents" / "skills" / "validation" / "SKILL.md"
    review_path = root / ".agents" / "skills" / "code-review" / "SKILL.md"

    def _scan_reverse(path: Path, text: str) -> None:
        for pat in _REVERSE_BUILD_ENTRY_PATTERNS:
            m = re.search(pat, text)
            if m:
                reporter.error(
                    "CSB090",
                    f"反向语义：检测到重新开放第二条产品构建路径的措辞：「{m.group(0)}」",
                    str(path),
                )
                break  # one reverse finding per file is enough

    # ---- Rule (qt-cmake-qml-rules.md) ----
    if not rule_path.is_file():
        reporter.error("CSB090", "unified build-entry Rule 缺失检测目标", str(rule_path))
    else:
        rtext = rule_path.read_text(encoding="utf-8")
        for pat, name in [
            (r"统一构建入口", "Rule 须含「统一构建入口」硬门禁章节"),
            (r"窄例外", "Rule 须含「窄例外（仅限构建体系自身）」"),
            (r"禁止绕过构建体系缺陷", "Rule 须含「禁止绕过构建体系缺陷」"),
            (r"build\.cmd", "Rule 须以 build.cmd 为唯一公开产品构建入口"),
            (r"\./build\.cmd", "Rule 须声明 POSIX 入口为 ./build.cmd"),
            (r"build\.cmake", "Rule 须声明窄例外 route build.cmake"),
            (r"禁止.{0,80}(自行组合|自拼).{0,40}(产品构建|验收替代)", "Rule 须明确禁止把裸命令自行组合/自拼为产品构建/验收替代"),
        ]:
            if not re.search(pat, rtext):
                reporter.error("CSB090", f"Rule 统一构建入口契约缺失：{name}", str(rule_path))
        _scan_reverse(rule_path, rtext)

    # ---- coding SKILL.md ----
    if not coding_path.is_file():
        reporter.error("CSB090", "coding SKILL.md 缺失检测目标", str(coding_path))
    else:
        ctext = coding_path.read_text(encoding="utf-8")
        for pat, name in [
            (r"统一构建入口", "coding 须含「统一构建入口」硬门禁契约"),
            (r"build\.cmd", "coding 须以 build.cmd 为产品构建入口"),
            (r"窄例外|qt-cmake-qml-rules\.md", "coding 须引用窄例外或统一构建入口 Rule"),
            (r"禁止.{0,40}(自拼裸|自行拼装|自拼).{0,30}(cmake|ninja|msbuild|ctest|产品构建链)", "coding 须明确禁止自拼裸产品构建链"),
        ]:
            if not re.search(pat, ctext):
                reporter.error("CSB090", f"coding 统一构建入口契约缺失：{name}", str(coding_path))
        _scan_reverse(coding_path, ctext)

    # ---- validation SKILL.md ----
    if not validation_path.is_file():
        reporter.error("CSB090", "validation SKILL.md 缺失检测目标", str(validation_path))
    else:
        vtext = validation_path.read_text(encoding="utf-8")
        for pat, name in [
            (r"build\.cmd", "validation 须以 build.cmd 为编译级验证证据来源"),
            (r"provenance|证据来源|build_evidence_provenance", "validation 须含构建证据来源 provenance 条款"),
            (r"窄例外", "validation 须声明裸 CMake/Ninja/CTest 仅窄例外"),
            (r"不得替代产品构建 PASS|不得替代.*PASS|不得.*替代.*产品构建", "validation 须声明裸命令不得替代产品构建 PASS"),
        ]:
            if not re.search(pat, vtext, re.IGNORECASE):
                reporter.error("CSB090", f"validation 构建证据来源契约缺失：{name}", str(validation_path))
        _scan_reverse(validation_path, vtext)

    # ---- code-review SKILL.md ----
    if not review_path.is_file():
        reporter.error("CSB090", "code-review SKILL.md 缺失检测目标", str(review_path))
    else:
        rctext = review_path.read_text(encoding="utf-8")
        for pat, name in [
            (r"构建证据来源|build\.cmd", "code-review 须含构建证据来源专项"),
            (r"统一入口", "code-review 须检查验证证据来自统一入口"),
            (r"裸.{0,20}(cmake|ninja|msbuild|ctest|make)", "code-review 须覆盖裸构建命令作为证据的否定项"),
            (r"build\.cmake.{0,20}窄例外|窄例外授权", "code-review 须要求裸命令证据有 build.cmake 窄例外授权"),
        ]:
            if not re.search(pat, rctext, re.IGNORECASE):
                reporter.error("CSB090", f"code-review 构建证据来源契约缺失：{name}", str(review_path))
        _scan_reverse(review_path, rctext)


def check(root: Path) -> Reporter:
    reporter = Reporter()
    try:
        paths = _matrix1_exists_active_path(root, reporter)
        metadata = _matrix2_metadata_matches(paths, reporter)
    except RegistryError as exc:
        reporter.error("CSB000", str(exc), ".agents/registry.json")
        return reporter
    _matrix3_unique_ownership_produces(paths, metadata, reporter)
    _matrix4_sections(paths, reporter)
    _matrix5_8_ownership_edges(paths, reporter)
    _matrix7_coding_no_fixed_command(paths, reporter)
    _matrix8_validation_four_state(paths, reporter)
    _matrix_risk_proportional_validation(root, reporter)
    _matrix_build_entry_gate(root, reporter)
    _matrix9_handoff_edges(paths, reporter)
    _matrix10_redirects(root, reporter)
    _matrix11_registry_frozen(root, reporter)
    _matrix12_profile_uniqueness(root, reporter)
    _matrix13_8_scenarios(root, reporter)
    deltas = _matrix15_bytes_delta(paths, reporter)
    for skill_id, (base, current) in sorted(deltas.items()):
        reporter.info(
            "CSB032", f"{skill_id} base={base} head={current} delta={current - base}",
            f".agents/skills/{skill_id}/SKILL.md",
        )
    return reporter


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Check Core Skill contract boundaries (Issue #1303 R1..R6)")
    parser.add_argument("--repo-root", type=Path, default=Path.cwd())
    args = parser.parse_args(argv)
    reporter = check(args.repo_root.resolve())
    reporter.emit()
    return reporter.exit_code()


if __name__ == "__main__":
    raise SystemExit(main())
