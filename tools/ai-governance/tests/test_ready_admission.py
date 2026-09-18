"""Focused tests for the Ready Admission Gate (TD19-WBS08-01, Issue #2338).

Acceptance matrix 1..8 over a PRODUCTION-SHAPED Project GraphQL fixture (the
exact query/response shape produced by ``gh api graphql`` for Project #2),
plus the #2338-shaped Owner expectation parser. Fail-closed semantics are
asserted for every matrix BLOCK case.
"""
from __future__ import annotations

import json
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools" / "ai-governance"))

from agent_governance.ready_admission import (  # noqa: E402
    GATE_OK,
    GATE161,
    GATE162,
    GATE163,
    GATE164,
    GATE165,
    GATE166,
    GATE167,
    GATE168,
    ExpectedAdmission,
    ProjectAdmissionFacts,
    ReadyAdmissionError,
    collect_project_admission,
    evaluate_ready_admission,
    parse_expected_from_issue,
)

ISSUE_2338 = 2338

# The exact #2338 Owner-fact shape (trimmed body, same line markers).
_BODY_2338 = (
    "Parent WBS: #1449 `TD-19 WBS-08 Coding Agent 开发约束模板`\n"
    "Owner Authority: #1449 comment `5446687167`\n"
    "Product Stage: `V0.0`\n"
    "Product Version: `V0.0.0.0`\n"
    "Work Type: AtomicTask\n"
    "Owner Gate: approved\n"
    "## Work Goal\n"
    "Work Goal ID: `TD19-WBS08-01-PROJECT-READY-ADMISSION-01`\n"
    '<!-- huayan-execution:v1 -->\n'
    "```json\n"
    "{\n"
    '  "huayan_execution": {\n'
    '    "schema_version": 1,\n'
    '    "kind": "execution-package",\n'
    '    "package_id": "TD19-WBS08-01-PROJECT-READY-ADMISSION",\n'
    '    "work_goal_id": "TD19-WBS08-01-PROJECT-READY-ADMISSION-01",\n'
    '    "state": "ready",\n'
    '    "priority": "P0",\n'
    '    "queue_order": 0,\n'
    '    "executor_profile": "local-senior-dev",\n'
    '    "route": "governance.agent-assets",\n'
    '    "ordered_children": [2338],\n'
    '    "dependencies": {"issues": [2333], "prs": [2337]},\n'
    '    "base_policy": "remote-main-at-claim",\n'
    '    "owner_gate": "approved",\n'
    '    "max_rounds": 2,\n'
    '    "planned_exit": "completed"\n'
    "  }\n"
    "}\n"
    "```\n"
)


def _expected(**kw) -> ExpectedAdmission:
    base = dict(
        issue=ISSUE_2338, work_type="AtomicTask", product_stage="V0.0",
        product_version="V0.0.0.0", parent_wbs_number=1449,
        owner_gate="approved", package_state="ready",
    )
    base.update(kw)
    return ExpectedAdmission(**base)


def _facts(**kw) -> ProjectAdmissionFacts:
    base = dict(
        issue=ISSUE_2338, project_number=2, item_count=1,
        work_type="AtomicTask", product_stage="V0.0",
        product_version="V0.0.0.0", parent_issue=1449, parent_item_count=1,
        github_parent_number=1449,
    )
    base.update(kw)
    return ProjectAdmissionFacts(**base)


# ---------------------------------------------------------------------------
# Owner expectation parsing (production body shape)
# ---------------------------------------------------------------------------
def test_parse_expected_from_2338_shape() -> None:
    exp = parse_expected_from_issue(
        {"number": ISSUE_2338, "body": _BODY_2338})
    assert exp.work_type == "AtomicTask"
    assert exp.product_stage == "V0.0"
    assert exp.product_version == "V0.0.0.0"
    assert exp.parent_wbs_number == 1449
    assert exp.owner_gate == "approved"
    assert exp.package_state == "ready"


def test_parse_missing_facts_fail_closed() -> None:
    body = _BODY_2338.replace("Work Type: AtomicTask\n", "")
    with pytest.raises(ReadyAdmissionError) as excinfo:
        parse_expected_from_issue({"number": ISSUE_2338, "body": body})
    assert "Work Type" in str(excinfo.value)


# ---------------------------------------------------------------------------
# Production-shaped GraphQL fixture (exact gh api graphql response shape,
# issue-side projectItems with aliased per-field values)
# ---------------------------------------------------------------------------
def _payload(issue_items: list[dict], parent_items: list[dict],
             github_parent: int | None = 1449) -> str:
    i1: dict = {"projectItems": {"nodes": issue_items}}
    if github_parent is not None:
        i1["parent"] = {"number": github_parent}
    return json.dumps({"data": {"repository": {
        "i1": i1,
        "i2": {"projectItems": {"nodes": parent_items}},
    }}})


def _item(project_number: int, fields: dict[str, str]) -> dict:
    """Production shape: aliased per-field value nodes (w/s/v)."""
    aliases = {"WorkType": "w", "ProductStage": "s", "产品版本": "v"}
    node: dict = {"project": {"number": project_number}}
    for key, value in fields.items():
        node[aliases[key]] = {"name": value}
    return node


_MATCHING_FIELDS = {
    "WorkType": "AtomicTask",
    "ProductStage": "V0.0",
    "产品版本": "V0.0.0.0",
}
_KW = dict(parent_issue=1449, repo="skawu/huayan")


def _collector(payload: str | None = None, fail: bool = False):
    def gh(cmd):
        if fail:
            return 1, "", "network unreachable (injected)"
        assert any("graphql" in str(part) for part in cmd), cmd
        return 0, payload if payload is not None else _payload(
            [_item(2, _MATCHING_FIELDS)], [_item(2, {})]), ""
    return gh


def test_collector_reads_production_shape() -> None:
    facts = collect_project_admission(
        ISSUE_2338, 2, gh_cmd=_collector(), **_KW)
    assert facts.item_count == 1
    assert facts.work_type == "AtomicTask"
    assert facts.product_stage == "V0.0"
    assert facts.product_version == "V0.0.0.0"
    assert facts.parent_issue == 1449
    assert facts.parent_item_count == 1
    # #2338 B2: the canonical GitHub native parent is part of the facts.
    assert facts.github_parent_number == 1449


def test_collector_ignores_other_projects() -> None:
    payload = _payload(
        [_item(2, _MATCHING_FIELDS), _item(7, {})],
        [_item(2, {})])
    facts = collect_project_admission(
        ISSUE_2338, 2, gh_cmd=_collector(payload), **_KW)
    assert facts.item_count == 1


def test_collector_transport_failure_raises() -> None:
    with pytest.raises(ReadyAdmissionError):
        collect_project_admission(ISSUE_2338, 2, gh_cmd=_collector(fail=True),
                                  **_KW)


def test_collector_graphql_errors_raise() -> None:
    payload = json.dumps({"errors": [{"message": "parent not found"}]})
    with pytest.raises(ReadyAdmissionError):
        collect_project_admission(ISSUE_2338, 2, gh_cmd=_collector(payload),
                                  **_KW)


def test_collector_repo_payload_unreadable_raises() -> None:
    with pytest.raises(ReadyAdmissionError):
        collect_project_admission(
            ISSUE_2338, 2,
            gh_cmd=lambda cmd: (0, json.dumps({"data": {}}), ""), **_KW)


# ---------------------------------------------------------------------------
# Acceptance matrix
# ---------------------------------------------------------------------------
def test_matrix1_admission_pass() -> None:
    d = evaluate_ready_admission(_facts(), _expected())
    assert d["ok"] and d["code"] == GATE_OK
    assert d["evidence"]["facts"]["item_count"] == 1


def test_matrix2_missing_from_project_blocks() -> None:
    d = evaluate_ready_admission(
        _facts(item_count=0, work_type=None, product_stage=None,
               product_version=None, parent_item_count=0),
        _expected())
    assert not d["ok"] and d["code"] == GATE162


def test_matrix3_duplicate_items_block() -> None:
    d = evaluate_ready_admission(_facts(item_count=2), _expected())
    assert not d["ok"] and d["code"] == GATE163


def test_matrix4_version_stage_mismatch_blocks() -> None:
    d = evaluate_ready_admission(
        _facts(product_version="V0.7.0"), _expected())
    assert not d["ok"] and d["code"] == GATE164
    d2 = evaluate_ready_admission(
        _facts(product_stage="V0.7"), _expected())
    assert not d2["ok"] and d2["code"] == GATE164


def test_matrix5_parent_ambiguity_blocks() -> None:
    d = evaluate_ready_admission(_facts(parent_item_count=0), _expected())
    assert not d["ok"] and d["code"] == GATE166
    d2 = evaluate_ready_admission(
        _facts(parent_issue=999), _expected())
    assert not d2["ok"] and d2["code"] == GATE166


def test_b2_native_parent_mismatch_blocks() -> None:
    """B2: Project presence of #1449 does NOT prove the live hierarchy.

    An orphan (native parent null) or mis-parented item must BLOCK even
    though the Owner text and the Project admission both say #1449.
    """
    orphan = _facts(github_parent_number=None)
    d = evaluate_ready_admission(orphan, _expected())
    assert not d["ok"] and d["code"] == GATE166
    misparented = _facts(github_parent_number=2337)
    d2 = evaluate_ready_admission(misparented, _expected())
    assert not d2["ok"] and d2["code"] == GATE166
    # Exact equality passes.
    d3 = evaluate_ready_admission(
        _facts(github_parent_number=1449), _expected())
    assert d3["ok"] and d3["code"] == GATE_OK


def test_b2_collector_reads_native_parent() -> None:
    payload = _payload([_item(2, _MATCHING_FIELDS)], [_item(2, {})],
                       github_parent=None)
    facts = collect_project_admission(
        ISSUE_2338, 2, gh_cmd=_collector(payload), **_KW)
    assert facts.github_parent_number is None


def test_matrix6_missing_facts_block() -> None:
    d = evaluate_ready_admission(None, _expected())
    assert not d["ok"] and d["code"] == GATE161


def test_matrix7_chat_only_never_executable() -> None:
    """A package not in the Project is BLOCKed regardless of chat claims."""
    orphan = _facts(item_count=0, work_type=None, product_stage=None,
                    product_version=None, parent_item_count=0)
    d = evaluate_ready_admission(orphan, _expected())
    assert not d["ok"] and d["code"] == GATE162


def test_work_type_mismatch_blocks() -> None:
    d = evaluate_ready_admission(
        _facts(work_type="Epic"), _expected())
    assert not d["ok"] and d["code"] == GATE165


def test_gate167_ready_with_unapproved_gate_contradiction() -> None:
    d = evaluate_ready_admission(
        _facts(), _expected(owner_gate="pending", package_state="ready"))
    assert not d["ok"] and d["code"] == GATE167


def test_gate168_non_ready_state_never_promoted() -> None:
    for state in ("defined", "backlog", "deferred", "blocked"):
        d = evaluate_ready_admission(
            _facts(), _expected(package_state=state))
        assert not d["ok"] and d["code"] == GATE168, state


def test_matrix8_collector_is_readonly_no_mutation_calls() -> None:
    """The gate must issue ONLY graphql reads (no Project mutations)."""
    calls: list[list[str]] = []

    def gh(cmd):
        calls.append(list(cmd))
        return 0, _payload([_item(2, _MATCHING_FIELDS)],
                           [_item(2, {})]), ""

    collect_project_admission(ISSUE_2338, 2, gh_cmd=gh, **_KW)
    assert len(calls) == 1
    assert calls[0][:3] == ["gh", "api", "graphql"]
    joined = " ".join(calls[0])
    for forbidden in ("addProjectV2Item", "updateProjectV2Item",
                      "deleteProjectV2Item"):
        assert forbidden not in joined
