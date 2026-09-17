"""Ready Admission Gate (TD19-WBS08-01, Issue #2338).

Fail-closed machine gate: a ``state=ready`` execution package may only enter
normal execution when it is MECHANICALLY proven to be admitted to the
canonical Project (`Huayan 产品开发`, Project #2) exactly once with matching
Owner-defined facts (Work Type / Product Stage / Product Version / Parent
WBS relation). ``state=ready`` alone is NEVER sufficient (Frozen C).

Design invariants:

* Chat is not a task database (Frozen A): admission facts come from the
  canonical GitHub Project via ``gh api graphql`` — never from chat text,
  local state, or caller self-report.
* Fail-closed (Frozen C): missing / duplicate / ambiguous admission blocks
  with a deterministic reason; backlog/defined/deferred/blocked/pending can
  never become Ready through this gate.
* Owner/Agent separation (Frozen D): this module only READS Project facts
  and compares them against the Owner facts recorded in the Issue; it never
  invents version/WBS semantics and never mutates the Project here.
* Single-framework: reads reuse the SAME ``gh`` authority channel as the
  Ready Queue resolver; no second Project, task DB, or scheduler.

Stable gate codes (161..168 band reserved; never reused):

* GATE161 -- Project admission facts unreadable (query failure/ambiguous shape)
* GATE162 -- Issue missing from canonical Project
* GATE163 -- duplicate Project items for one Issue
* GATE164 -- Product Stage / Product Version mismatch
* GATE165 -- Work Type mismatch
* GATE166 -- Parent WBS relation ambiguous
* GATE167 -- Owner Gate authority mismatch (expected != canonical approval)
* GATE168 -- package state not ``ready`` (never promote from any other state)
"""
from __future__ import annotations

import json
import re
from dataclasses import dataclass
from typing import Any, Callable, Sequence

try:  # canonical package form (production consumers)
    from agent_governance import repository_profile
except ImportError:  # bare-module form (existing test harness)
    import repository_profile  # type: ignore[no-redef]

GATE_OK = "GATE0"
GATE161 = "GATE161"
GATE162 = "GATE162"
GATE163 = "GATE163"
GATE164 = "GATE164"
GATE165 = "GATE165"
GATE166 = "GATE166"
GATE167 = "GATE167"
GATE168 = "GATE168"

# Default Project field titles (LIVE Project #2 schema, probed 2026-08-28:
# WorkType / ProductStage are single-select; 产品版本 is a text field; option
# values stay English). Callers may override.
FIELD_WORK_TYPE = "WorkType"
FIELD_PRODUCT_STAGE = "ProductStage"
FIELD_PRODUCT_VERSION = "产品版本"

_GRAPHQL_QUERY = (
    "query($owner: String!, $repo: String!, $issue: Int!, $parent: Int!, "
    "$f1: String!, $f2: String!, $f3: String!) { "
    "repository(owner: $owner, name: $repo) { "
    "i1: issue(number: $issue) { "
    "parent { number } "
    "projectItems(first: 10) { nodes { "
    "project { number } "
    "w: fieldValueByName(name: $f1) { "
    "... on ProjectV2ItemFieldSingleSelectValue { name } "
    "... on ProjectV2ItemFieldTextValue { text } } "
    "s: fieldValueByName(name: $f2) { "
    "... on ProjectV2ItemFieldSingleSelectValue { name } "
    "... on ProjectV2ItemFieldTextValue { text } } "
    "v: fieldValueByName(name: $f3) { "
    "... on ProjectV2ItemFieldSingleSelectValue { name } "
    "... on ProjectV2ItemFieldTextValue { text } } } } } "
    "i2: issue(number: $parent) { "
    "projectItems(first: 10) { nodes { project { number } } } } } }"
)


class ReadyAdmissionError(Exception):
    """Raised when mechanical admission fact collection fails (fail-closed)."""


@dataclass(frozen=True)
class ProjectAdmissionFacts:
    """Mechanically collected Project admission facts (never self-report)."""

    issue: int
    project_number: int
    item_count: int
    work_type: str | None
    product_stage: str | None
    product_version: str | None
    parent_issue: int | None
    parent_item_count: int
    # #2338 B2: the CANONICAL GitHub native parent (sub-issue relation) read
    # from the Issue itself. A text "Parent WBS: #N" declaration plus Project
    # presence of #N is NOT sufficient — the live hierarchy must equal it.
    github_parent_number: int | None = None

    def as_dict(self) -> dict[str, Any]:
        return {
            "issue": self.issue,
            "project_number": self.project_number,
            "item_count": self.item_count,
            "work_type": self.work_type,
            "product_stage": self.product_stage,
            "product_version": self.product_version,
            "parent_issue": self.parent_issue,
            "parent_item_count": self.parent_item_count,
            "github_parent_number": self.github_parent_number,
        }


@dataclass(frozen=True)
class ExpectedAdmission:
    """Owner-defined expectations, taken ONLY from canonical Issue facts."""

    issue: int
    work_type: str
    product_stage: str
    product_version: str
    parent_wbs_number: int
    owner_gate: str
    package_state: str


def parse_expected_from_issue(issue_data: dict) -> ExpectedAdmission:
    """Parse Owner expectations from the canonical Issue body (production shape).

    The #2338-shaped body carries ``Work Type: ...`` / ``Product Stage: ...``
    / ``Product Version: ...`` / ``Parent WBS: #NNNN ...`` / ``Owner Gate:
    ...`` lines plus a ``huayan_execution`` block whose ``state`` is the
    package state. Missing facts raise (fail-closed) — never guessed.
    """
    body = issue_data.get("body") or ""
    if not isinstance(body, str):
        raise ReadyAdmissionError("issue body unreadable")

    def _line_value(marker: str) -> str | None:
        for line in body.splitlines():
            stripped = line.strip().lstrip("-").strip()
            if stripped.startswith(marker):
                rest = stripped[len(marker):].strip()
                # Values may be wrapped in backticks in the body.
                return rest.strip("`") or None
        return None

    work_type = _line_value("Work Type:")
    product_stage = _line_value("Product Stage:")
    product_version = _line_value("Product Version:")
    owner_gate = _line_value("Owner Gate:")

    parent: int | None = None
    for line in body.splitlines():
        stripped = line.strip()
        if stripped.startswith("Parent WBS:"):
            digits = re.findall(r"#?(\d+)", stripped)
            if digits:
                parent = int(digits[0])
            break

    state: str | None = None
    carrier_keys = repository_profile.execution_carrier_keys()
    for carrier_key in carrier_keys:
        marker = '"' + carrier_key + '"'
        pos = body.find(marker)
        if pos < 0:
            continue
        start = body.find("{", pos)
        if start < 0:
            continue
        depth = 0
        for idx in range(start, len(body)):
            if body[idx] == "{":
                depth += 1
            elif body[idx] == "}":
                depth -= 1
                if depth == 0:
                    try:
                        block = json.loads(body[start:idx + 1])
                    except json.JSONDecodeError:
                        break
                    # Accept either the carrier wrapper or its inner object.
                    inner = block.get(carrier_key)
                    if isinstance(inner, dict):
                        state = inner.get("state")
                    elif isinstance(block.get("state"), str):
                        state = block.get("state")
                    break
        if state is not None:
            break

    missing = [name for name, value in (
        ("Work Type", work_type), ("Product Stage", product_stage),
        ("Product Version", product_version), ("Owner Gate", owner_gate),
        ("Parent WBS", parent), ("package state", state),
    ) if value in (None, "")]
    if missing:
        raise ReadyAdmissionError(
            "missing Owner expectation facts: " + ", ".join(missing))

    return ExpectedAdmission(
        issue=int(issue_data["number"]),
        work_type=str(work_type).strip(),
        product_stage=str(product_stage).strip(),
        product_version=str(product_version).strip(),
        parent_wbs_number=int(parent),
        owner_gate=str(owner_gate).strip(),
        package_state=str(state).strip(),
    )


def collect_project_admission(
    issue: int,
    project_number: int,
    *,
    parent_issue: int | None = None,
    repo: str | None = None,
    gh_cmd: Callable[[Sequence[str]], tuple[int, str, str]] | None = None,
    owner: str | None = None,
    owner_kind: str = "user",
    field_titles: dict[str, str] | None = None,
) -> ProjectAdmissionFacts:
    """Collect admission facts from canonical GitHub surfaces via GraphQL.

    Reads from the ISSUE side (``repository.issue.projectItems``) so the
    exactly-once check is precise regardless of Project item pagination, plus
    the Parent WBS Issue's own Project presence. Any transport / shape failure
    raises ``ReadyAdmissionError`` (fail-closed).
    """
    if gh_cmd is None:
        raise ReadyAdmissionError("gh_cmd is required (no implicit network)")
    # #2687 R2: identity is resolved from the single governance profile when the
    # caller does not inject it; no Huayan literal is embedded here.
    profile = repository_profile.resolve_profile(repository=repo)
    repo = profile.repository
    if owner is None:
        owner = profile.owner
    profile_fields = getattr(profile, "admission_fields", {})
    titles = {
        "work_type": (field_titles or {}).get(
            "work_type", profile_fields.get("work_type", FIELD_WORK_TYPE)),
        "product_stage": (field_titles or {}).get(
            "product_stage",
            profile_fields.get("product_stage", FIELD_PRODUCT_STAGE)),
        "product_version": (field_titles or {}).get(
            "product_version",
            profile_fields.get("product_version", FIELD_PRODUCT_VERSION)),
    }
    owner_login, _, repo_name = repo.partition("/")
    parent = parent_issue if parent_issue is not None else issue
    query = _GRAPHQL_QUERY
    rc, out, err = gh_cmd([
        "gh", "api", "graphql",
        "-f", f"query={query}",
        "-f", f"owner={owner_login}",
        "-f", f"repo={repo_name}",
        "-F", f"issue={issue}",
        "-F", f"parent={parent}",
        "-f", f"f1={titles['work_type']}",
        "-f", f"f2={titles['product_stage']}",
        "-f", f"f3={titles['product_version']}",
    ])
    if rc != 0:
        raise ReadyAdmissionError(
            f"project graphql read failed: {(err or out or 'gh failed').strip()}")
    try:
        data = json.loads(out)
    except json.JSONDecodeError as exc:
        raise ReadyAdmissionError(f"project graphql invalid JSON: {exc}") from exc
    if isinstance(data, dict) and data.get("errors"):
        # e.g. parent issue not found -> the relation is ambiguous, not PASS.
        raise ReadyAdmissionError(
            "project graphql errors: " + json.dumps(data["errors"],
                                                    ensure_ascii=False))

    repo_node = (data.get("data") or {}).get("repository") \
        if isinstance(data, dict) else None
    if not isinstance(repo_node, dict):
        raise ReadyAdmissionError("repository payload unreadable")

    def _items_of(key: str) -> list[dict]:
        node = repo_node.get(key)
        if not isinstance(node, dict):
            return []
        nodes = (node.get("projectItems") or {}).get("nodes") or []
        return [n for n in nodes if isinstance(n, dict)]

    issue_items = _items_of("i1")
    parent_items = _items_of("i2")

    item_count = 0
    work_type: str | None = None
    stage: str | None = None
    version: str | None = None
    github_parent_number: int | None = None

    def _value(node: dict, alias: str) -> str | None:
        raw = node.get(alias)
        if not isinstance(raw, dict):
            return None
        text = raw.get("name")
        if text is None:
            text = raw.get("text")
        return str(text).strip() if text is not None else None

    i1 = repo_node.get("i1")
    if isinstance(i1, dict):
        parent_node = i1.get("parent")
        if isinstance(parent_node, dict) and isinstance(parent_node.get("number"), int):
            github_parent_number = parent_node["number"]

    for node in issue_items:
        project = node.get("project")
        if not isinstance(project, dict) or project.get("number") != project_number:
            continue
        item_count += 1
        work_type = _value(node, "w") or work_type
        stage = _value(node, "s") or stage
        version = _value(node, "v") or version

    parent_item_count = sum(
        1 for node in parent_items
        if isinstance(node.get("project"), dict)
        and node["project"].get("number") == project_number)

    return ProjectAdmissionFacts(
        issue=issue,
        project_number=project_number,
        item_count=item_count,
        work_type=work_type,
        product_stage=stage,
        product_version=version,
        parent_issue=parent,
        parent_item_count=parent_item_count,
        github_parent_number=github_parent_number,
    )


def _block(code: str, reason: str, evidence: dict) -> dict:
    return {"ok": False, "code": code, "reason": reason, "evidence": evidence}


def evaluate_ready_admission(
    facts: ProjectAdmissionFacts | None,
    expected: ExpectedAdmission,
) -> dict:
    """Pure fail-closed admission decision over collected facts (matrix 1..7)."""
    ev: dict[str, Any] = {
        "issue": expected.issue,
        "project_number": (facts.project_number if facts else None),
        "expected": {
            "work_type": expected.work_type,
            "product_stage": expected.product_stage,
            "product_version": expected.product_version,
            "parent_wbs_number": expected.parent_wbs_number,
            "owner_gate": expected.owner_gate,
            "package_state": expected.package_state,
        },
    }
    if expected.package_state != "ready":
        return _block(
            GATE168,
            f"package state is {expected.package_state!r}; only state=ready "
            "packages are admissible and this gate never promotes a state",
            ev)
    if (expected.owner_gate or "").strip().lower() != "approved":
        return _block(
            GATE167,
            f"Owner Gate authority is {expected.owner_gate!r} while the "
            "package claims state=ready; a not-approved package is never "
            "admissible (contract contradiction, fail-closed)",
            ev)
    if facts is None:
        return _block(
            GATE161,
            "no mechanically collected Project admission facts; refusing to "
            "self-report admission (fail-closed)", ev)

    if facts.item_count == 0:
        return _block(
            GATE162,
            "Issue missing from canonical Project; an orphan package must not "
            "be executed as normal Ready work (admission required)",
            {**ev, "facts": facts.as_dict()})
    if facts.item_count > 1:
        return _block(
            GATE163,
            f"duplicate Project items for Issue #{facts.issue} "
            f"(count={facts.item_count}); admission ambiguous",
            {**ev, "facts": facts.as_dict()})

    if (facts.work_type or "").strip() != expected.work_type:
        return _block(
            GATE165,
            "Work Type mismatch: project="
            f"{facts.work_type!r} expected={expected.work_type!r}",
            {**ev, "facts": facts.as_dict()})

    stage_ok = (facts.product_stage or "").strip() == expected.product_stage
    version_ok = (facts.product_version or "").strip() == expected.product_version
    if not (stage_ok and version_ok):
        return _block(
            GATE164,
            "Product Stage/Version mismatch: "
            f"stage project={facts.product_stage!r} "
            f"expected={expected.product_stage!r}; "
            f"version project={facts.product_version!r} "
            f"expected={expected.product_version!r}",
            {**ev, "facts": facts.as_dict()})

    if facts.parent_item_count < 1:
        return _block(
            GATE166,
            "Parent WBS relation ambiguous: Parent Issue "
            f"#{expected.parent_wbs_number} is not itself admitted to the "
            "canonical Project, so the parent relation is not evidenced; "
            "needs-decision instead of guessing",
            {**ev, "facts": facts.as_dict()})
    if facts.parent_issue != expected.parent_wbs_number:
        return _block(
            GATE166,
            "Parent WBS relation mismatch: collected parent "
            f"#{facts.parent_issue} != expected "
            f"#{expected.parent_wbs_number}",
            {**ev, "facts": facts.as_dict()})
    # #2338 B2: the CANONICAL GitHub native parent (sub-issue relation) must
    # equal the Owner declaration exactly. A text "Parent WBS: #N" plus
    # Project presence of #N alone does NOT prove the task is not an orphan
    # or mis-parented item.
    if facts.github_parent_number != expected.parent_wbs_number:
        return _block(
            GATE166,
            "native parent relation mismatch: GitHub hierarchy parent is "
            f"{facts.github_parent_number!r} but Owner declares "
            f"#{expected.parent_wbs_number}; the task is an orphan or "
            "mis-parented item until the live relation equals the "
            "declaration (needs-decision / mechanical fix, never guessed)",
            {**ev, "facts": facts.as_dict()})

    return {
        "ok": True,
        "code": GATE_OK,
        "reason": ("ready admission PASS: exactly-once Project item with "
                   "matching Work Type / Product Stage / Product Version and "
                   "evidenced Parent WBS relation"),
        "evidence": {**ev, "facts": facts.as_dict()},
    }
