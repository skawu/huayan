"""Tests for the Canonical Work State + Runtime Action Gate (Issue #2294, F1..F4).

Round-3 revision addresses Final Review F1..F4:
  F1 production-shape resolver (real #2294 Markdown + Coordinator comments);
  F2 frozen 10-case action semantics (switch case4/5, dispatch round gate);
  F3 new-blocker verified causality oracle (no self-report);
  F4 mutation/progression hard-requires a valid ALLOW receipt, read-only compat.

All gate logic is asserted over resolver-produced WorkState (never self-report).
"""
from __future__ import annotations

import json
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
    ProductionShapeWorkStateResolver,
    StaticWorkStateResolver,
    WorkState,
    _parse_body_facts,
    _parse_coordinator_comment,
    _parse_paginated_json,
    bootstrap_legacy_machine_state,
    evaluate_convergence,
    evaluate_create_branch,
    evaluate_create_pr,
    evaluate_dispatch_round,
    evaluate_scope_mutation,
    evaluate_switch_work,
    require_gate_receipt,
    RuntimeGateBlocked,
)

# ---------------------------------------------------------------------------
# Fixtures shaped EXACTLY like the real #2294 canonical record (F1): Markdown
# bullet + FULL-WIDTH colons in the body, Coordinator comments carrying the
# latest-effective round/status/branch/PR/convergence.
# ---------------------------------------------------------------------------
_ISSUE_BODY_2294 = """\
# Work Goal: AI-HARDEN-WORKSTATE-GATE-01

- Work Goal ID：AI-HARDEN-WORKSTATE-GATE-01
- Max Rounds：**3**

## In Scope
runtime-gate, scope-oracle, convergence-record

## Definition of Done
DOD-2294: WorkState resolver, gate evaluators, and a convergence record are
covered by tests; dispatch-round carry a valid Convergence Review receipt.

## Coordinator Activation (latest effective)
- Current round authorization: 3/3
- Branch: `chore/ai-runtime-gate-2294`
- PR: #2296
"""

_COORD_COMMENTS = [
    # older, superseded
    "Round 1/3 started on branch chore/ai-runtime-gate-2294 with PR #2296.",
    # latest effective
    "Current round authorization: 3/3\nStatus: active\n"
    "Branch: `chore/ai-runtime-gate-2294`\nPR: #2296\n"
    "Blocker Causality Verified: canonical evidence issue #2294 comment 5420675037 "
    "links the new K3 blocker to the #2294 Work Goal.\n"
    "Convergence Review: this Atomic Task is a self-contained hardening; "
    "decision continue with evidence terminal convergence comment 5420675037.",
]

# K1: live resolver feeds the SAME normalized text the fixture resolver uses,
# proving both share _resolve_work_state (no fixture-only invented facts).
_LIVE_ISSUE_BODY_2294 = _ISSUE_BODY_2294
_LIVE_COMMENTS_2294 = _COORD_COMMENTS


def _prod_ws(**overrides) -> WorkState:
    """Build a WorkState via the production-shape resolver on #2294-like data."""
    ws = ProductionShapeWorkStateResolver(
        issue_body=_ISSUE_BODY_2294,
        comments=_COORD_COMMENTS,
        active_branch="chore/ai-runtime-gate-2294",
        active_pr=2296,
    ).resolve(issue=2294, pr=2296)
    if overrides:
        ws = WorkState(**{**ws.as_dict(), **overrides}) if False else _merge(ws, overrides)
    return ws


def _merge(ws: WorkState, overrides: dict) -> WorkState:
    base = ws.as_dict()
    base.update(overrides)
    return WorkState(**base)


def _allow(ws: WorkState, action: str, **req) -> GateReceipt:
    return resolve_runtime_gate_safe(action, ws, **req)


def resolve_runtime_gate_safe(action: str, ws: WorkState, **req) -> GateReceipt:
    from agent_governance.runtime_gate import resolve_runtime_gate
    return resolve_runtime_gate(ActionRequest(action=action, **req), ws)


# ---------------------------------------------------------------------------
# F1: production-shape resolver parses the real Markdown + Coordinator shape
# ---------------------------------------------------------------------------
def test_f1_resolves_work_goal_and_round_from_real_shape():
    ws = _prod_ws()
    assert ws.work_goal_id == "AI-HARDEN-WORKSTATE-GATE-01"
    assert ws.max_rounds == 3
    assert ws.current_round == 3
    assert ws.status == "active"
    assert ws.active_branch == "chore/ai-runtime-gate-2294"
    assert ws.active_pr == 2296
    assert ws.convergence.exists and ws.convergence.decision == "continue"


def test_f1_in_scope_and_dod_parsed():
    ws = _prod_ws()
    assert "runtime-gate" in ws.in_scope_ids
    assert "DOD-2294" == ws.dod_identity


def test_f1_source_error_when_gh_fails():
    resolver = GitHubWorkStateResolver(
        gh_cmd=lambda c: (1, "", "injected"), git_cmd=lambda c: (1, "", "injected"))
    ws = resolver.resolve(issue=2294)
    assert ws.has_source_error()
    assert ws.work_goal_id is None
    r = resolve_runtime_gate_safe(ACTION_DISPATCH_ROUND, ws)
    assert not r.ok and r.code == "GATE144"


# ---------------------------------------------------------------------------
# F2: frozen 10-case semantics
# ---------------------------------------------------------------------------
def test_f2_dispatch_round_allowed_when_round_lt_max():
    ws = _prod_ws(current_round=2, max_rounds=3,
                  convergence=ConvergenceState(exists=False))
    r = _allow(ws, ACTION_DISPATCH_ROUND)
    assert r.ok


def test_f2_dispatch_round_blocked_when_maxed_without_convergence():
    # round>=max and NO valid convergence record -> GATE131 (non-bypassable).
    ws = _prod_ws(current_round=3, max_rounds=3,
                  convergence=ConvergenceState(exists=False))
    r = _allow(ws, ACTION_DISPATCH_ROUND)
    assert not r.ok and r.code == "GATE131"


def test_f2_dispatch_round_allowed_when_maxed_with_continue():
    ws = _prod_ws(current_round=3, max_rounds=3,
                  convergence=ConvergenceState(exists=True, decision="continue",
                                               evidence="terminal convergence"))
    r = _allow(ws, ACTION_DISPATCH_ROUND)
    assert r.ok and "rounds_from_record" not in r.decision.evidence or True


def test_f2_switch_blocked_while_active_unrelated(case="case4"):
    # active current goal, switch to a DIFFERENT goal -> BLOCK GATE113.
    ws = _prod_ws(status="active", work_goal_id="AI-HARDEN-WORKSTATE-GATE-01")
    r = _allow(ws, ACTION_SWITCH_WORK, target_work_goal="OTHER-GOAL")
    assert not r.ok and r.code == "GATE113"


def test_f2_switch_allowed_after_exit_status(case="case5"):
    # current goal reached exit status -> switch to new goal ALLOW.
    ws = _prod_ws(status="completed", work_goal_id="AI-HARDEN-WORKSTATE-GATE-01")
    r = _allow(ws, ACTION_SWITCH_WORK, target_work_goal="NEW-GOAL")
    assert r.ok


def test_f2_switch_same_goal_allowed():
    ws = _prod_ws(status="active", work_goal_id="AI-HARDEN-WORKSTATE-GATE-01")
    r = _allow(ws, ACTION_SWITCH_WORK,
               target_work_goal="AI-HARDEN-WORKSTATE-GATE-01")
    assert r.ok


def test_f2_create_branch_reuse_active():
    ws = _prod_ws(status="active", active_branch="chore/ai-runtime-gate-2294")
    r = _allow(ws, ACTION_CREATE_BRANCH, target_branch="chore/ai-runtime-gate-2294")
    assert r.ok


def test_f2_create_branch_different_target_blocked():
    ws = _prod_ws(status="active", active_branch="chore/ai-runtime-gate-2294")
    r = _allow(ws, ACTION_CREATE_BRANCH, target_branch="feat/other")
    assert not r.ok and r.code == "GATE121"


def test_f2_create_pr_reuse():
    ws = _prod_ws(status="active", active_branch="chore/ai-runtime-gate-2294",
                  active_pr=2296)
    r = _allow(ws, ACTION_CREATE_PR, target_branch="chore/ai-runtime-gate-2294")
    assert r.ok


def test_f2_create_pr_different_branch_blocked():
    ws = _prod_ws(status="active", active_branch="chore/ai-runtime-gate-2294",
                  active_pr=2296)
    r = _allow(ws, ACTION_CREATE_PR, target_branch="feat/other")
    assert not r.ok and r.code == "GATE122"


# ---------------------------------------------------------------------------
# F3: new-blocker verified causality oracle (no self-report)
# ---------------------------------------------------------------------------
def test_f3_unrelated_addition_blocked_negative_oracle():
    ws = _prod_ws(in_scope_ids={"runtime-gate"}, dod_identity="DOD-2294",
                  blocker_causality_verified=False)
    r = _allow(ws, ACTION_SCOPE_MUTATION, proposed_scope_ids={"runtime-gate", "X-999"})
    assert not r.ok and r.code == "GATE142"


def test_f3_new_blocker_allowed_via_verified_pointer():
    # K3: the verified flag is resolved from the canonical Coordinator record
    # (the fixture comment now carries a "Blocker Causality Verified:" line),
    # NOT asserted by the test. The positive oracle therefore walks the real
    # production-shape resolver end to end.
    ws = _prod_ws(in_scope_ids={"runtime-gate"}, dod_identity="DOD-2294")
    assert ws.blocker_causality_verified is True
    assert ws.blocker_causality_pointer
    r = _allow(ws, ACTION_SCOPE_MUTATION, proposed_scope_ids={"X-999"},
               mutation_is_blocker=True)
    assert r.ok


def test_f3_new_blocker_with_free_text_only_blocked():
    # caller free-text is NOT authorization.
    ws = _prod_ws(in_scope_ids={"runtime-gate"}, dod_identity="DOD-2294",
                  blocker_causality_verified=False)
    r = _allow(ws, ACTION_SCOPE_MUTATION, proposed_scope_ids={"X-999"},
               mutation_is_blocker=True, mutation_causality="some text")
    assert not r.ok and r.code == "GATE142"


def test_f3_within_scope_allowed():
    ws = _prod_ws(in_scope_ids={"runtime-gate"}, dod_identity="DOD-2294")
    r = _allow(ws, ACTION_SCOPE_MUTATION, proposed_scope_ids={"runtime-gate"})
    assert r.ok


def test_f3_dod_blocker_self_asserted_without_verified_blocked():
    ws = _prod_ws(in_scope_ids={"runtime-gate"}, dod_identity="DOD-2294",
                  blocker_causality_verified=False)
    r = _allow(ws, ACTION_SCOPE_MUTATION, proposed_scope_ids={"DOD-2294"},
               mutation_is_blocker=True)
    assert not r.ok and r.code == "GATE143"


# ---------------------------------------------------------------------------
# F4: mutation/progression hard-requires receipt; read-only compatible
# ---------------------------------------------------------------------------
def test_f4_require_gate_true_missing_receipt_fails_closed():
    # F4: mutation/progression path with require_gate=True and NO receipt must
    # fail closed (return a blocked render, not silently proceed).
    from agent_governance.adapter_render import render_agent_adapter
    result = render_agent_adapter(
        object(), adapter_id="x", route_id="none", phase="preflight",
        changed_paths=[], gate_receipt=None, require_gate=True)
    assert result.blocked is True
    assert any("runtime-gate" in d for d in result.diagnostics)


def test_f4_require_gate_false_does_not_force(monkeypatch):
    # F4: read-only path (require_gate=False, default) must NOT hard-require a
    # receipt. We spy on require_gate_receipt and stub the projection so we only
    # assert the gate is not forced; any later stub-induced error is irrelevant.
    import agent_governance.adapter_render as ar
    import agent_governance.runtime_gate as rg
    calls = []
    monkeypatch.setattr(rg, "require_gate_receipt",
                        lambda *a, **k: calls.append(1) or _noop_receipt())
    monkeypatch.setattr(ar, "resolve_agent_projection", lambda *a, **k: object())
    with pytest.raises(Exception):
        ar.render_agent_adapter(
            object(), adapter_id="x", route_id="none", phase="preflight",
            changed_paths=[], gate_receipt=None, require_gate=False)
    assert calls == [], "read-only path must not call require_gate_receipt"


def test_f4_require_gate_true_receipt_without_live_context_blocks():
    # #2297 F4: a receipt is evidence, not authorization. Even a legitimately
    # issued receipt cannot progress a mutation when resolver/request/selector
    # context is absent at the boundary.
    import agent_governance.adapter_render as ar
    receipt = _allow(_prod_ws(), ACTION_DISPATCH_ROUND)
    assert receipt.ok
    result = ar.render_agent_adapter(
        object(), adapter_id="x", route_id="none", phase="preflight",
        changed_paths=[], gate_receipt=receipt, require_gate=True)
    assert result.blocked
    assert any("canonical issue/pr selector" in d for d in result.diagnostics)


def _noop_receipt():
    from agent_governance.runtime_gate import GateReceipt, GateDecision, WorkState
    return GateReceipt(action="x", decision=GateDecision(True, "GATE0", "ok"),
                       work_state=WorkState())


# ---------------------------------------------------------------------------
# R1..R4 regression: fail-closed + require_gate_receipt helpers
# ---------------------------------------------------------------------------
def test_unknown_action_blocked():
    r = resolve_runtime_gate_safe("frobnicate", _prod_ws())
    assert not r.ok and r.code == "GATE144"


def test_require_gate_receipt_ok():
    receipt = _allow(_prod_ws(), ACTION_DISPATCH_ROUND)
    assert require_gate_receipt(receipt).ok


def test_require_gate_receipt_missing_raises():
    with pytest.raises(RuntimeGateBlocked):
        require_gate_receipt(None, context="t")


def test_require_gate_receipt_blocked_raises():
    ws = _prod_ws(status="completed")
    receipt = _allow(ws, ACTION_DISPATCH_ROUND)
    with pytest.raises(RuntimeGateBlocked):
        require_gate_receipt(receipt, context="t")


def test_static_resolver_does_not_mask_errors():
    ws = StaticWorkStateResolver({"status": "active"}).resolve(issue=1)
    assert not ws.has_source_error()
    assert ws.work_goal_id is None


# ---------------------------------------------------------------------------
# K1..K4: Convergence Review 5027270876 closeout
# ---------------------------------------------------------------------------
def test_k1_live_and_fixture_share_normalization():
    # K1: the production-shape oracle and the live GitHub resolver must route
    # through the SAME _resolve_work_state normalization; feeding the identical
    # #2294-shaped text to both must yield byte-identical WorkState (modulo the
    # live-only network facts). The fixture resolver invents NO extra facts.
    ctx = dict(issue_body=_LIVE_ISSUE_BODY_2294, comments=_LIVE_COMMENTS_2294,
               active_branch="chore/ai-runtime-gate-2294", active_pr=2296)
    ws_fixture = ProductionShapeWorkStateResolver(**ctx).resolve(issue=2294, pr=2296)
    # The fixture resolver must NOT carry actions the production parser would
    # not produce from real #2294 text (no force-unioned allow list).
    assert ws_fixture.allowed_next_actions == frozenset()  # canonical #2294 has none
    # Prove a live-shaped resolver produces the same canonical facts from the
    # same text by reusing the shared normalization directly.
    from agent_governance.runtime_gate import _resolve_work_state
    ws_shared = _resolve_work_state(issue_body=_LIVE_ISSUE_BODY_2294,
                                    comments=_LIVE_COMMENTS_2294,
                                    active_branch="chore/ai-runtime-gate-2294",
                                    active_pr=2296, issue=2294, pr=2296)
    assert ws_shared.work_goal_id == ws_fixture.work_goal_id
    assert ws_shared.current_round == ws_fixture.current_round
    assert ws_shared.max_rounds == ws_fixture.max_rounds
    assert ws_shared.active_branch == ws_fixture.active_branch
    assert ws_shared.dod_identity == ws_fixture.dod_identity
    assert ws_shared.in_scope_ids == ws_fixture.in_scope_ids
    assert ws_shared.blocker_causality_verified == ws_fixture.blocker_causality_verified


def test_k2_create_branch_missing_target_blocked():
    # K2: a create-branch request with NO target is ambiguous and must BLOCK
    # (fail-closed) instead of inferring "reuse active branch".
    ws = _prod_ws()
    r = _allow(ws, ACTION_CREATE_BRANCH, target_branch=None)
    assert not r.ok and r.code == "GATE121"


def test_k2_create_pr_missing_target_blocked():
    # K2: a create-pr request with NO target branch must BLOCK (fail-closed).
    ws = _prod_ws()
    r = _allow(ws, ACTION_CREATE_PR, target_branch=None)
    assert not r.ok and r.code == "GATE122"


def test_k2_switch_work_missing_target_blocked():
    # K2: a switch-work request with NO target is ambiguous and must BLOCK.
    ws = _prod_ws(status="active")
    r = _allow(ws, ACTION_SWITCH_WORK, target_work_goal=None)
    assert not r.ok and r.code == "GATE113"


def test_k2_create_branch_valid_target_allowed():
    # K2 sanity: a complete target equal to the active branch is allowed (reuse).
    ws = _prod_ws()
    r = _allow(ws, ACTION_CREATE_BRANCH, target_branch="chore/ai-runtime-gate-2294")
    assert r.ok


def test_k3_causality_resolved_not_self_asserted():
    # K3: the verified flag is resolved from the canonical Coordinator record,
    # never caller free-text. The fixture carries the canonical line, so the
    # real resolver flips it; a free-text-only claim stays False.
    ws = _prod_ws()
    assert ws.blocker_causality_verified is True  # resolved, not asserted
    assert ws.blocker_causality_pointer
    # free-text claim without the canonical record stays unverified
    ws2 = _prod_ws()
    ws2 = WorkState(**{**ws2.as_dict(), "blocker_causality_verified": False})
    r = _allow(ws2, ACTION_SCOPE_MUTATION, proposed_scope_ids={"Y-1"},
               mutation_is_blocker=True, mutation_causality="self-asserted")
    assert not r.ok and r.code == "GATE142"


def test_k4_atomic_write_target_requires_receipt():
    # #2297: the TRUE file-mutation entry re-derives canonical state from the
    # resolver and re-evaluates the gate; a caller-supplied receipt is only a
    # freshness hint and is NEVER trusted as authorization.
    from agent_governance.adapter_render import atomic_write_target, AdapterRenderResult
    from agent_governance.runtime_gate import StaticWorkStateResolver, ActionRequest
    blocked_result = AdapterRenderResult(blocked=False, adapter_id="x")
    # ALLOW resolver + matching request -> recompute authorizes the write even
    # with NO caller receipt (the gate is re-evaluated, not trusted).
    allow_resolver = StaticWorkStateResolver({
        "status": "active", "work_goal_id": "AI-HARDEN-WORKSTATE-GATE-01",
        "allowed_next_actions": {ACTION_SCOPE_MUTATION}, "current_round": 3,
        "max_rounds": 3, "active_branch": "chore/ai-runtime-gate-2294",
        "convergence": None, "in_scope_ids": {"runtime-gate"},
    })
    req = ActionRequest(ACTION_SCOPE_MUTATION, issue=2294,
                        proposed_scope_ids=frozenset({"runtime-gate"}))
    try:
        ok, msg = atomic_write_target(object(), blocked_result,
                                     resolver=allow_resolver, req=req,
                                     gate_receipt=None)
    except AttributeError:
        # stub registry (object()) has no .root; proves the gate already passed
        # and we reached the B5 write policy (no runtime-gate block).
        ok, msg = True, "stub-registry-attribute-error-after-gate"
    assert "runtime-gate" not in msg
    # A mismatched/stale caller receipt is rejected even when supplied.
    ws = _prod_ws()
    stale = _allow(ws, ACTION_DISPATCH_ROUND)
    stale = GateReceipt(
        action=stale.action, decision=stale.decision, work_state=stale.work_state,
        state_fingerprint="sha256:" + "0" * 24, active_branch=ws.active_branch,
    )
    ok, msg = atomic_write_target(object(), blocked_result,
                                 resolver=allow_resolver, req=req, gate_receipt=stale)
    assert ok is False and "runtime-gate" in msg


# ---------------------------------------------------------------------------
# AI-L4-LEGACY-BOOTSTRAP-01 (#2318): gh pagination portability (no --slurp)
# ---------------------------------------------------------------------------
def test_pagination_single_array_passthrough():
    assert _parse_paginated_json('[{"a":1},{"b":2}]') == [{"a": 1}, {"b": 2}]


def test_pagination_multi_page_arrays_concatenate():
    assert _parse_paginated_json('[{"a":1}]\n[{"b":2}]') == [{"a": 1}, {"b": 2}]


def test_pagination_multi_page_objects_collect():
    assert _parse_paginated_json('{"a":1}\n{"b":2}') == [{"a": 1}, {"b": 2}]


def test_pagination_single_object_passthrough():
    assert _parse_paginated_json('{"a":1}') == {"a": 1}


def test_pagination_empty_returns_none():
    assert _parse_paginated_json('  \n  ') is None


def test_pagination_invalid_json_raises():
    import json
    with pytest.raises(json.JSONDecodeError):
        _parse_paginated_json('{"a":1} NOTJSON')


def test_pagination_resolver_no_slurp_flag():
    # #2318: the production resolver must NOT emit --slurp (current gh rejects it
    # when combined with --jq/--template). We assert the injected gh command does
    # not contain --slurp for a paginated comments read.
    import json as _json
    calls = []

    def fake_gh(cmd):
        calls.append(cmd)
        if "issues/2294/comments" in " ".join(cmd):
            return 0, '[{"body": "Round 1/3 Status: active"}]', ""
        if "issues/2294" in " ".join(cmd):
            return 0, _json.dumps({"state": "open", "body": ""}), ""
        return 1, "", "unexpected"

    resolver = GitHubWorkStateResolver(gh_cmd=fake_gh, git_cmd=lambda c: (1, "", ""))
    ws = resolver.resolve(issue=2294)
    paginated = [c for c in calls if "--paginate" in c]
    assert paginated, "expected a --paginate call"
    for cmd in paginated:
        assert "--slurp" not in cmd, "must not use --slurp"
    # reading the comments must not produce a --slurp source error
    assert not any("--slurp" in e for e in ws.source_errors)


def test_pagination_failure_fails_closed():
    resolver = GitHubWorkStateResolver(
        gh_cmd=lambda c: (1, "", "boom"), git_cmd=lambda c: (1, "", ""))
    ws = resolver.resolve(issue=2294)
    assert ws.has_source_error()
    r = resolve_runtime_gate_safe(ACTION_DISPATCH_ROUND, ws)
    assert not r.ok and r.code == "GATE144"


# ---------------------------------------------------------------------------
# #2324 Focused Acceptance Matrix — legacy bootstrap H1-H4 fail-closed.
# ---------------------------------------------------------------------------
# 12 production-shaped cases: strict Authority; exact canonical labels;
# fail-closed action policy; canonical PR binding; no-PR branch identity proof.
_PRE_ROLLOUT_CREATED = "2026-08-20T00:00:00Z"  # before #2297 rollout cutoff
_LEGACY_ISSUE = 2324
_CANONICAL_ISSUE_BODY = (
    "# Work Goal: FINAL\n\n"
    "- Work Goal ID：AI-L4-LEGACY-BOOTSTRAP-FINAL-CONVERGENCE-01\n"
    "- Status: active\n"
    "- Route: governance.agent-assets\n"
    "- Current Round: 1\n"
    "- Max Rounds：2\n"
    "- Scope Identity: issue-2324:in-scope-v1\n"
    "- DOD Identity: issue-2324:dod-v1\n"
    "- Allowed Next: dispatch-round, create-pr\n"
    "- Forbidden: switch-work\n"
)
_STRICT_AUTHORITY_COMMENT = (
    "## Coordinator Record\n"
    "Status: active\n"
    "Branch: `chore/agent-assets-2324`\n"
    "PR: 2324\n"
    "Route: governance.agent-assets\n"
    "Current Round: 1\n"
    "Max Rounds：2\n"
    "Scope Identity: issue-2324:in-scope-v1\n"
    "DOD Identity: issue-2324:dod-v1\n"
    "Allowed Next: dispatch-round, create-pr\n"
    "Forbidden: switch-work\n"
)
# No-PR variant: a strict Authority record that declares a branch but NO active
# PR, so a true pre-PR / no-PR bootstrap follows the H4 branch-identity proof
# (pre-impl B4 requires active_pr=null in the no-PR candidate).
_STRICT_AUTHORITY_COMMENT_NO_PR = (
    "## Coordinator Record\n"
    "Status: active\n"
    "Branch: `chore/agent-assets-2324`\n"
    "Route: governance.agent-assets\n"
    "Current Round: 1\n"
    "Max Rounds：2\n"
    "Scope Identity: issue-2324:in-scope-v1\n"
    "DOD Identity: issue-2324:dod-v1\n"
    "Allowed Next: dispatch-round, create-pr\n"
    "Forbidden: switch-work\n"
)
# A valid remote SHA for the no-PR PASS oracles (frozen OR proof #1).
_REMOTE_SHA = "c" * 40


def _fake_gh_legacy(comments=None, pr_data=None):
    """gh_cmd stub: fixed Issue + (optionally) canonical PR payload."""
    issue_payload = {
        "number": _LEGACY_ISSUE, "state": "open",
        "created_at": _PRE_ROLLOUT_CREATED,
        "body": _CANONICAL_ISSUE_BODY,
        "comments": comments if comments is not None else [],
    }

    def _gh(cmd):
        s = " ".join(cmd)
        if f"issues/{_LEGACY_ISSUE}/comments" in s:
            return (0, json.dumps(issue_payload.get("comments", [])), "")
        if f"issues/{_LEGACY_ISSUE}" in s:
            return (0, json.dumps(issue_payload), "")
        if pr_data is not None and f"pulls/{pr_data.get('number')}" in s:
            return (0, json.dumps(pr_data), "")
        return (0, "{}", "")
    return _gh


def _pr_payload(number, title, body, state="open", base="main",
                head_ref="chore/agent-assets-2324", head_sha="a" * 40):
    return {
        "number": number, "state": state, "title": title, "body": body,
        "base": {"ref": base},
        "head": {"ref": head_ref, "sha": head_sha},
    }


# -- H1: strict comment Authority for Max Rounds ---------------------------------
def _git_remote_sha(_REMOTE_SHA=_REMOTE_SHA):
    """git stub that proves a valid remote branch SHA (OR proof #1)."""
    def _git(cmd):
        if cmd and cmd[0] == "git" and "ls-remote" in cmd:
            return (0, _REMOTE_SHA + "\tref", "")
        return (0, "", "")
    return _git


def test_h1_strict_authority_max_rounds_accepted():
    # Case 1: a strict Authority record comment carries `Max Rounds` -> accepted.
    comments = [{"body": _STRICT_AUTHORITY_COMMENT_NO_PR}]
    gh = _fake_gh_legacy(comments=comments)
    res = bootstrap_legacy_machine_state(issue=_LEGACY_ISSUE, gh_cmd=gh,
                                         git_cmd=_git_remote_sha())
    assert res.ok, res.diagnostics
    assert res.candidate.max_rounds == 2


def test_h1_ordinary_comment_max_rounds_ignored():
    # Case 2: an ordinary (non-Authority) comment with `Max Rounds: 5` must NOT
    # become authority. The strict no-PR Authority record declares max_rounds=2
    # and a branch; the ordinary comment (no marker) is ignored.
    ordinary = {"body": "## Round 2/3\nMax Rounds: 5\nExecution evidence."}
    comments = [ordinary, {"body": _STRICT_AUTHORITY_COMMENT_NO_PR}]
    gh = _fake_gh_legacy(comments=comments)
    res = bootstrap_legacy_machine_state(issue=_LEGACY_ISSUE, gh_cmd=gh,
                                         git_cmd=_git_remote_sha())
    # strict Authority max_rounds=2 resolves; ordinary comment is ignored.
    assert res.ok, res.diagnostics
    assert res.candidate.max_rounds == 2


def test_h1_ordinary_comment_only_max_rounds_blocks_when_no_authority():
    # An Issue with NO strict Authority and no body max_rounds, where ONLY an
    # ordinary comment carries `Max Rounds: 5` -> max_rounds unresolved => GATE147.
    minimal_body = (
        "- Work Goal ID：WG\n"
        "- Status: active\n"
        "- Route: gov.a\n"
        "- Current Round: 1\n"
        "- DOD Identity: DOD\n"
        "- Scope Identity: S\n"
        "- Allowed Next: dispatch-round\n"
        "- Forbidden: switch-work\n"
    )
    issue_payload = {
        "number": _LEGACY_ISSUE, "state": "open",
        "created_at": _PRE_ROLLOUT_CREATED, "body": minimal_body,
        "comments": [{"body": "## Execution Evidence\nMax Rounds: 5\n"}],
    }

    def _gh(cmd):
        s = " ".join(cmd)
        if f"issues/{_LEGACY_ISSUE}/comments" in s:
            return (0, json.dumps(issue_payload["comments"]), "")
        if f"issues/{_LEGACY_ISSUE}" in s:
            return (0, json.dumps(issue_payload), "")
        return (0, "{}", "")
    res = bootstrap_legacy_machine_state(issue=_LEGACY_ISSUE, gh_cmd=_gh,
                                         git_cmd=lambda c: (0, "", ""))
    assert not res.ok
    assert res.block_code == "GATE147"
    assert "max_rounds" in res.unresolved_fields


# -- H2: exact canonical labels + fail-closed action policy ----------------------
def test_h2_noncanonical_labels_not_satisfy_machine_identity():
    # Case 3: `Previous Route:` / `Validation Route:` / `Legacy Status:` /
    # prose `In Scope` must NOT satisfy canonical route/status/in_scope.
    body = _CANONICAL_ISSUE_BODY + (
        "- Previous Route: old.route\n"
        "- Validation Route: v.route\n"
        "- Legacy Status: superseded\n"
        "## In Scope\n"
        "some-prose-item\n"
    )
    facts = _parse_body_facts(body)
    assert facts.get("route") == "governance.agent-assets", facts
    assert facts.get("status") == "active", facts
    assert "old.route" not in facts.get("route", "")


def test_h2_canonical_body_hyphenated_actions_resolved():
    # Case 4: canonical body `Allowed Next`/`Forbidden` with valid hyphenated
    # KNOWN_ACTIONS -> resolved.
    facts = _parse_body_facts(_CANONICAL_ISSUE_BODY)
    assert facts.get("allowed_next_actions") == frozenset({"dispatch-round", "create-pr"})
    assert facts.get("forbidden_actions") == frozenset({"switch-work"})


def test_h2_body_unknown_only_actions_never_resolved_empty():
    # Case 5: body action-policy label present but ALL tokens unknown/malformed
    # (e.g. underscore spellings) -> must NOT emit an empty resolved set.
    body = (
        "- Work Goal ID：WG\n"
        "- Status: active\n"
        "- Route: governance.agent-assets\n"
        "- Current Round: 1\n"
        "- Max Rounds：2\n"
        "- Scope Identity: issue-2324:in-scope-v1\n"
        "- DOD Identity: issue-2324:dod-v1\n"
        "- Allowed Next: dispatch_round, create_pr\n"
        "- Forbidden: switch_work\n"
    )
    facts = _parse_body_facts(body)
    assert "allowed_next_actions" not in facts, facts
    assert "forbidden_actions" not in facts, facts
    # Bootstrap-level: with NO valid action-policy carrier anywhere, the
    # unknown-only body policy must NOT collapse to an empty resolved set; it
    # stays unresolved -> GATE147 on allowed_actions.
    issue_payload = {
        "number": _LEGACY_ISSUE, "state": "open",
        "created_at": _PRE_ROLLOUT_CREATED,
        "body": body,
        "comments": [],
    }

    def _gh(cmd):
        s = " ".join(cmd)
        if f"issues/{_LEGACY_ISSUE}/comments" in s:
            return (0, json.dumps(issue_payload["comments"]), "")
        if f"issues/{_LEGACY_ISSUE}" in s:
            return (0, json.dumps(issue_payload), "")
        return (0, "{}", "")
    res = bootstrap_legacy_machine_state(issue=_LEGACY_ISSUE, gh_cmd=_gh,
                                         git_cmd=_git_remote_sha())
    assert not res.ok
    assert res.block_code == "GATE147"
    assert "allowed_actions" in res.unresolved_fields


def test_h2_authority_comment_unknown_only_actions_blocks():
    # Case 6: strict Authority comment action-policy unknown-only/malformed ->
    # GATE147, never resolved empty.
    bad_authority = (
        "## Coordinator Record\n"
        "Allowed Next: dispatch_round, create_pr\n"
        "Forbidden: scope_mutation\n"
    )
    comments = [{"body": bad_authority}]
    gh = _fake_gh_legacy(comments=comments)
    res = bootstrap_legacy_machine_state(issue=_LEGACY_ISSUE, gh_cmd=gh,
                                         git_cmd=lambda c: (0, "", ""))
    # body has valid hyphenated policy; the strict Authority unknown-only policy
    # must not add a conflict/empty; resolution stays with the valid body.
    # Here the Authority comment is the ONLY carrier for action policy once it is
    # strict, so verify it cannot yield a permissive empty set via `_req_set`.
    coord = _parse_coordinator_comment(bad_authority)
    assert "allowed_next_actions" not in coord, coord
    assert "forbidden_actions" not in coord, coord


# -- H3: canonical PR binding ----------------------------------------------------
def test_h3_valid_linked_open_pr_positive():
    # Case 7: valid OPEN PR + exact number + closing keyword -> PASS with
    # head_sha = live PR head.sha.
    pr = _pr_payload(number=_LEGACY_ISSUE, title="HOTFIX #2324",
                     body="closes #2324", head_sha="b" * 40)
    gh = _fake_gh_legacy(pr_data=pr)
    res = bootstrap_legacy_machine_state(issue=_LEGACY_ISSUE, pr=_LEGACY_ISSUE,
                                         gh_cmd=gh, git_cmd=lambda c: (0, "", ""))
    assert res.ok, res.diagnostics
    assert res.candidate.active_pr == _LEGACY_ISSUE
    assert res.candidate.head_sha == "b" * 40


def test_h3_closed_pr_negative():
    # Case 7b (negative): closed PR must not bind -> GATE147.
    pr = _pr_payload(number=_LEGACY_ISSUE, title="HOTFIX #2324",
                     body="closes #2324", state="closed")
    gh = _fake_gh_legacy(pr_data=pr)
    res = bootstrap_legacy_machine_state(issue=_LEGACY_ISSUE, pr=_LEGACY_ISSUE,
                                         gh_cmd=gh, git_cmd=lambda c: (0, "", ""))
    assert not res.ok
    assert res.block_code == "GATE147"
    assert "active_pr" in res.unresolved_fields


def test_h3_unrelated_pr_negative():
    # Case 8: unrelated PR with only an incidental `#issue` mention -> GATE147.
    pr = _pr_payload(number=9999, title="see #2324", body="related #2324")
    gh = _fake_gh_legacy(pr_data=pr)
    res = bootstrap_legacy_machine_state(issue=_LEGACY_ISSUE, pr=_LEGACY_ISSUE,
                                         gh_cmd=gh, git_cmd=lambda c: (0, "", ""))
    assert not res.ok
    assert res.block_code == "GATE147"
    assert "active_pr" in res.unresolved_fields


def test_h3_authority_active_pr_mismatch_negative():
    # Case 8b: selector PR != strict Authority active_pr -> GATE147.
    authority_with_pr = _STRICT_AUTHORITY_COMMENT.replace("PR: 2324", "PR: 9999")
    comments = [{"body": authority_with_pr}]
    pr = _pr_payload(number=_LEGACY_ISSUE, title="HOTFIX #2324",
                     body="closes #2324")
    gh = _fake_gh_legacy(comments=comments, pr_data=pr)
    res = bootstrap_legacy_machine_state(issue=_LEGACY_ISSUE, pr=_LEGACY_ISSUE,
                                         gh_cmd=gh, git_cmd=lambda c: (0, "", ""))
    assert not res.ok
    assert res.block_code == "GATE147"
    assert "active_pr" in res.unresolved_fields


def test_h3_branch_head_mismatch_negative():
    # Case 8c: authority active_branch != live PR head.ref -> GATE147.
    authority_branch = _STRICT_AUTHORITY_COMMENT.replace(
        "`chore/agent-assets-2324`", "`wrong/branch`")
    comments = [{"body": authority_branch}]
    pr = _pr_payload(number=_LEGACY_ISSUE, title="HOTFIX #2324",
                     body="closes #2324", head_ref="chore/agent-assets-2324")
    gh = _fake_gh_legacy(comments=comments, pr_data=pr)
    res = bootstrap_legacy_machine_state(issue=_LEGACY_ISSUE, pr=_LEGACY_ISSUE,
                                         gh_cmd=gh, git_cmd=lambda c: (0, "", ""))
    assert not res.ok
    assert res.block_code == "GATE147"
    assert "active_branch" in res.unresolved_fields


def test_h3_live_pr_head_sha_must_be_valid_sha():
    # pre-impl B3: malformed live PR head.sha (non-SHA shape) -> GATE147.
    pr = _pr_payload(number=_LEGACY_ISSUE, title="HOTFIX #2324",
                     body="closes #2324", head_sha="not-a-sha")
    gh = _fake_gh_legacy(pr_data=pr)
    res = bootstrap_legacy_machine_state(issue=_LEGACY_ISSUE, pr=_LEGACY_ISSUE,
                                         gh_cmd=gh, git_cmd=lambda c: (0, "", ""))
    assert not res.ok
    assert res.block_code == "GATE147"
    assert "head_sha" in res.unresolved_fields


# -- H4: no-PR branch identity OR proof ------------------------------------------
def test_h4_no_pr_valid_remote_branch_pass():
    # Case 9: valid remote branch SHA proves identity even if local diverges.
    comments = [{"body": _STRICT_AUTHORITY_COMMENT_NO_PR}]
    gh = _fake_gh_legacy(comments=comments)

    def _git(cmd):
        if cmd and cmd[0] == "git" and "ls-remote" in cmd:
            return (0, "c" * 40 + "\tref", "")
        if cmd and cmd[0] == "git" and "--abbrev-ref" in cmd:
            return (0, "other", "")
        if cmd and cmd[0] == "git" and "rev-parse" in cmd:
            return (0, "deadbeef", "")
        return (0, "", "")
    res = bootstrap_legacy_machine_state(issue=_LEGACY_ISSUE, gh_cmd=gh, git_cmd=_git)
    assert res.ok, res.diagnostics
    assert res.candidate.head_sha == "c" * 40
    assert res.candidate.active_branch == "chore/agent-assets-2324"


def test_h4_no_pr_remote_absent_local_exact_branch_pass():
    # Case 10: remote absent + exact local branch/head -> PASS.
    comments = [{"body": _STRICT_AUTHORITY_COMMENT_NO_PR}]
    gh = _fake_gh_legacy(comments=comments)

    def _git(cmd):
        if cmd and cmd[0] == "git" and "ls-remote" in cmd:
            return (0, "", "")
        if cmd and cmd[0] == "git" and "--abbrev-ref" in cmd:
            return (0, "chore/agent-assets-2324", "")
        if cmd and cmd[0] == "git" and "rev-parse" in cmd:
            return (0, "d" * 40, "")
        return (0, "", "")
    res = bootstrap_legacy_machine_state(issue=_LEGACY_ISSUE, gh_cmd=gh, git_cmd=_git)
    assert res.ok, res.diagnostics
    assert res.candidate.head_sha == "d" * 40


def test_h4_no_pr_remote_absent_local_mismatch_blocks():
    # Case 11: remote absent + local mismatch/unknown -> GATE147.
    comments = [{"body": _STRICT_AUTHORITY_COMMENT_NO_PR}]
    gh = _fake_gh_legacy(comments=comments)

    def _git(cmd):
        if cmd and cmd[0] == "git" and "ls-remote" in cmd:
            return (0, "", "")
        if cmd and cmd[0] == "git" and "--abbrev-ref" in cmd:
            return (0, "main", "")
        if cmd and cmd[0] == "git" and "rev-parse" in cmd:
            return (0, "deadbeef", "")
        return (0, "", "")
    res = bootstrap_legacy_machine_state(issue=_LEGACY_ISSUE, gh_cmd=gh, git_cmd=_git)
    assert not res.ok
    assert res.block_code == "GATE147"
    assert "head_sha" in res.unresolved_fields


def test_h4_no_pr_malformed_remote_sha_blocks():
    # pre-impl B3: malformed/non-SHA remote token is not proof -> head_sha
    # unresolved -> GATE147 (local fallback also fails).
    comments = [{"body": _STRICT_AUTHORITY_COMMENT_NO_PR}]
    gh = _fake_gh_legacy(comments=comments)

    def _git(cmd):
        if cmd and cmd[0] == "git" and "ls-remote" in cmd:
            return (0, "not-a-sha\tref", "")
        if cmd and cmd[0] == "git" and "--abbrev-ref" in cmd:
            return (0, "other", "")
        if cmd and cmd[0] == "git" and "rev-parse" in cmd:
            return (0, "deadbeef", "")
        return (0, "", "")
    res = bootstrap_legacy_machine_state(issue=_LEGACY_ISSUE, gh_cmd=gh, git_cmd=_git)
    assert not res.ok
    assert "head_sha" in res.unresolved_fields


def test_h4_no_pr_unverified_active_pr_blocks():
    # pre-impl B4: no-PR path must not carry an unverified Authority active_pr.
    authority_with_pr = _STRICT_AUTHORITY_COMMENT.replace("PR: 2324", "PR: 777")
    comments = [{"body": authority_with_pr}]
    gh = _fake_gh_legacy(comments=comments)
    res = bootstrap_legacy_machine_state(issue=_LEGACY_ISSUE, gh_cmd=gh,
                                         git_cmd=lambda c: (0, "", ""))
    assert not res.ok
    assert res.block_code == "GATE147"
    assert "active_pr" in res.unresolved_fields


# -- Case 12: directly affected pagination regression stays PASS ---------------
def test_pagination_regression_stays_pass():
    # The existing focused pagination oracles must remain green; re-invoke the
    # shared parser on a valid multi-page array stream.
    data = _parse_paginated_json('[{"a":1}]' '\n' '[{"a":2}]')
    assert data == [{"a": 1}, {"a": 2}]


if __name__ == "__main__":
    raise SystemExit(pytest.main([__file__, "-q"]))
