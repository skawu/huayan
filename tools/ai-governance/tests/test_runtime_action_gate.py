"""Tests for the Canonical Work State + Runtime Action Gate (Issue #2294, R1..R4).

Round-2 revision: every gate consumes a resolver-produced WorkState. The CLI
``--issue/--pr`` are selectors only; Work State is never self-reported. A
StaticWorkStateResolver injects canonical facts deterministically so the gate
logic (not GitHub) is what we assert.
"""
from __future__ import annotations

import importlib.util
import os
import sys
from pathlib import Path

import pytest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools" / "ai-governance"))

from agent_governance.runtime_gate import (  # noqa: E402
    ACTION_CREATE_BRANCH,
    ACTION_CREATE_PR,
    ACTION_DISPATCH_ROUND,
    ACTION_SCOPE_MUTATION,
    ACTION_SWITCH_WORK,
    ActionRequest,
    ConvergenceState,
    GateReceipt,
    GitHubWorkStateResolver,
    StaticWorkStateResolver,
    WorkState,
    evaluate_convergence,
    evaluate_create_branch,
    evaluate_create_pr,
    evaluate_dispatch_round,
    evaluate_scope_mutation,
    evaluate_switch_work,
    resolve_runtime_gate,
    require_gate_receipt,
    RuntimeGateBlocked,
)


def _ws(**overrides) -> WorkState:
    base = dict(
        status="active",
        work_goal_id="AI-HARDEN-WORKSTATE-GATE-01",
        allowed_next_actions={
            ACTION_DISPATCH_ROUND, ACTION_SWITCH_WORK,
            ACTION_CREATE_BRANCH, ACTION_CREATE_PR, ACTION_SCOPE_MUTATION,
        },
        forbidden_actions=set(),
        in_scope_ids={"scope-A", "scope-B"},
        dod_identity="DOD-2294",
        current_round=2,
        max_rounds=3,
        convergence=ConvergenceState(exists=True, decision="continue",
                                      evidence="reviewer acknowledged R1..R4"),
        active_branch="chore/ai-runtime-gate-2294",
        source_errors=(),
    )
    base.update(overrides)
    return WorkState(**base)


def _allow(ws: WorkState, action: str, **req) -> GateReceipt:
    return resolve_runtime_gate(ActionRequest(action=action, **req), ws)


# ---------------------------------------------------------------------------
# R1: dispatch-round / switch-work / create-branch / create-pr
# ---------------------------------------------------------------------------
def test_dispatch_round_allowed():
    r = _allow(_ws(), ACTION_DISPATCH_ROUND)
    assert r.ok and r.code == "GATE0"


def test_dispatch_round_not_in_allowed():
    ws = _ws(allowed_next_actions={ACTION_SWITCH_WORK})
    r = _allow(ws, ACTION_DISPATCH_ROUND)
    assert not r.ok and r.code == "GATE111"


def test_dispatch_round_status_not_active():
    r = _allow(_ws(status="completed"), ACTION_DISPATCH_ROUND)
    assert not r.ok and r.code == "GATE101"


def test_switch_work_allowed_same_wg():
    r = _allow(_ws(), ACTION_SWITCH_WORK,
               target_work_goal="AI-HARDEN-WORKSTATE-GATE-01")
    assert r.ok


def test_switch_work_cross_wg_blocked():
    r = _allow(_ws(), ACTION_SWITCH_WORK,
               target_work_goal="OTHER-WORK-GOAL")
    assert not r.ok and r.code == "GATE113"


def test_switch_work_forbidden():
    ws = _ws(forbidden_actions={ACTION_SWITCH_WORK})
    r = _allow(ws, ACTION_SWITCH_WORK)
    assert not r.ok and r.code == "GATE112"


def test_create_branch_reuse_active():
    r = _allow(_ws(), ACTION_CREATE_BRANCH,
               target_branch="chore/ai-runtime-gate-2294")
    assert r.ok


def test_create_branch_different_target_blocked():
    r = _allow(_ws(), ACTION_CREATE_BRANCH,
               target_branch="feat/something-else")
    assert not r.ok and r.code == "GATE121"


def test_create_branch_unresolvable_active_blocked():
    r = _allow(_ws(active_branch=None), ACTION_CREATE_BRANCH,
               target_branch="chore/ai-runtime-gate-2294")
    assert not r.ok and r.code == "GATE121"


def test_create_pr_allowed():
    r = _allow(_ws(), ACTION_CREATE_PR)
    assert r.ok


def test_create_pr_not_allowed():
    ws = _ws(allowed_next_actions={ACTION_DISPATCH_ROUND})
    r = _allow(ws, ACTION_CREATE_PR)
    assert not r.ok and r.code == "GATE122"


# ---------------------------------------------------------------------------
# R2: scope mutation oracles
# ---------------------------------------------------------------------------
def test_scope_mutation_known_in_scope_allowed():
    r = _allow(_ws(), ACTION_SCOPE_MUTATION,
               proposed_scope_ids={"scope-A"})
    assert r.ok


def test_scope_mutation_unrelated_same_wg_rejected():
    # negative oracle: adds an item that is neither In Scope nor the DoD identity
    r = _allow(_ws(), ACTION_SCOPE_MUTATION,
               proposed_scope_ids={"scope-A", "unrelated-X"})
    assert not r.ok and r.code == "GATE142"


def test_scope_mutation_direct_dod_blocker_accepted_with_causality():
    # positive oracle: direct DoD blocker mutation accepted only with causality
    ws = _ws(in_scope_ids={"scope-A"}, dod_identity="DOD-2294")
    r = _allow(ws, ACTION_SCOPE_MUTATION,
               proposed_scope_ids={"DOD-2294"},
               mutation_is_blocker=True,
               mutation_causality="blocker blocks DoD item X per #2294 review")
    assert r.ok


def test_scope_mutation_new_blocker_without_causality_rejected():
    ws = _ws(in_scope_ids={"scope-A"}, dod_identity="DOD-2294")
    r = _allow(ws, ACTION_SCOPE_MUTATION,
               proposed_scope_ids={"DOD-2294"},
               mutation_is_blocker=True)
    assert not r.ok and r.code == "GATE143"


def test_scope_mutation_not_allowed():
    ws = _ws(allowed_next_actions={ACTION_DISPATCH_ROUND})
    r = _allow(ws, ACTION_SCOPE_MUTATION, proposed_scope_ids={"scope-A"})
    assert not r.ok and r.code == "GATE141"


# ---------------------------------------------------------------------------
# R4: convergence parsing
# ---------------------------------------------------------------------------
def test_convergence_missing_record_blocked():
    r = _allow(_ws(convergence=ConvergenceState(exists=False)), ACTION_DISPATCH_ROUND)
    # convergence is only enforced when explicitly requested; gate the evaluator:
    d = evaluate_convergence(_ws(convergence=ConvergenceState(exists=False)),
                             ActionRequest(action=ACTION_DISPATCH_ROUND))
    assert not d.ok and d.code == "GATE131"


def test_convergence_not_continue_blocked():
    d = evaluate_convergence(
        _ws(convergence=ConvergenceState(exists=True, decision="replan")),
        ActionRequest(action=ACTION_DISPATCH_ROUND))
    assert not d.ok and d.code == "GATE132"


def test_convergence_continue_allowed_carries_evidence():
    d = evaluate_convergence(
        _ws(convergence=ConvergenceState(exists=True, decision="continue",
                                         evidence="ok", rounds_from_record=2)),
        ActionRequest(action=ACTION_DISPATCH_ROUND))
    assert d.ok and d.evidence["rounds_from_record"] == 2


# ---------------------------------------------------------------------------
# R1 (fail-closed): source errors never produce a fail-open ALLOW
# ---------------------------------------------------------------------------
def test_source_error_fails_closed():
    ws = _ws(source_errors=("issue:gh failed",), status=None,
             active_branch=None, work_goal_id=None)
    for action in (ACTION_DISPATCH_ROUND, ACTION_SWITCH_WORK,
                   ACTION_CREATE_BRANCH, ACTION_CREATE_PR,
                   ACTION_SCOPE_MUTATION):
        r = _allow(ws, action)
        assert not r.ok and r.code == "GATE144", action


def test_unknown_action_blocked():
    r = resolve_runtime_gate(ActionRequest(action="frobnicate"), _ws())
    assert not r.ok and r.code == "GATE144"


# ---------------------------------------------------------------------------
# R3: require_gate_receipt wiring
# ---------------------------------------------------------------------------
def test_require_gate_receipt_ok():
    receipt = _allow(_ws(), ACTION_DISPATCH_ROUND)
    assert require_gate_receipt(receipt).ok


def test_require_gate_receipt_missing_raises():
    with pytest.raises(RuntimeGateBlocked):
        require_gate_receipt(None, context="test")


def test_require_gate_receipt_blocked_raises():
    receipt = _allow(_ws(status="completed"), ACTION_DISPATCH_ROUND)
    with pytest.raises(RuntimeGateBlocked):
        require_gate_receipt(receipt, context="test")


# ---------------------------------------------------------------------------
# GitHubWorkStateResolver: fail-closed when gh/git unavailable
# ---------------------------------------------------------------------------
def _fake_fail(cmd):
    return 1, "", "injected failure"


def test_github_resolver_failure_is_source_error():
    resolver = GitHubWorkStateResolver(gh_cmd=_fake_fail, git_cmd=_fake_fail)
    ws = resolver.resolve(issue=2294)
    assert ws.has_source_error()
    assert ws.status is None
    assert ws.active_branch is None
    # gate must BLOCK, not ALLOW, on the unresolved state
    r = resolve_runtime_gate(ActionRequest(action=ACTION_DISPATCH_ROUND), ws)
    assert not r.ok and r.code == "GATE144"


def test_static_resolver_does_not_mask_errors():
    # StaticWorkStateResolver never injects source_errors on its own; it only
    # reflects what the caller supplied, so it cannot accidentally mask a real
    # production source failure.
    ws = StaticWorkStateResolver({"status": "active"}).resolve(issue=1)
    assert not ws.has_source_error()
    assert ws.work_goal_id is None  # missing -> None, gate will BLOCK downstream


def test_cli_check_convergence_missing_record_blocks(monkeypatch):
    # Simulate the CLI --check-convergence path using a static resolver.
    import check_runtime_action_gate as cli_mod
    monkeypatch.setattr(cli_mod, "GitHubWorkStateResolver",
                        lambda: StaticWorkStateResolver({
                            "status": "active",
                            "allowed_next_actions": {ACTION_DISPATCH_ROUND},
                            "convergence": ConvergenceState(exists=False),
                        }))
    rc = cli_mod.main(["--action", ACTION_DISPATCH_ROUND, "--issue", "2294",
                       "--check-convergence"])
    assert rc == 1


if __name__ == "__main__":
    raise SystemExit(pytest.main([__file__, "-q"]))
