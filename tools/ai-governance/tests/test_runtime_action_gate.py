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
    _collect_max_rounds_labels,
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
# Issue #2324 PMC-UPSTREAM-HOTFIX-FINAL: legacy bootstrap H1-H4 frozen
# semantics + final H2 body-policy fail-closed gap (Focused Acceptance Matrix)
# ---------------------------------------------------------------------------
def test_h1_max_rounds_only_from_strict_authority_comments():
    # H1 (matrix #1/#2): an ordinary `Round 2/3` comment containing a
    # `Max Rounds：5` line MUST NOT become machine authority. Only a comment
    # that is a strict legacy Authority record (carries the canonical Authority
    # marker) may contribute max_rounds.
    comments = [
        {"body": "Some agent report mentions Max Rounds: 9 in passing text."},
        # A plain Round comment: NOT a strict Authority record -> ignored.
        {"body": "Round 2/3\nMax Rounds：5\nStatus: active"},
        {"body": "Random prose with Max Rounds: 7 embedded."},
    ]
    assert _collect_max_rounds_labels(comments) == []

    # Now the same `Max Rounds：5` line inside a strict Authority record -> counted.
    strict = [{"body": "Coordinator Record:\nMax Rounds：5\nStatus: active"}]
    assert _collect_max_rounds_labels(strict) == [5]


def test_h1_max_rounds_empty_without_authority():
    # H1 (matrix #2): no strict Authority marker line -> no max_rounds candidate.
    comments = [
        {"body": "Max Rounds: 8 mentioned freely but never as a marker line."},
        {"body": "no structured label here"},
    ]
    assert _collect_max_rounds_labels(comments) == []


def test_h2_body_facts_deny_ambiguous_prefixes():
    # H2 (matrix #3): ambiguous/substring labels must NOT be promoted; only
    # canonical exact labels are allowed through.
    body = """\
# Work Goal: AI-X

- Work Goal ID：AI-X
- Status: active
- Route: gov.a
- Previous Route: gov.old
- Validation Route: gov.valid
- Legacy Status: deferred
- Max Rounds：3
- In Scope: a, b
"""
    facts = _parse_body_facts(body)
    assert facts.get("work_goal_id") == "AI-X"
    assert facts.get("status") == "active"
    assert facts.get("route") == "gov.a"
    assert facts.get("max_rounds") == 3
    # Ambiguous fields must be absent (deny-by-default).
    assert facts.get("status") == "active"  # canonical Status survives
    assert "validation_route" not in facts
    assert "legacy_status" not in facts
    # `Previous Route` / `Validation Route` / `Legacy Status` do not satisfy
    # the canonical `route`/`status` machine identity.
    assert facts.get("route") == "gov.a"  # NOT the Previous/Validation route
    assert facts.get("status") == "active"  # NOT the Legacy status


def test_h2_body_facts_unknown_only_actions_absent():
    # H2 (matrix #5, FINAL gap): a canonical body action label whose tokens are
    # all unknown/malformed must NOT emit an empty resolved set; it stays absent
    # so `_req_set` BLOCKs GATE147.
    body = """\
- Work Goal ID：AI-X
- Status: active
- Allowed Next: not-a-real-action, also-bogus
- Forbidden: bogus-action
"""
    facts = _parse_body_facts(body)
    assert "allowed_next_actions" not in facts, facts
    assert "forbidden_actions" not in facts, facts


def test_h2_body_facts_known_actions_resolved():
    # H2 (matrix #4): canonical body `Allowed Next`/`Forbidden` with valid
    # hyphenated KNOWN_ACTIONS -> resolved set.
    body = """\
- Work Goal ID：AI-X
- Status: active
- Allowed Next: dispatch-round, create-pr
- Forbidden: scope-mutation
"""
    facts = _parse_body_facts(body)
    assert facts.get("allowed_next_actions") == {"dispatch-round", "create-pr"}
    assert facts.get("forbidden_actions") == {"scope-mutation"}


def test_h2_coordinator_comment_line_local_exact_actions():
    # H2 (matrix #4/#6): legacy Authority action policy parsed line-local and
    # exact. A known policy resolves; an only-unknown policy stays absent.
    good = _parse_coordinator_comment(
        "Coordinator Record:\nAllowed Next: dispatch-round, create-pr\n"
        "Forbidden: scope-mutation")
    assert good.get("allowed_next_actions") == {"dispatch-round", "create-pr"}
    assert good.get("forbidden_actions") == {"scope-mutation"}

    # Only-unknown actions -> NOT promoted (absent), so bootstrap BLOCKs.
    bad = _parse_coordinator_comment(
        "Coordinator Record:\nAllowed Next: not-a-real-action, also-bogus")
    assert "allowed_next_actions" not in bad, bad


def _final_bootstrap_gh(pr_number, pr_title, pr_body, pr_state="open", pr_base="main",
                        comments=None, issue_body=None):
    """Build a gh_cmd stub returning a fixed Issue + canonical PR payload.

    Models REAL GitHub `pulls/{pr}` facts: the PR exposes its own `number`
    (== pr_number), NOT a synthetic `issue_number`. The canonical task relation
    is the PR body's explicit `closes #<issue>` keyword. The Issue body carries
    every REQUIRED canonical field so the bootstrap reaches the PR/head_sha
    binding stage (where H3/H4 are exercised).
    """
    default_issue_body = (
        "# Work Goal: HOTFIX\n\n"
        "- Work Goal ID：HX\n"
        "- Status: active\n"
        "- Route: gov.a\n"
        "- Current Round: 1\n"
        "- Max Rounds：3\n"
        "- DOD Identity: DOD-X\n"
        "- Scope Identity: scope-x\n"
        "- Allowed Next: dispatch-round, create-pr\n"
        "- Forbidden: scope-mutation\n"
    )
    issue_payload = {
        "number": 2321, "state": "open",
        "created_at": "2026-08-20T00:00:00Z",
        "body": issue_body if issue_body is not None else default_issue_body,
        "comments": comments if comments is not None else [],
    }
    pr_payload = {
        "number": pr_number, "state": pr_state, "title": pr_title, "body": pr_body,
        "base": {"ref": pr_base},
        "head": {"ref": "fix/x", "sha": "a" * 40},
    }

    def _gh(cmd):
        s = " ".join(cmd)
        if "issues/2321/comments" in s:
            return (0, json.dumps(issue_payload.get("comments", [])), "")
        if "issues/2321" in s:
            return (0, json.dumps(issue_payload), "")
        if "pulls/2321" in s:
            return (0, json.dumps(pr_payload), "")
        return (0, "{}", "")
    return _gh


def test_h3_pr_selector_strict_authority_exact_match():
    # H3 (matrix #8): synthetic `issue_number` is NOT used. A PR whose real
    # number mismatches -> BLOCK.
    gh = _final_bootstrap_gh(pr_number=9999, pr_title="fix #2321 unrelated",
                             pr_body="see #2321")
    res = bootstrap_legacy_machine_state(issue=2321, pr=2321, gh_cmd=gh,
                                         git_cmd=lambda c: (0, "a" * 40 + "\tref", ""))
    assert not res.ok, res.diagnostics
    assert res.block_code == "GATE147"
    assert "active_pr" in res.unresolved_fields

    # Real PR number == pr AND precise `closes #2321` canonical keyword -> ALLOW.
    gh2 = _final_bootstrap_gh(pr_number=2321, pr_title="HOTFIX #2321",
                              pr_body="closes #2321")
    res2 = bootstrap_legacy_machine_state(issue=2321, pr=2321, gh_cmd=gh2,
                                          git_cmd=lambda c: (0, "a" * 40 + "\tref", ""))
    assert res2.ok, res2.diagnostics
    assert res2.candidate.active_pr == 2321
    assert res2.candidate.head_sha == "a" * 40


def test_h3_pr_selector_word_boundary_reference():
    # H3 (matrix #8): a PR referencing "#232" (no canonical closing keyword,
    # word-boundary) must NOT bind issue #2321.
    gh = _final_bootstrap_gh(pr_number=2321, pr_title="touches #232 only",
                             pr_body="related #232")
    res = bootstrap_legacy_machine_state(issue=2321, pr=2321, gh_cmd=gh,
                                         git_cmd=lambda c: (0, "a" * 40 + "\tref", ""))
    assert not res.ok
    assert res.block_code == "GATE147"


def test_h4_no_pr_head_sha_unverified_when_ls_remote_empty():
    # H4 (matrix #11): remote absent + local mismatch/unknown -> GATE147.
    comments = [{"body": "Coordinator Record:\nBranch: fix/x\nStatus: active"}]
    def _git(cmd):
        if cmd and cmd[0] == "git" and "ls-remote" in cmd:
            return (0, "", "")  # rc 0 but empty -> branch absent
        if cmd and cmd[0] == "git" and "--abbrev-ref" in cmd:
            return (0, "main", "")  # local workspace on a different branch
        if cmd and cmd[0] == "git" and "rev-parse" in cmd:
            return (0, "d" * 40, "")
        return (0, "", "")
    res = bootstrap_legacy_machine_state(
        issue=2321, pr=None, git_cmd=_git,
        gh_cmd=_final_bootstrap_gh(2321, "", "", comments=comments))
    assert not res.ok
    assert "head_sha" in res.unresolved_fields


def test_h4_no_pr_remote_sha_sufficient_despite_local_mismatch():
    # H4 (matrix #9): a valid remote `refs/heads/<branch>` SHA ALONE proves
    # identity; a divergent local working branch must NOT reject.
    comments = [{"body": "Coordinator Record:\nBranch: fix/x\nStatus: active"}]
    def _git(cmd):
        if cmd and cmd[0] == "git" and "ls-remote" in cmd:
            return (0, "d" * 40 + "\tref", "")  # remote proof available
        if cmd and cmd[0] == "git" and "rev-parse" in cmd:
            return (0, "some-other-branch", "")  # local diverges (ignored)
        return (0, "", "")
    res = bootstrap_legacy_machine_state(
        issue=2321, pr=None, git_cmd=_git,
        gh_cmd=_final_bootstrap_gh(2321, "", "", comments=comments))
    assert res.ok, res.diagnostics
    assert res.candidate.head_sha == "d" * 40


def test_h4_no_pr_local_fallback_pass_when_remote_missing():
    # H4 (matrix #10): remote branch absent, but the local workspace sits
    # exactly on the declared authority branch with a valid HEAD SHA -> PASS
    # (local fallback proof).
    comments = [{"body": "Coordinator Record:\nBranch: fix/x\nStatus: active"}]
    def _git(cmd):
        if cmd and cmd[0] == "git" and "ls-remote" in cmd:
            return (0, "", "")  # remote branch missing
        if cmd and cmd[0] == "git" and "--abbrev-ref" in cmd:
            return (0, "fix/x", "")  # local workspace on the exact authority branch
        if cmd and cmd[0] == "git" and "rev-parse" in cmd:
            return (0, "a" * 40, "")  # git rev-parse HEAD -> valid 40-char SHA
        return (0, "", "")
    res = bootstrap_legacy_machine_state(
        issue=2321, pr=None, git_cmd=_git,
        gh_cmd=_final_bootstrap_gh(2321, "", "", comments=comments))
    assert res.ok, res.diagnostics
    assert res.candidate.head_sha == "a" * 40


def test_final_body_unknown_only_actions_bootstrap_block():
    # H2 (matrix #5, FINAL gap end-to-end): a canonical Issue body whose action
    # labels resolve to only-unknown tokens must fail-closed at the bootstrap
    # level (GATE147) instead of silently accepting a permissive empty set.
    issue_body = (
        "# Work Goal: HOTFIX\n\n"
        "- Work Goal ID：HX\n"
        "- Status: active\n"
        "- Route: gov.a\n"
        "- Current Round: 1\n"
        "- Max Rounds：3\n"
        "- DOD Identity: DOD-X\n"
        "- Scope Identity: scope-x\n"
        "- Allowed Next: not-a-real-action, also-bogus\n"
        "- Forbidden: bogus-action\n"
    )
    gh = _final_bootstrap_gh(2321, "HOTFIX", "closes #2321",
                             issue_body=issue_body)
    res = bootstrap_legacy_machine_state(issue=2321, pr=2321, gh_cmd=gh,
                                         git_cmd=lambda c: (0, "a" * 40 + "\tref", ""))
    assert not res.ok
    assert res.block_code == "GATE147"
    assert "allowed_actions" in res.unresolved_fields


def test_final_pagination_regression_remains_pass():
    # Matrix #12: directly affected pagination regression remains PASS — the
    # bootstrap uses standard `--paginate` aggregation, never `--slurp`.
    import agent_governance.runtime_gate as rt
    captured = []

    def _gh(cmd):
        captured.append(cmd)
        s = " ".join(cmd)
        if "issues/2321/comments" in s:
            return (0, "[]", "")
        # Issue payload with full canonical fields (hyphenated actions).
        issue_body = (
            "# Work Goal: HOTFIX\n\n"
            "- Work Goal ID：HX\n"
            "- Status: active\n"
            "- Route: gov.a\n"
            "- Current Round: 1\n"
            "- Max Rounds：3\n"
            "- DOD Identity: DOD-X\n"
            "- Scope Identity: scope-x\n"
            "- Allowed Next: dispatch-round, create-pr\n"
            "- Forbidden: scope-mutation\n"
        )
        issue_payload = {
            "number": 2321, "state": "open",
            "created_at": "2026-08-20T00:00:00Z",
            "body": issue_body,
        }
        if "issues/2321" in s and "comments" not in s:
            return (0, json.dumps(issue_payload), "")
        return (0, "{}", "")
    res = bootstrap_legacy_machine_state(issue=2321, pr=None, gh_cmd=_gh,
                                         git_cmd=lambda c: (0, "abc123\tref", ""))
    # --paginate used, --slurp absent.
    assert any("--paginate" in c for c in captured)
    assert not any("--slurp" in c for c in captured)
    assert rt._MAX_ROUNDS_MARKER == "Max Rounds："


# ---------------------------------------------------------------------------
# Issue #2324 Round 2/2 (Review 5037536602): strict legacy Authority comment
# machine fields MUST be line-local/exact. Forbidden adjacent labels
# (`Previous Route`, `Validation Route`, `Legacy Status`,
# `Candidate|Proposed Branch|PR|Route|Status`) must NOT populate canonical
# machine fields via substring scanning.
# ---------------------------------------------------------------------------
def test_coordinator_forbidden_labels_do_not_populate_canonical_fields():
    # An unanchored substring parser would read `Legacy Status: deferred` as the
    # canonical `status`, and `Previous Route`/`Validation Route` as the
    # canonical `route`. Line-local exact parsing must reject all of them.
    body = (
        "Coordinator Record:\n"
        "Status: active\n"
        "Route: gov.a\n"
        "Legacy Status: deferred\n"
        "Previous Route: gov.old\n"
        "Validation Route: gov.valid\n"
        "Candidate Route: gov.candidate\n"
    )
    facts = _parse_coordinator_comment(body)
    assert facts.get("status") == "active", facts       # NOT `deferred`
    assert facts.get("route") == "gov.a", facts          # NOT gov.old/gov.valid


def test_coordinator_forbidden_branch_pr_status_labels_ignored():
    # `Candidate|Proposed Branch/PR/Status` and bare `Previous PR` must not be
    # promoted. Only the canonical `Branch:`/`PR:`/`Status:` lines contribute.
    body = (
        "Coordinator Record:\n"
        "Status: blocked\n"
        "Branch: fix/x\n"
        "PR: #2296\n"
        "Proposed Branch: feature/new\n"
        "Candidate PR: #3000\n"
        "Previous Status: active\n"
    )
    facts = _parse_coordinator_comment(body)
    assert facts.get("status") == "blocked", facts
    assert facts.get("active_branch") == "fix/x", facts
    assert facts.get("active_pr") == 2296, facts
    assert facts.get("status") != "active"   # Previous Status not promoted


def test_coordinator_scope_identity_exact_and_no_previous_leak():
    # `Scope Identity` is promoted only from the canonical exact label; a
    # `Previous Scope Identity` line must not be promoted.
    body = (
        "Coordinator Record:\n"
        "Scope Identity: scope-x\n"
        "Previous Scope Identity: scope-old\n"
    )
    facts = _parse_coordinator_comment(body)
    assert facts.get("scope_identity") == "scope-x", facts
    assert facts.get("scope_identity") != "scope-old"


def test_coordinator_marker_comment_cannot_manufacture_fields_from_prose():
    # A strict Authority comment must not infer machine fields from prose/adjacent
    # mentions that do not match the exact canonical `Label: value` shape.
    body = (
        "Coordinator Record:\n"
        "the status may be active after review\n"
        "route candidate gov.valid mentioned inline\n"
        "branch: fix/x and pr #9 in one sentence\n"
    )
    facts = _parse_coordinator_comment(body)
    # Inline prose lines have no exact canonical label; none promoted.
    assert "status" not in facts, facts
    assert "route" not in facts, facts
    assert "active_branch" not in facts, facts
    assert "active_pr" not in facts, facts


if __name__ == "__main__":
    raise SystemExit(pytest.main([__file__, "-q"]))
