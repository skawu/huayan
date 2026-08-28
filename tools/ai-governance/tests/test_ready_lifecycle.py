"""Focused tests for the Ready Lifecycle & Recovery model (#2279).

Covers the canonical lifecycle transitions (Hard rules R1..R7), the
re-Ready correction-round rules (R6), Ready-selection eligibility (R1/R5),
the fail-closed carrier parsing (Acceptance 7), the recovery scenario matrix
(GitHub-only, R4), and the resolver integration (waiting-review exclusion +
independent package continuity).
"""
from __future__ import annotations

import json
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools" / "ai-governance"))

from agent_governance import ready_lifecycle as rl  # noqa: E402
from agent_governance.ready_lifecycle import (  # noqa: E402
    GATE_OK,
    GATE171,
    GATE172,
    GATE173,
    GATE174,
    GATE175,
    GATE176,
    GATE177,
    GATE178,
    RecoveryFacts,
    LifecycleRecord,
    LifecycleRecordError,
    eligible_for_ready_selection,
    evaluate_lifecycle_transition,
    evaluate_recovery,
    parse_lifecycle,
)


def _record(**kw) -> LifecycleRecord:
    base = dict(
        lifecycle=rl.LC_CLAIMED, correction_round=1, max_rounds=2,
        carrier_issue=2279, active_branch="chore/agent-assets-2279",
        active_pr=None, head_sha=None,
    )
    base.update(kw)
    return LifecycleRecord(**base)


# ---------------------------------------------------------------------------
# Lifecycle transition matrix (R1/R2/R7)
# ---------------------------------------------------------------------------
def test_developer_forward_schedule_legal() -> None:
    for prev, nxt in (
        (rl.LC_READY, rl.LC_CLAIMED),
        (rl.LC_CLAIMED, rl.LC_EXECUTING),
        (rl.LC_EXECUTING, rl.LC_VERIFYING),
        (rl.LC_VERIFYING, rl.LC_WAITING_REVIEW),
    ):
        d = evaluate_lifecycle_transition(prev, nxt, rl.ACTOR_DEVELOPER)
        assert d["ok"], (prev, nxt)


def test_same_agent_restart_allows_claimed_to_claimed() -> None:
    d = evaluate_lifecycle_transition(
        rl.LC_CLAIMED, rl.LC_CLAIMED, rl.ACTOR_DEVELOPER)
    assert d["ok"]


def test_owner_feedback_loop_legal() -> None:
    for prev, nxt in (
        (rl.LC_WAITING_REVIEW, rl.LC_REVIEW_FAILED),
        (rl.LC_REVIEW_FAILED, rl.LC_READY),
        (rl.LC_WAITING_REVIEW, rl.LC_MERGED),
        (rl.LC_MERGED, rl.LC_COMPLETED),
    ):
        d = evaluate_lifecycle_transition(prev, nxt, rl.ACTOR_OWNER)
        assert d["ok"], (prev, nxt)


def test_actor_violation_blocks() -> None:
    d = evaluate_lifecycle_transition(
        rl.LC_WAITING_REVIEW, rl.LC_REVIEW_FAILED, rl.ACTOR_DEVELOPER)
    assert not d["ok"] and d["code"] == GATE171
    d2 = evaluate_lifecycle_transition(
        rl.LC_WAITING_REVIEW, rl.LC_MERGED, rl.ACTOR_DEVELOPER)
    assert not d2["ok"] and d2["code"] == GATE171
    # Developer can never self-merge (R7).
    d3 = evaluate_lifecycle_transition(
        rl.LC_MERGED, rl.LC_COMPLETED, rl.ACTOR_DEVELOPER)
    assert not d3["ok"] and d3["code"] == GATE171


def test_illegal_transition_blocks() -> None:
    d = evaluate_lifecycle_transition(
        rl.LC_READY, rl.LC_WAITING_REVIEW, rl.ACTOR_DEVELOPER)
    assert not d["ok"] and d["code"] == GATE171
    d2 = evaluate_lifecycle_transition(
        rl.LC_COMPLETED, rl.LC_READY, rl.ACTOR_OWNER)
    assert not d2["ok"] and d2["code"] == GATE171


# ---------------------------------------------------------------------------
# Re-Ready correction-round rules (R6 / Acceptance 6)
# ---------------------------------------------------------------------------
def test_re_ready_round_must_increment() -> None:
    d = evaluate_lifecycle_transition(
        rl.LC_REVIEW_FAILED, rl.LC_READY, rl.ACTOR_OWNER,
        correction_round=1, previous_round=1, max_rounds=2)
    assert not d["ok"] and d["code"] == GATE174
    ok = evaluate_lifecycle_transition(
        rl.LC_REVIEW_FAILED, rl.LC_READY, rl.ACTOR_OWNER,
        correction_round=2, previous_round=1, max_rounds=2)
    assert ok["ok"]


def test_re_ready_cannot_exceed_max_rounds() -> None:
    d = evaluate_lifecycle_transition(
        rl.LC_REVIEW_FAILED, rl.LC_READY, rl.ACTOR_OWNER,
        correction_round=3, previous_round=2, max_rounds=2)
    assert not d["ok"] and d["code"] == GATE175


# ---------------------------------------------------------------------------
# Ready-selection eligibility (R1/R5 / Acceptance 3,4,5)
# ---------------------------------------------------------------------------
def test_eligibility_owner_state_gates_first() -> None:
    d = eligible_for_ready_selection("defined", None)
    assert not d["ok"] and d["code"] == GATE172
    d2 = eligible_for_ready_selection("completed", None)
    assert not d2["ok"] and d2["code"] == GATE172
    ok = eligible_for_ready_selection("ready", None)
    assert ok["ok"]


def test_waiting_review_excluded_even_if_owner_state_ready() -> None:
    """R5: a stale Owner state=ready must not override an in-flight review."""
    rec = _record(lifecycle=rl.LC_WAITING_REVIEW)
    d = eligible_for_ready_selection("ready", rec)
    assert not d["ok"] and d["code"] == GATE172


def test_review_failed_excluded_until_owner_re_ready() -> None:
    rec = _record(lifecycle=rl.LC_REVIEW_FAILED)
    d = eligible_for_ready_selection("ready", rec)
    assert not d["ok"] and d["code"] == GATE172
    # After the Owner re-promotes, the package becomes selectable again and
    # the correction round survives (R2/R3: same binding).
    rec2 = _record(lifecycle=rl.LC_READY, correction_round=2)
    ok = eligible_for_ready_selection("ready", rec2)
    assert ok["ok"]


def test_in_flight_states_excluded() -> None:
    for state in (rl.LC_CLAIMED, rl.LC_EXECUTING, rl.LC_VERIFYING):
        rec = _record(lifecycle=state)
        d = eligible_for_ready_selection("ready", rec)
        assert not d["ok"] and d["code"] == GATE172, state


# ---------------------------------------------------------------------------
# Carrier parsing fail-closed (Acceptance 7)
# ---------------------------------------------------------------------------
def test_parse_backwards_compatible_defaults() -> None:
    rec = parse_lifecycle({
        "carrier_issue": 2279, "max_rounds": 2,
        "active_branch": "b", "active_pr": None, "head_sha": None,
    })
    # Legacy record without lifecycle fields infers claimed / round 1.
    assert rec.lifecycle == rl.LC_CLAIMED
    assert rec.correction_round == 1


def test_parse_malformed_records_fail_closed() -> None:
    for bad in (
        None,
        {},
        {"carrier_issue": "x", "max_rounds": 2},
        {"carrier_issue": 2279, "max_rounds": 2, "lifecycle": "flying"},
        {"carrier_issue": 2279, "max_rounds": 2, "correction_round": "x"},
        {"carrier_issue": 2279, "max_rounds": 2, "correction_round": 0},
        {"carrier_issue": 2279, "max_rounds": 2, "correction_round": 5},
        {"carrier_issue": 2279, "max_rounds": 2, "active_pr": "many"},
    ):
        with pytest.raises(LifecycleRecordError):
            parse_lifecycle(bad)


# ---------------------------------------------------------------------------
# Recovery scenario matrix (GitHub-only, R4; Acceptance 2,8)
# ---------------------------------------------------------------------------
def _facts(**kw) -> RecoveryFacts:
    base = dict(
        record=_record(lifecycle=rl.LC_READY, active_pr=2341),
        owner_state="ready",
        open_pr_number=2341, open_pr_head_sha="a" * 40,
        open_pr_head_branch="chore/agent-assets-2279",
        remote_main_sha="b" * 40, base_is_ancestor_of_head=True,
        claim_winner_agent="huayan-codebuddy-ws-a1", claim_active=True,
        local_branch_exists=True, local_head_sha="a" * 40,
        local_dirty=False, nested_worktree=False,
    )
    base.update(kw)
    return RecoveryFacts(**base)


def test_recovery_resume_existing_pr() -> None:
    d = evaluate_recovery(_facts())
    assert d.action == "resume-pr" and d.code == GATE_OK


def test_recovery_review_failed_re_ready_resumes_same_pr() -> None:
    """R2/R3: re-Ready correction recovers the SAME PR binding."""
    d = evaluate_recovery(_facts(record=_record(
        lifecycle=rl.LC_READY, correction_round=2, active_pr=2341)))
    assert d.action == "resume-pr" and d.code == GATE_OK


def test_recovery_waiting_review_never_resumes() -> None:
    d = evaluate_recovery(_facts(record=_record(
        lifecycle=rl.LC_WAITING_REVIEW)))
    assert d.action == "block" and d.code == GATE172


def test_recovery_owner_state_not_ready_blocks() -> None:
    d = evaluate_recovery(_facts(owner_state="defined"))
    assert d.action == "block" and d.code == GATE172


def test_recovery_pr_successor_binding_conflict_blocks() -> None:
    d = evaluate_recovery(_facts(open_pr_number=9999))
    assert d.action == "block" and d.code == GATE173


def test_recovery_pr_head_changed_offline_resumes_from_remote() -> None:
    d = evaluate_recovery(_facts(
        record=_record(lifecycle=rl.LC_READY, active_pr=2341,
                       head_sha="c" * 40),
        local_head_sha="c" * 40))
    assert d.action == "resume-pr" and d.code == GATE_OK
    assert d.evidence.get("remote_head", "").startswith("a" * 8)


def test_recovery_remote_main_advanced_requires_reanchor() -> None:
    d = evaluate_recovery(_facts(base_is_ancestor_of_head=False))
    assert d.action == "re-anchor" and d.code == GATE177


def test_recovery_local_branch_absent_but_pr_exists() -> None:
    d = evaluate_recovery(_facts(
        local_branch_exists=False, local_head_sha=None,
        record=_record(lifecycle=rl.LC_READY, active_pr=2341)))
    assert d.action == "resume-pr" and d.code == GATE_OK


def test_recovery_carrier_pr_gone_conflict_blocks() -> None:
    d = evaluate_recovery(_facts(
        open_pr_number=None, local_branch_exists=True))
    assert d.action == "block" and d.code == GATE176


def test_recovery_no_pr_no_branch_blocks() -> None:
    d = evaluate_recovery(_facts(
        open_pr_number=None, local_branch_exists=False,
        record=_record(lifecycle=rl.LC_READY, active_pr=None)))
    assert d.action == "block" and d.code == GATE176


def test_recovery_dirty_unknown_state_holds() -> None:
    d = evaluate_recovery(_facts(local_dirty=True))
    assert d.action == "hold" and d.code == GATE178


def test_recovery_nested_worktree_holds() -> None:
    d = evaluate_recovery(_facts(nested_worktree=True))
    assert d.action == "hold" and d.code == GATE178


def test_recovery_expired_claim_reclaims() -> None:
    d = evaluate_recovery(_facts(
        claim_active=False, open_pr_number=None,
        record=_record(lifecycle=rl.LC_READY, active_pr=None)))
    assert d.action == "reclaim" and d.code == GATE_OK


def test_recovery_active_claim_same_agent_resumes_branch() -> None:
    d = evaluate_recovery(_facts(
        open_pr_number=None,
        record=_record(lifecycle=rl.LC_READY, active_pr=None),
        claim_active=True, claim_winner_agent="huayan-codebuddy-ws-a1"))
    assert d.action == "resume-branch" and d.code == GATE_OK


# ---------------------------------------------------------------------------
# Resolver integration (R5 / Acceptance 3,4)
# ---------------------------------------------------------------------------
def _issue(number: int, state: str, lifecycle: str | None,
           correction_round: int | None = None) -> dict:
    ms = {
        "schema_version": "machine-state/v1",
        "work_goal_id": f"goal-{number}",
        "carrier_issue": number,
        "route": "governance.agent-assets",
        "status": "active",
        "current_round": correction_round or 1,
        "max_rounds": 2,
        "active_branch": f"chore/agent-assets-{number}",
        "active_pr": None,
        "head_sha": None,
        "scope_identity": f"issue-{number}:in-scope-v1",
        "dod_identity": f"issue-{number}:dod-v1",
        "convergence_decision": None,
        "allowed_actions": ["create-branch", "create-pr", "dispatch-round",
                            "scope-mutation"],
        "forbidden_actions": ["switch-work"],
        "source_errors": [],
    }
    if lifecycle is not None:
        ms["lifecycle"] = lifecycle
    if correction_round is not None:
        ms["correction_round"] = correction_round
    body = (
        f"# issue {number}\n<!-- huayan-execution:v1 -->\n```json\n"
        + json.dumps({"huayan_execution": {
            "schema_version": 1, "package_id": f"EP-{number}",
            "work_goal_id": f"goal-{number}", "state": state,
            "priority": "P0", "queue_order": number,
            "route": "governance.agent-assets",
            "dependencies": {"issues": [], "prs": []},
            "base_policy": "remote-main-at-claim",
            "owner_gate": "approved", "max_rounds": 2}})
        + "\n```\n<!-- machine-state/v1 -->\n```json\n"
        + json.dumps(ms) + "\n```\n")
    return {"number": number, "body": body,
            "title": f"t{number}", "state": "open"}


def _run_select(issues):
    import self_discovery as sd

    registry = {"executor_profiles": ["local-senior-dev"],
                "task_routes": []}

    real_ec = sd.ec

    class _EC:
        # Delegate the real block parser (select_next_package depends on it).
        parse_execution_block = staticmethod(real_ec.parse_execution_block)

        @staticmethod
        def resolve(issues_, registry_, executor_profile=None,
                    dependency_facts=None):
            return {"candidates": [
                {"issue": int(i["number"]), "package_id": f"EP-{i['number']}"}
                for i in issues_
                if json.loads(i["body"].split('```json\n')[1].split('\n```')[0]
                              )["huayan_execution"]["state"] == "ready"
            ], "excluded": []}

    sd.ec = _EC()
    try:
        cand, result = sd.select_next_package(
            issues, registry, dependency_facts={},
            executor_profile="local-senior-dev")
    finally:
        sd.ec = real_ec
    return cand, result



def test_resolver_excludes_waiting_review_selects_independent() -> None:
    """R5: waiting-review excluded; an independent Ready package continues."""
    issues = [_issue(3001, "ready", rl.LC_WAITING_REVIEW),
              _issue(3002, "ready", None)]
    cand, result = _run_select(issues)
    assert cand is not None and int(cand["issue"]) == 3002
    excluded = {e["issue"]: e for e in result.get("excluded", [])}
    assert 3001 in excluded and excluded[3001]["gate"] == GATE172


def test_resolver_fresh_package_without_carrier_selectable() -> None:
    issues = [_issue(3003, "ready", None)]
    cand, _ = _run_select(issues)
    assert cand is not None and int(cand["issue"]) == 3003


def test_resolver_malformed_lifecycle_fails_closed() -> None:
    issues = [_issue(3004, "ready", "flying")]
    cand, result = _run_select(issues)
    assert cand is None
    excluded = {e["issue"]: e for e in result.get("excluded", [])}
    assert 3004 in excluded and excluded[3004]["gate"] == GATE171


def test_resolver_review_failed_excluded_until_re_ready() -> None:
    issues = [_issue(3005, "ready", rl.LC_REVIEW_FAILED,
                     correction_round=2)]
    cand, result = _run_select(issues)
    assert cand is None
    excluded = {e["issue"]: e for e in result.get("excluded", [])}
    assert 3005 in excluded and excluded[3005]["gate"] == GATE172
