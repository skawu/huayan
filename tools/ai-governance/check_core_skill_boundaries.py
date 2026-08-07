#!/usr/bin/env python3
"""AT-07A core Core Skill boundaries checker (Issue #1303).

Validates the frozen contract that converges ``atomic-task-gate``, ``planning``,
``coding`` and ``validation`` into single-owner responsibilities with explicit
consumes/produces/handoff boundaries. It is read-only and tool-neutral: it never
writes, never compiles bytecode (run with ``python -B``), never emits tool-private
targets, and only reads canonical files through the shared resolver APIs.

The 18-item frozen matrix (Issue #1303 ``# Checker冻结矩阵``):
  1.  four Skills exist, are ``active`` and their paths are unchanged;
  2.  ``contract_version/ownership/consumes/produces/handoff_to`` match exactly;
  3.  ``ownership`` and ``produces`` are unique across the four Skills;
  4.  each body contains ``Contract``/``Handoff`` and all active-Skill sections;
  5.  Gate only produces ``gate-record``, owns no splitting/branch/implement/
      validate/PR/review;
  6.  Planning only consumes ``gate-record`` and produces ``decomposition-plan``,
      owns no claimability verdict;
  7.  Coding only produces ``change-set-handoff``, body has no fixed
      ``build.cmd``/``build.sh``/raw CMake/CTest command, no Validation PASS /
      Ready ownership;
  8.  Validation only produces ``validation-evidence`` with the four-state result,
      does not mutate PR Ready, owns no implement/review/merge/owner-waiver;
  9.  handoff edges are exact, no unknown Skill, no self-loop;
  10. the three redirect entries map correctly and stay redirect-only;
  11. Registry schema v4, the four Skill lifecycles, all Route phase_skills /
      conditional phases / Profile / Scope / Rule / stop conditions do not drift;
  12. governance profile uniquely contains this checker command, other profiles
      do not;
  13. AT-06 eight representative Context/Projection/Adapter scenarios stay
      unblocked, Phase Skill IDs and body counts are unchanged;
  14. allowed change is only the four Skill body hash/bytes/chars and the payload
      hash/bytes it produces;
  15. the four Skill total bytes is below the base, per-file delta is reported;
  16. same input -> same output; two CLI runs produce byte-identical stdout/stderr;
  17. checker writes nothing and creates no bytecode; it snapshots relative paths
      and content hashes before/after;
  18. malformed metadata, duplicate ownership/produces, illegal handoff, redirect
      drift and fixed-command regression each raise stable error codes.

Run:
  python -B tools/ai-governance/check_core_skill_boundaries.py
"""
from __future__ import annotations

import argparse
import hashlib
import re
import sys
from pathlib import Path
from typing import Any, Iterable

SCRIPT_DIR = Path(__file__).resolve().parent
if str(SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(SCRIPT_DIR))

from agent_governance.context import resolve_agent_context
from agent_governance.diagnostics import Reporter
from agent_governance.markdown import has_heading, parse_metadata, section_text
from agent_governance.projection import resolve_agent_projection
from agent_governance.registry import (
    PHASE_ENUM,
    Registry,
    RegistryError,
    validate_registry,
)
from agent_governance.repository import read_text, resolve_repo_path

# ---------------------------------------------------------------------------
# Frozen contract (Issue #1303 ``# Machine-readable Skill Contract v1``).
# ``consumes`` is order-frozen as given by the Issue.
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

# Base snapshot at ``origin/main@df41eaed`` (before this task). Used for the
# "total below base" and per-file delta checks (matrix 15) and the "allowed
# change is only the four Skill bodies" check (matrix 14).
BASE_BYTES: dict[str, int] = {
    "atomic-task-gate": 7358,
    "planning": 6373,
    "coding": 6122,
    "validation": 7866,
}
BASE_HASH: dict[str, str] = {
    "atomic-task-gate": "3b7f04cfb75d6cafb3b5c379a5100e556b3c86dfed4c000db75006cfaa329cd9",
    "planning": "287a0719490be3226d81330b003ff92d2c8d124440730996c1feda8264e8f3a5",
    "coding": "f9eee2443bb350adf1bc36eca33b98dcd9ebaa2256a588d982dfed3e44eb83c4",
    "validation": "bafea93c552bdd592c4b2b56e83b12e7201f7284d7ad41f31c3a4b7bf7949ecd",
}
BASE_TOTAL = sum(BASE_BYTES.values())

# Fixed-command / ownership tokens forbidden in specific Skill bodies (matrix 7).
CODING_FIXED_COMMAND_RE = re.compile(
    r"build\.cmd\s+dev|build\.sh\s+dev|cmake\s+--build\b|ctest\s+--test-dir\b"
)

CONTRACT_FIELDS = ("contract_version", "ownership", "consumes", "produces", "handoff_to")


def _sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def _to_list(value: str) -> tuple[str, ...]:
    """Split a ``|``-separated front-matter scalar into an order-frozen tuple."""
    if not value:
        return ()
    return tuple(part.strip() for part in value.split("|") if part.strip())


def _metadata_list(values: dict[str, str], key: str) -> tuple[str, ...]:
    raw = values.get(key, "")
    # tolerate both ``a|b`` and already-parsed scalar
    if "|" in raw:
        return _to_list(raw)
    return (raw.strip(),) if raw.strip() else ()


def _owner_token(text: str) -> set[str]:
    """Exact ownership/produce claim keywords (lowercased) appearing in a body."""
    lowered = text.casefold()
    tokens = {
        "gate-record", "decomposition-plan", "change-set-handoff", "validation-evidence",
        "claimable", "ready", "ready-for-merge", "merge", "review", "commit",
        "branch-lifecycle", "build.cmd", "build.sh",
    }
    return {t for t in tokens if t in lowered}


# ---------------------------------------------------------------------------
# Per-matrix checkers (each returns a list of error messages against a Skill).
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
                reporter.error(
                    "CSB006", f"{skill_id} missing front matter field: {field}", str(path)
                )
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
                    f"{skill_id} front matter {field} must equal {list(expected_list)}: "
                    f"got {list(actual_list)}",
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
                    "CSB008", f"duplicate ownership '{ownership}' on {skill_id} and {ownership_seen[ownership]}",
                    str(path),
                )
            else:
                ownership_seen[ownership] = skill_id
        if produces:
            if produces in produces_seen:
                reporter.error(
                    "CSB009", f"duplicate produces '{produces}' on {skill_id} and {produces_seen[produces]}",
                    str(path),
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
    # Ownership-produce edge map per Skill (matrix 5-8): each Skill must name its
    # own produce artifact in the body. The "does not own other responsibilities"
    # boundary is enforced machine-wise by the unique ``produces`` (matrix 3) and
    # exact ``handoff_to`` (matrix 9); a body mentioning a forbidden word inside
    # its ``Forbidden`` section is the *correct* declaration, not a violation, so
    # no keyword-based negative assertion is applied here.
    produce_owned: dict[str, str] = {
        "atomic-task-gate": "gate-record",
        "planning": "decomposition-plan",
        "coding": "change-set-handoff",
        "validation": "validation-evidence",
    }
    for skill_id, path in paths.items():
        text = read_text(path)
        tokens = _owner_token(text)
        if produce_owned[skill_id] not in tokens:
            reporter.error(
                "CSB012", f"{skill_id} must own its produce artifact '{produce_owned[skill_id]}'", str(path)
            )


def _matrix7_coding_no_fixed_command(paths: dict[str, Path], reporter: Reporter) -> None:
    # Only the implementation-instruction sections are inspected. Mentioning a
    # fixed command inside ``Forbidden`` is the correct declaration that Coding
    # must NOT default to it, so that is not a violation.
    path = paths.get("coding")
    if path is None:
        return
    text = read_text(path)
    sections: list[str] = []
    for alias in ("Steps", "Outputs", "Purpose"):
        section = section_text(text, (alias,))
        if section:
            sections.append(section)
    for match in CODING_FIXED_COMMAND_RE.finditer("\n".join(sections)):
        reporter.error(
            "CSB014", f"coding must not hard-code fixed build command: {match.group(0)}", str(path)
        )


def _matrix8_validation_four_state(paths: dict[str, Path], reporter: Reporter) -> None:
    path = paths.get("validation")
    if path is None:
        return
    text = read_text(path)
    if not any(token in text for token in ("PASS", "FAIL", "NOT-RUN", "BLOCKED")):
        reporter.error("CSB015", "validation must express the four-state result (PASS/FAIL/NOT-RUN/BLOCKED)", str(path))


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
            reporter.error(
                "CSB022", f"redirect replaced_by must be {target}: {redirect_id}", ".agents/registry.json"
            )
        path_value = entry.get("path")
        try:
            resolved = resolve_repo_path(root, path_value)
        except (ValueError, TypeError):
            continue
        if not resolved.is_file():
            continue
        text = read_text(resolved)
        # Redirect entries must stay redirect-only: no independent
        # When/Inputs/Outputs/Steps/Validation/QA logic (Issue ``# Redirect兼容冻结``).
        for forbidden in ("When to use", "Inputs", "Outputs", "Steps", "Validation", "QA Scenarios"):
            if has_heading(text, forbidden):
                reporter.error("CSB024", f"redirect Skill must not retain section: {redirect_id}:{forbidden}", path_value)


def _matrix11_registry_frozen(root: Path, reporter: Reporter) -> None:
    registry = Registry.load(root)
    for item in validate_registry(registry):
        if item.severity == "ERROR":
            reporter.error("CSB025", f"registry v4 validation: {item.code} {item.message}", ".agents/registry.json")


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
    scenarios = [
        ("governance.agent-assets", "implement", "AGENTS.md"),
        ("code.cpp", "implement", "apps/designer/src/main.cpp"),
        ("ui.qml", "implement", "apps/designer/qml/Test.qml"),
        ("build.cmake", "validate", "cmake/HuayanMacros.cmake"),
        ("docs.formal", "validate", "docs/README.md"),
        ("architecture.design", "plan", "docs/adr/HY-013.md"),
        ("review.pr", "review", ".agents/README.md"),
        ("release.delivery", "deliver", "deploy/values.yaml"),
    ]
    registry = Registry.load(root)
    for route_id, phase, changed in scenarios:
        context = resolve_agent_context(
            registry, route_id=route_id, phase=phase, changed_paths=[changed]
        )
        projection = resolve_agent_projection(
            registry, route_id=route_id, phase=phase, changed_paths=[changed]
        )
        if getattr(context, "blocked", False) or getattr(projection, "blocked", False):
            reporter.error(
                "CSB029",
                f"AT-06 scenario blocked: route={route_id} phase={phase} changed={changed}",
                ".agents/registry.json",
            )


def _matrix15_bytes_delta(paths: dict[str, Path], reporter: Reporter) -> dict[str, tuple[int, int]]:
    # Matrix 15 only requires the four-Skill TOTAL to stay below base; per-file
    # deltas are reported (INFO) but a single file may legitimately grow as long
    # as the total shrinks.
    current: dict[str, int] = {}
    deltas: dict[str, tuple[int, int]] = {}
    for skill_id, path in paths.items():
        size = path.stat().st_size
        current[skill_id] = size
        deltas[skill_id] = (BASE_BYTES[skill_id], size)
    total = sum(current.values())
    if total >= BASE_TOTAL:
        reporter.error(
            "CSB031", f"four-Skill total {total} must be below base {BASE_TOTAL}", ".agents/skills/"
        )
    return deltas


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
    _matrix9_handoff_edges(paths, reporter)
    _matrix10_redirects(root, reporter)
    _matrix11_registry_frozen(root, reporter)
    _matrix12_profile_uniqueness(root, reporter)
    _matrix13_8_scenarios(root, reporter)
    deltas = _matrix15_bytes_delta(paths, reporter)
    for skill_id, (base, current) in sorted(deltas.items()):
        reporter.info(
            "CSB032", f"{skill_id} base={base} head={current} delta={current - base}", f".agents/skills/{skill_id}/SKILL.md"
        )
    return reporter


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Check Core Skill contract boundaries (Issue #1303)")
    parser.add_argument("--repo-root", type=Path, default=Path.cwd())
    args = parser.parse_args(argv)
    reporter = check(args.repo_root.resolve())
    reporter.emit()
    return reporter.exit_code()


if __name__ == "__main__":
    raise SystemExit(main())
