"""AI-L4-AUTHORITY-RECEIPT-01 (#2297) — 冻结 8-case authority matrix.

These tests lock the Trusted Receipt authority contract: a caller-supplied
receipt can NEVER authorize a mutation; the mutation boundary re-derives the
canonical state from the resolver and re-evaluates the gate. Free-form Markdown
is not authority; a canonical machine-state/v1 record is required; stale/mismatched
/ hand-crafted receipts fail closed.

Scope: the 8-case matrix + changed direct surfaces only (runtime_gate +
adapter_render). The full governance test universe is intentionally NOT run.
"""
from __future__ import annotations

import os
import json
import unittest

from agent_governance.adapter_render import (
    AdapterRenderResult,
    mutate_adapter_target,
    atomic_write_target,
    render_agent_adapter,
)
from agent_governance.registry import Registry
from agent_governance.runtime_gate import (
    ACTION_DISPATCH_ROUND,
    ACTION_SCOPE_MUTATION,
    ActionRequest,
    GateDecision,
    GateReceipt,
    MachineStateRecord,
    ProductionShapeWorkStateResolver,
    RuntimeGateBlocked,
    StaticWorkStateResolver,
    WorkState,
    bootstrap_legacy_machine_state,
    compute_state_fingerprint,
    parse_machine_state_record,
    resolve_runtime_gate,
    require_gate_receipt,
    serialize_machine_state_record,
    verify_machine_state_authority,
)
from tests.test_agent_adapter_render import (
    _base_adapter,
    _write_manifest_with_static_owner,
    _write_template,
)
from tests.test_agent_context import _configure_routes
from tests.test_governance import Fixture


ALLOW_FACTS = {
    "issue": 2297, "pr": None, "status": "active",
    "work_goal_id": "AI-L4-AUTHORITY-RECEIPT-01",
    "allowed_next_actions": {"dispatch-round", "scope-mutation", "create-branch",
                             "create-pr", "switch-work"},
    "current_round": 1, "max_rounds": 2,
    "active_branch": "chore/l4-authority-receipt-2297", "active_pr": None,
    "convergence": None, "in_scope_ids": {"runtime-gate"},
    "route": "governance.agent-assets",
    "head_sha": "50eba1adc5019c6e0b0da1c0afb9e8ddcb9a968d",
    "scope_identity": "issue-2297:in-scope-v1",
    "machine_authority_verified": True,
}


def _ws(facts=None, **overrides) -> WorkState:
    f = dict(ALLOW_FACTS)
    if facts:
        f.update(facts)
    f.update(overrides)
    ws = StaticWorkStateResolver(f).resolve()
    return WorkState(**{**ws.__dict__, "state_fingerprint": compute_state_fingerprint(ws)})


def _resolver(ws: WorkState) -> StaticWorkStateResolver:
    return StaticWorkStateResolver({
        "issue": ws.issue, "pr": ws.pr, "status": ws.status,
        "work_goal_id": ws.work_goal_id,
        "allowed_next_actions": set(ws.allowed_next_actions),
        "current_round": ws.current_round, "max_rounds": ws.max_rounds,
        "active_branch": ws.active_branch, "active_pr": ws.active_pr,
        "convergence": ws.convergence, "in_scope_ids": set(ws.in_scope_ids),
        "route": ws.route, "head_sha": ws.head_sha,
        "scope_identity": ws.scope_identity,
        "machine_authority_verified": ws.machine_authority_verified,
    })


def _request(action: str = ACTION_DISPATCH_ROUND) -> ActionRequest:
    return ActionRequest(action, issue=2297, pr=None)


def _valid_receipt(ws: WorkState, action: str = ACTION_DISPATCH_ROUND) -> GateReceipt:
    # A legitimately issued receipt, bound to the live canonical fingerprint.
    return resolve_runtime_gate(_request(action), ws)


def _machine_record_text(**overrides) -> str:
    data = {
        "schema_version": "machine-state/v1",
        "work_goal_id": "AI-L4-AUTHORITY-RECEIPT-01",
        "carrier_issue": 2297,
        "route": "governance.agent-assets",
        "status": "active",
        "current_round": 1,
        "max_rounds": 2,
        "active_branch": "chore/l4-authority-receipt-2297",
        "active_pr": 2298,
        "head_sha": "50eba1adc5019c6e0b0da1c0afb9e8ddcb9a968d",
        "scope_identity": "issue-2297:in-scope-v1",
        "dod_identity": "issue-2297:dod-v1",
        "convergence_decision": None,
        "allowed_actions": ["dispatch-round", "scope-mutation"],
        "forbidden_actions": ["switch-work", "create-branch", "create-pr"],
    }
    data.update(overrides)
    return '<!-- machine-state/v1 -->\n```json\n' + json.dumps(data) + '\n```\n'


class AuthorityReceiptMatrixTests(unittest.TestCase):
    # Case 1 + 3: hand-crafted GateReceipt(ok=True) with a wrong fingerprint
    # must NOT authorize a mutation (the mutation boundary recomputes).
    def test_case1_handcrafted_ok_receipt_wrong_fingerprint_blocked(self):
        ws = _ws()
        fake = GateReceipt(
            action=ACTION_DISPATCH_ROUND,
            decision=GateDecision(ok=True, code="GATE0", reason="forged"),
            work_state=ws,
            state_fingerprint="sha256:" + "0" * 24,  # does not match live state
            active_branch=ws.active_branch,
        )
        with self.assertRaises(RuntimeGateBlocked) as ctx:
            require_gate_receipt(fake, context="case1", current=ws, request=_request())
        self.assertEqual(ctx.exception.decision.code, "GATE145")

    # Case 2: replaying a previously valid (stale) receipt against a changed
    # canonical state fails closed.
    def test_case2_replayed_stale_receipt_blocked(self):
        ws_a = _ws()
        receipt_a = _valid_receipt(ws_a)  # legit for ws_a
        ws_b = _ws(current_round=2)  # canonical state changed -> different fingerprint
        with self.assertRaises(RuntimeGateBlocked) as ctx:
            require_gate_receipt(receipt_a, context="case2", current=ws_b, request=_request())
        self.assertEqual(ctx.exception.decision.code, "GATE145")

    # Case 4 + 5: free-form Markdown alone is NOT authority; a canonical
    # machine-state/v1 record is required (GATE146).
    def test_case4_no_machine_record_blocked(self):
        with self.assertRaises(RuntimeGateBlocked) as ctx:
            verify_machine_state_authority(
                "Convergence Review: continue with free-form text only.")
        self.assertEqual(ctx.exception.decision.code, "GATE146")

    def test_case5_freeform_markdown_not_authority(self):
        md = ("# Work Goal\nSome human readable prose.\n"
              "Status: active\nCurrent round: 1/2")
        with self.assertRaises(RuntimeGateBlocked) as ctx:
            verify_machine_state_authority(md)
        self.assertEqual(ctx.exception.decision.code, "GATE146")

    # A parseable but schema-mismatched record also fails closed.
    def test_case5_schema_mismatch_blocked(self):
        bad = '<!-- machine-state/v1 -->\n```json\n{"schema_version": "machine-state/v0", "work_goal_id": "X"}\n```\n'
        with self.assertRaises(RuntimeGateBlocked) as ctx:
            verify_machine_state_authority(bad)
        self.assertEqual(ctx.exception.decision.code, "GATE146")

    # Case 6: a VALID machine state (legit receipt bound to live fingerprint)
    # re-computes to ALLOW at the mutation boundary.
    def test_case6_valid_machine_state_recompute_allowed(self):
        ws = _ws()
        resolver = _resolver(ws)
        receipt = _valid_receipt(ws)  # bound to ws fingerprint
        self.assertTrue(receipt.ok)
        # freshness passes because the receipt fingerprint matches the live state
        self.assertEqual(require_gate_receipt(
            receipt, context="case6", current=ws, request=_request()).ok, True)

    # Case 7: a legitimate receipt but with a mismatched active_branch fails
    # closed (cannot authorize a different branch).
    def test_case7_branch_mismatch_blocked(self):
        ws = _ws()
        receipt = _valid_receipt(ws)
        wrong_branch = GateReceipt(
            action=receipt.action, decision=receipt.decision,
            work_state=receipt.work_state,
            state_fingerprint=receipt.state_fingerprint,
            active_branch="someone-else/branch",
        )
        with self.assertRaises(RuntimeGateBlocked) as ctx:
            require_gate_receipt(wrong_branch, context="case7", current=ws, request=_request())
        self.assertEqual(ctx.exception.decision.code, "GATE145")

    # Case 8a: the CLI / mutate_adapter_target real write path completes a
    # controlled write under a valid canonical state (mutation-boundary recompute).
    def test_case8_adapter_write_controlled_closure_writes(self):
        fx = Fixture()
        try:
            _configure_routes(fx)
            fx.save_registry()
            _write_template(fx)
            _write_manifest_with_static_owner(fx, [_base_adapter()])
            # render a real adapter result (read-only) for the write path
            registry = Registry.load(fx.root)
            result = render_agent_adapter(
                registry, adapter_id="opencode-huayan-projection",
                route_id="ui.qml", phase="implement",
                changed_paths=["apps/a.qml"],
            )
            self.assertFalse(result.blocked)
            ws = _ws()
            resolver = _resolver(ws)
            receipt = _valid_receipt(ws)
            ok, msg, _ = mutate_adapter_target(
                registry,
                adapter_id="opencode-huayan-projection", route_id="ui.qml",
                phase="implement", changed_paths=["apps/a.qml"],
                resolver=resolver, req=_request(),
                gate_receipt=receipt,
            )
            self.assertTrue(ok, msg)
            self.assertIn("WRITTEN", msg)
            self.assertIn("runtime_gate_receipt=", msg)
        finally:
            fx.close()


class Round2AuthorityClosureTests(unittest.TestCase):
    def test_f1_machine_record_overrides_contradictory_markdown(self):
        resolver = ProductionShapeWorkStateResolver(
            "- Work Goal ID: WRONG\n- Status: completed\n- Max Rounds: 99",
            ["Status: completed", _machine_record_text()],
            active_pr=2298,
            head_sha="50eba1adc5019c6e0b0da1c0afb9e8ddcb9a968d",
            require_machine_authority=True,
        )
        ws = resolver.resolve(issue=2297, pr=2298)
        self.assertTrue(ws.machine_authority_verified)
        self.assertEqual(ws.work_goal_id, "AI-L4-AUTHORITY-RECEIPT-01")
        self.assertEqual(ws.status, "active")
        self.assertEqual(ws.current_round, 1)

    def test_f1_pr_markdown_cannot_override_issue_authority_timeline(self):
        issue_record = _machine_record_text(status="active")
        pr_record = _machine_record_text(status="completed")
        resolver = ProductionShapeWorkStateResolver(
            "human issue body", [issue_record], pr_body=pr_record,
            active_pr=2298,
            head_sha="50eba1adc5019c6e0b0da1c0afb9e8ddcb9a968d",
            require_machine_authority=True,
        )
        ws = resolver.resolve(issue=2297, pr=2298)
        self.assertEqual(ws.status, "active")

    def test_f1_missing_machine_record_blocks_mutation(self):
        resolver = ProductionShapeWorkStateResolver(
            "- Work Goal ID: AI-L4-AUTHORITY-RECEIPT-01\n- Status: active",
            [], require_machine_authority=True,
        )
        ws = resolver.resolve(issue=2297, pr=2298)
        receipt = resolve_runtime_gate(
            ActionRequest(ACTION_DISPATCH_ROUND, issue=2297, pr=2298), ws)
        self.assertFalse(receipt.ok)
        self.assertEqual(receipt.code, "GATE146")

    def test_case6_valid_convergence_machine_record_allows_dispatch(self):
        text = _machine_record_text(
            current_round=2, max_rounds=2, convergence_decision="continue")
        resolver = ProductionShapeWorkStateResolver(
            "human Markdown says stop", [text], active_pr=2298,
            head_sha="50eba1adc5019c6e0b0da1c0afb9e8ddcb9a968d",
            require_machine_authority=True,
        )
        ws = resolver.resolve(issue=2297, pr=2298)
        receipt = resolve_runtime_gate(
            ActionRequest(ACTION_DISPATCH_ROUND, issue=2297, pr=2298), ws)
        self.assertTrue(receipt.ok, receipt.decision.reason)

    def test_f3_duplicate_record_in_one_carrier_blocks(self):
        duplicate = _machine_record_text() + _machine_record_text()
        with self.assertRaises(RuntimeGateBlocked) as ctx:
            verify_machine_state_authority(duplicate)
        self.assertEqual(ctx.exception.decision.code, "GATE146")

    def test_f4_none_bindings_are_not_wildcards(self):
        ws = _ws()
        fake = GateReceipt(
            action=ACTION_DISPATCH_ROUND,
            decision=GateDecision(ok=True, code="GATE0", reason="forged"),
            work_state=ws,
            state_fingerprint=None,
            active_branch=None,
        )
        with self.assertRaises(RuntimeGateBlocked) as ctx:
            require_gate_receipt(fake, context="f4", current=ws, request=_request())
        self.assertEqual(ctx.exception.decision.code, "GATE145")

    def test_f4_head_change_invalidates_receipt(self):
        ws_a = _ws()
        receipt = _valid_receipt(ws_a)
        ws_b = _ws(head_sha="a" * 40)
        with self.assertRaises(RuntimeGateBlocked) as ctx:
            require_gate_receipt(receipt, context="head-change", current=ws_b,
                                 request=_request())
        self.assertEqual(ctx.exception.decision.code, "GATE145")

    def test_f2_production_shaped_selector_preserved_through_real_write(self):
        fx = Fixture()
        try:
            _configure_routes(fx)
            fx.save_registry()
            _write_template(fx)
            _write_manifest_with_static_owner(fx, [_base_adapter()])
            registry = Registry.load(fx.root)
            resolver = ProductionShapeWorkStateResolver(
                "human-only legacy text", [_machine_record_text()],
                active_pr=2298,
                head_sha="50eba1adc5019c6e0b0da1c0afb9e8ddcb9a968d",
                require_machine_authority=True,
            )
            req = ActionRequest(ACTION_DISPATCH_ROUND, issue=2297, pr=2298)
            receipt = resolve_runtime_gate(
                req, resolver.resolve(issue=req.issue, pr=req.pr))
            ok, msg, _ = mutate_adapter_target(
                registry,
                adapter_id="opencode-huayan-projection", route_id="ui.qml",
                phase="implement", changed_paths=["apps/a.qml"],
                resolver=resolver, req=req, gate_receipt=receipt,
            )
            self.assertTrue(ok, msg)
            self.assertIn("runtime_gate_receipt=", msg)

            missing = ProductionShapeWorkStateResolver(
                "Status: active", [], require_machine_authority=True)
            ok, msg, _ = mutate_adapter_target(
                registry,
                adapter_id="opencode-huayan-projection", route_id="ui.qml",
                phase="implement", changed_paths=["apps/a.qml"],
                resolver=missing, req=req, gate_receipt=receipt,
            )
            self.assertFalse(ok)
            self.assertIn("GATE146", msg)
        finally:
            fx.close()

    # Case 8b: under an illegal (BLOCKed) canonical state the write fails closed.
    def test_case8_blocked_state_write_fails_closed(self):
        fx = Fixture()
        try:
            _configure_routes(fx)
            fx.save_registry()
            _write_template(fx)
            _write_manifest_with_static_owner(fx, [_base_adapter()])
            registry = Registry.load(fx.root)
            ws = _ws()
            resolver = _resolver(ws)
            # Forge a request whose recompute is BLOCKED: no canonical allow.
            blocked_state = WorkState(
                issue=2297, pr=None, status="completed",
                work_goal_id="AI-L4-AUTHORITY-RECEIPT-01",
                allowed_next_actions=frozenset(), current_round=1, max_rounds=2,
                active_branch="chore/l4-authority-receipt-2297",
                state_fingerprint=None,
            )
            blocked_resolver = _resolver(blocked_state)
            ok, msg, _ = mutate_adapter_target(
                registry,
                adapter_id="opencode-huayan-projection", route_id="ui.qml",
                phase="implement", changed_paths=["apps/a.qml"],
                resolver=blocked_resolver,
                req=_request(),
                gate_receipt=_valid_receipt(ws),
            )
            self.assertFalse(ok)
            self.assertIn("blocked", msg)
        finally:
            fx.close()

    # Direct surface: atomic_write_target recomputes and rejects a mismatched
    # caller receipt even when one is supplied (no trust of caller input).
    def test_direct_atomic_write_rejects_mismatched_receipt(self):
        fx = Fixture()
        try:
            _configure_routes(fx)
            fx.save_registry()
            _write_template(fx)
            _write_manifest_with_static_owner(fx, [_base_adapter()])
            registry = Registry.load(fx.root)
            result = render_agent_adapter(
                registry, adapter_id="opencode-huayan-projection",
                route_id="ui.qml", phase="implement",
                changed_paths=["apps/a.qml"],
            )
            ws = _ws()
            resolver = _resolver(ws)
            fake = GateReceipt(
                action=ACTION_DISPATCH_ROUND,
                decision=GateDecision(ok=True, code="GATE0", reason="forged"),
                work_state=ws,
                state_fingerprint="sha256:" + "f" * 24,
                active_branch=ws.active_branch,
            )
            ok, msg = atomic_write_target(
                registry, result, resolver=resolver,
                req=_request(), gate_receipt=fake)
            self.assertFalse(ok)
            self.assertIn("runtime-gate", msg)
        finally:
            fx.close()


# ---------------------------------------------------------------------------
# AI-L4-LEGACY-BOOTSTRAP-01 (#2318): explicit legacy bootstrap channel.
# Round 2 / Review 5036018815 (B1..B4).
# ---------------------------------------------------------------------------
_PRE_ROLLOUT_CREATED = "2026-08-20T00:00:00Z"  # strictly before #2297 rollout
_POST_ROLLOUT_CREATED = "2026-08-27T00:00:00Z"  # at/after #2297 rollout
_LEGACY_PR = 9
_LEGACY_HEAD_SHA = "0" * 40


# Body carries the stable scalar identity fields (no prose-promoted scope /
# route). The Coordinator record comment carries the status / branch / pr /
# round / scope identity / dod / action policy.
_LEGACY_BODY = (
    "- Work Goal ID: AI-LEGACY-WG-01\n"
    "- Max Rounds: 3\n"
    "- Route: code.cpp\n"
    "- Scope Identity: issue-9:in-scope-v1\n"
    "- DOD Identity: DOD-LEGACY\n"
    "- Status: active\n"
)


# A canonical Coordinator/Owner legacy migration record (B3 marker).
_LEGACY_COORD_COMMENT = (
    "Coordinator record (legacy migration)\n"
    "Status: active\n"
    "Branch: `fix/legacy-%d`\n"
    "PR: #%d\n"
    "Current round authorization: 1/3\n"
    "Scope Identity: issue-9:in-scope-v1\n"
    "DOD Identity: DOD-LEGACY\n"
    "Allowed actions: dispatch-round\n"
    "Forbidden actions: switch-work, create-branch, create-pr\n"
) % (_LEGACY_PR, _LEGACY_PR)


# #2324 H4/B4 (final convergence): a genuine no-PR bootstrap record declares a
# branch but NO active PR, so it follows the H4 branch-identity proof and does
# not trip the "unverified active_pr in no-PR path" fail-closed gate.
_LEGACY_COORD_COMMENT_NO_PR = (
    "Coordinator record (legacy migration)\n"
    "Status: active\n"
    "Branch: `fix/legacy-%d`\n"
    "Current round authorization: 1/3\n"
    "Scope Identity: issue-9:in-scope-v1\n"
    "DOD Identity: DOD-LEGACY\n"
    "Allowed actions: dispatch-round\n"
    "Forbidden actions: switch-work, create-branch, create-pr\n"
) % _LEGACY_PR


# An ORDINARY (non-Coordinator) comment with machine-looking fields: it must NOT
# become bootstrap Authority (B3).
_LEGACY_ORDINARY_COMMENT = (
    "Status: active\nBranch: `fix/legacy-9`\nPR: #9\nRoute: `code.cpp`\n"
    "Current round authorization: 1/3\n"
)


def _fake_gh_legacy(issue, comments=None, body=_LEGACY_BODY,
                    created=_PRE_ROLLOUT_CREATED, pr_data=None):
    """Fake `gh api` covering issue + comments + (optional) pulls/{pr}."""
    if comments is None:
        comments = [{"body": _LEGACY_COORD_COMMENT, "user": {"login": "skawu"}}]
    payload = json.dumps(comments)
    data = {"state": "open", "body": body, "created_at": created,
            "user": {"login": "skawu"}}

    def gh(cmd):
        args = list(cmd)
        url = args[2]
        if "pulls/%d" % _LEGACY_PR in url:
            if pr_data is None:
                return 1, "", "unexpected"
            return 0, json.dumps(pr_data), ""
        if "issues/%d/comments" % issue in url:
            return 0, payload, ""
        if "issues/%d" % issue in url:
            return 0, json.dumps(data), ""
        return 1, "", "unexpected"
    return gh


def _pr_data(ref="fix/legacy-%d" % _LEGACY_PR, sha=_LEGACY_HEAD_SHA,
             state="open", issue_number=_LEGACY_PR, base_ref="main",
             closing=None):
    # #2324 H3 (final convergence): a canonical PR must be OPEN, carry a base,
    # have `number == selector`, and mechanically close the bootstrap Issue via
    # an explicit `closes|fixes|resolves #<issue>` keyword (word-boundary) in the
    # title/body. An incidental title/`issue_number` reference is NOT canonical.
    if closing is None:
        closing = "#%d" % _LEGACY_PR
    return {"state": state, "number": _LEGACY_PR, "issue_number": issue_number,
            "title": "Fix legacy bootstrap closes %s" % closing,
            "base": {"ref": base_ref},
            "head": {"ref": ref, "sha": sha}}


class LegacyBootstrapTests(unittest.TestCase):
    # B2: candidate binds branch/head/pr to the LIVE PR facts; head_sha is the
    # live PR head, never the bootstrap workspace `git HEAD`.
    def test_bootstrap_binds_live_pr_facts(self):
        gh = _fake_gh_legacy(9, pr_data=_pr_data())
        res = bootstrap_legacy_machine_state(
            issue=9, pr=_LEGACY_PR, gh_cmd=gh,
            git_cmd=lambda c: (0, "workspace-head-ignore", ""))
        self.assertTrue(res.ok, res.diagnostics)
        self.assertEqual(res.candidate.active_pr, _LEGACY_PR)
        self.assertEqual(res.candidate.active_branch, "fix/legacy-9")
        self.assertEqual(res.candidate.head_sha, _LEGACY_HEAD_SHA)
        # deterministic: running twice yields the same candidate
        res2 = bootstrap_legacy_machine_state(
            issue=9, pr=_LEGACY_PR, gh_cmd=_fake_gh_legacy(9, pr_data=_pr_data()),
            git_cmd=lambda c: (0, "a" * 40, ""))
        self.assertEqual(res.candidate, res2.candidate)

    # B2: a parsed branch that differs from the live PR head.ref must BLOCK.
    def test_bootstrap_pr_head_mismatch_blocks(self):
        gh = _fake_gh_legacy(9, pr_data=_pr_data(ref="other/branch"))
        res = bootstrap_legacy_machine_state(
            issue=9, pr=_LEGACY_PR, gh_cmd=gh,
            git_cmd=lambda c: (0, "a" * 40, ""))
        self.assertFalse(res.ok)
        self.assertEqual(res.block_code, "GATE147")
        self.assertIn("active_branch", res.unresolved_fields)

    # B2: the bootstrap workspace `git HEAD` must NOT become the candidate head
    # when a live PR is present.
    def test_bootstrap_workspace_head_not_used_with_pr(self):
        gh = _fake_gh_legacy(9, pr_data=_pr_data(sha=_LEGACY_HEAD_SHA))
        res = bootstrap_legacy_machine_state(
            issue=9, pr=_LEGACY_PR, gh_cmd=gh,
            git_cmd=lambda c: (0, "b" * 40, ""))
        self.assertTrue(res.ok)
        # head_sha comes from the live PR head.sha, NOT the workspace HEAD.
        self.assertEqual(res.candidate.head_sha, _LEGACY_HEAD_SHA)
        self.assertNotEqual(res.candidate.head_sha, "b" * 40)

    # B2-PROD: when the live PR is a valid canonical OPEN PR, active_branch is
    # bound to PR head.ref and MUST NOT leave a stale `unresolved` flag.
    def test_bootstrap_canonical_pr_clears_active_branch_unresolved(self):
        # authority Branch matches the live PR head.ref; PR canonical binding
        # must NOT leave a stale `active_branch` flag in unresolved_fields.
        gh = _fake_gh_legacy(9, pr_data=_pr_data(ref="fix/legacy-9"))
        res = bootstrap_legacy_machine_state(
            issue=9, pr=_LEGACY_PR, gh_cmd=gh,
            git_cmd=lambda c: (0, "a" * 40, ""))
        self.assertTrue(res.ok, res.unresolved_fields)
        self.assertEqual(res.candidate.active_branch, "fix/legacy-9")
        self.assertNotIn("active_branch", res.unresolved_fields)

    # B2-PROD: a PR that is NOT a valid canonical OPEN PR for the Issue (here
    # merged/closed) must BLOCK — never silently bind stale/foreign facts.
    def test_bootstrap_non_canonical_pr_blocks(self):
        gh = _fake_gh_legacy(9, pr_data=_pr_data(state="merged"))
        res = bootstrap_legacy_machine_state(
            issue=9, pr=_LEGACY_PR, gh_cmd=gh,
            git_cmd=lambda c: (0, "a" * 40, ""))
        self.assertFalse(res.ok)
        self.assertEqual(res.block_code, "GATE147")
        self.assertIn("active_pr", res.unresolved_fields)
        self.assertIn("active_branch", res.unresolved_fields)

    # B2-PROD: a PR whose body/title does NOT reference the bootstrap Issue is
    # not canonical and must BLOCK.
    def test_bootstrap_pr_unrelated_to_issue_blocks(self):
        pr = _pr_data()
        pr["title"] = "Unrelated refactor"
        pr["issue_number"] = 999
        gh = _fake_gh_legacy(9, pr_data=pr)
        res = bootstrap_legacy_machine_state(
            issue=9, pr=_LEGACY_PR, gh_cmd=gh,
            git_cmd=lambda c: (0, "a" * 40, ""))
        self.assertFalse(res.ok)
        self.assertEqual(res.block_code, "GATE147")

    # Precise marker (Review 5036464740): ordinary prose that merely *mentions*
    # Coordinator/Owner/legacy MUST NOT become machine authority. Only an
    # explicit, anchored record-kind marker qualifies.
    def test_bootstrap_prose_mention_not_authority(self):
        prose = (
            "Owner approved the bootstrap. The Coordinator will handle legacy "
            "migration. Branch: `fix/legacy-9`\nPR: #9\n"
            "Current round authorization: 1/3\nStatus: active\n"
            "Scope Identity: issue-9:in-scope-v1\nDOD Identity: DOD-LEGACY\n"
        )
        gh = _fake_gh_legacy(9, comments=[{"body": prose}])
        res = bootstrap_legacy_machine_state(
            issue=9, gh_cmd=gh, git_cmd=lambda c: (0, "a" * 40, ""))
        self.assertFalse(res.ok)
        self.assertEqual(res.block_code, "GATE147")
        self.assertIsNone(res.candidate)

    # B1: a post-rollout Issue missing its machine-state is a defect, not legacy.
    def test_bootstrap_post_rollout_issue_blocks(self):
        gh = _fake_gh_legacy(9, created=_POST_ROLLOUT_CREATED)
        res = bootstrap_legacy_machine_state(
            issue=9, gh_cmd=gh, git_cmd=lambda c: (0, "a" * 40, ""))
        self.assertFalse(res.ok)
        self.assertEqual(res.block_code, "GATE147")
        self.assertIsNone(res.candidate)

    # B3: an ordinary (non-Coordinator) comment writing Route/Branch/Status
    # must NOT become bootstrap authority.
    def test_bootstrap_ordinary_comment_not_authority(self):
        body = (
            "- Work Goal ID: AI-LEGACY-WG-01\n"
            "- Max Rounds: 3\n"
        )
        gh = _fake_gh_legacy(9, comments=[{"body": _LEGACY_ORDINARY_COMMENT}],
                             body=body)
        res = bootstrap_legacy_machine_state(
            issue=9, gh_cmd=gh, git_cmd=lambda c: (0, "a" * 40, ""))
        self.assertFalse(res.ok)
        self.assertEqual(res.block_code, "GATE147")
        # the ordinary comment's Route/Branch/Status/round are NOT Authority.
        self.assertIn("route", res.unresolved_fields)
        self.assertIn("status", res.unresolved_fields)
        self.assertIn("active_branch", res.unresolved_fields)
        self.assertIn("current_round", res.unresolved_fields)

    # B3 (Round 2/2, Review 5036367328): an explicit `Max Rounds:` label in a
    # non-marker Execution Evidence comment (e.g. #2291 comment 5421111596
    # "Max Rounds: 5") MUST be mechanically recoverable, even though that
    # comment is NOT a Coordinator Authority record. `current_round` /
    # `work_goal_id` / `dod_identity` stay marker/body-bound (never inferred).
    def test_bootstrap_max_rounds_label_from_non_marker_comment(self):
        # #2324 H1 (final convergence): a NON-marker comment carrying `Max Rounds:
        # 5` must NOT become machine authority. Only the strict Authority record
        # (authorization 1/3 -> max_rounds=3) resolves max_rounds.
        body = (
            "- Work Goal ID: AI-LEGACY-WG-01\n"
            "- Route: code.cpp\n"
            "- Scope Identity: issue-9:in-scope-v1\n"
            "- DOD Identity: DOD-LEGACY\n"
            "- Status: active\n"
        )
        evidence = (
            "## Execution Evidence / Write-back — #9\n"
            "- Max Rounds: 5\n"  # explicit label, NON-marker carrier
        )
        marker = _LEGACY_COORD_COMMENT_NO_PR  # max_rounds=3 from authorization
        gh = _fake_gh_legacy(
            9,
            comments=[
                {"body": marker, "user": {"login": "skawu"}},
                {"body": evidence, "user": {"login": "skawu"}},
            ],
            body=body,
        )
        res = bootstrap_legacy_machine_state(
            issue=9, gh_cmd=gh, git_cmd=lambda c: (0, "a" * 40, ""))
        self.assertTrue(res.ok, res.unresolved_fields)
        # max_rounds comes from the STRICT Authority, never the non-marker comment.
        self.assertEqual(res.candidate.max_rounds, 3)
        self.assertNotIn("max_rounds", res.unresolved_fields)
        # other fields still bound to canonical sources (not the non-marker comment)
        self.assertEqual(res.candidate.current_round, 1)  # from marker Auth
        self.assertEqual(res.candidate.work_goal_id, "AI-LEGACY-WG-01")
        self.assertEqual(res.candidate.dod_identity, "DOD-LEGACY")

    # #2324 H1 (final convergence): conflicting `Max Rounds:` labels in NON-marker
    # evidence comments must be IGNORED (they are not machine authority). Only a
    # strict Authority record resolves max_rounds; no conflict, no guessing.
    def test_bootstrap_max_rounds_label_conflict_blocks(self):
        body = (
            "- Work Goal ID: AI-LEGACY-WG-01\n"
            "- Route: code.cpp\n"
            "- Scope Identity: issue-9:in-scope-v1\n"
            "- DOD Identity: DOD-LEGACY\n"
            "- Status: active\n"
        )
        c1 = "## Evidence A\n- Max Rounds: 5\n"
        c2 = "## Evidence B\n- Max Rounds: 7\n"
        gh = _fake_gh_legacy(
            9,
            comments=[
                {"body": _LEGACY_COORD_COMMENT_NO_PR,
                 "user": {"login": "skawu"}},
                {"body": c1, "user": {"login": "skawu"}},
                {"body": c2, "user": {"login": "skawu"}},
            ],
            body=body,
        )
        res = bootstrap_legacy_machine_state(
            issue=9, gh_cmd=gh, git_cmd=lambda c: (0, "a" * 40, ""))
        # max_rounds=3 from the strict Authority; non-marker conflicts ignored.
        self.assertTrue(res.ok, res.unresolved_fields)
        self.assertEqual(res.candidate.max_rounds, 3)
        self.assertNotIn("max_rounds", res.unresolved_fields)

    # B3: conflicting Authority values across two Coordinator records must BLOCK
    # (no last-wins).
    def test_bootstrap_conflicting_authority_blocks(self):
        other = _LEGACY_COORD_COMMENT.replace("Status: active", "Status: blocked")
        gh = _fake_gh_legacy(9, comments=[
            {"body": _LEGACY_COORD_COMMENT, "user": {"login": "skawu"}},
            {"body": other, "user": {"login": "skawu"}},
        ])
        res = bootstrap_legacy_machine_state(
            issue=9, gh_cmd=gh, git_cmd=lambda c: (0, "a" * 40, ""))
        self.assertFalse(res.ok)
        self.assertEqual(res.block_code, "GATE147")
        self.assertIn("status", res.unresolved_fields)

    # B3: `Candidate Route ID` must NOT satisfy canonical `route`.
    def test_bootstrap_candidate_route_not_canonical(self):
        body = (
            "- Work Goal ID: AI-LEGACY-WG-01\n"
            "- Max Rounds: 3\n"
            "- Candidate Route ID: code.cpp\n"
        )
        gh = _fake_gh_legacy(9, comments=[], body=body)
        res = bootstrap_legacy_machine_state(
            issue=9, gh_cmd=gh, git_cmd=lambda c: (0, "a" * 40, ""))
        self.assertFalse(res.ok)
        self.assertEqual(res.block_code, "GATE147")
        self.assertIn("route", res.unresolved_fields)

    # B3: prose `In Scope` must NOT silently become a stable scope_identity.
    def test_bootstrap_prose_in_scope_not_scope_identity(self):
        body = (
            "- Work Goal ID: AI-LEGACY-WG-01\n"
            "- Max Rounds: 3\n"
            "## In Scope\nfoo, bar\n"
        )
        gh = _fake_gh_legacy(9, comments=[], body=body)
        res = bootstrap_legacy_machine_state(
            issue=9, gh_cmd=gh, git_cmd=lambda c: (0, "a" * 40, ""))
        self.assertFalse(res.ok)
        self.assertEqual(res.block_code, "GATE147")
        self.assertIn("scope_identity", res.unresolved_fields)

    # B4: Issue open but status has NO unique Authority -> BLOCK (no guessing).
    def test_bootstrap_open_without_status_blocks(self):
        body = (
            "- Work Goal ID: AI-LEGACY-WG-01\n"
            "- Max Rounds: 3\n"
            "- Route: code.cpp\n"
            "- Scope Identity: issue-9:in-scope-v1\n"
            "- DOD Identity: DOD-LEGACY\n"
        )
        gh = _fake_gh_legacy(9, comments=[], body=body)
        res = bootstrap_legacy_machine_state(
            issue=9, gh_cmd=gh, git_cmd=lambda c: (0, "a" * 40, ""))
        self.assertFalse(res.ok)
        self.assertEqual(res.block_code, "GATE147")
        self.assertIn("status", res.unresolved_fields)

    # B4 / H2 (final convergence): missing action policy must NOT yield a
    # permissive executable candidate. Uses a genuine no-PR authority record so
    # the fail-closed action-policy check is what trips GATE147.
    def test_bootstrap_missing_action_policy_blocks(self):
        no_policy = _LEGACY_COORD_COMMENT_NO_PR.replace(
            "Allowed actions: dispatch-round\nForbidden actions: switch-work, "
            "create-branch, create-pr\n", "")
        gh = _fake_gh_legacy(9, comments=[{"body": no_policy}])
        res = bootstrap_legacy_machine_state(
            issue=9, gh_cmd=gh, git_cmd=lambda c: (0, "a" * 40, ""))
        self.assertFalse(res.ok)
        self.assertEqual(res.block_code, "GATE147")
        self.assertIn("allowed_actions", res.unresolved_fields)
        self.assertIn("forbidden_actions", res.unresolved_fields)

    def test_bootstrap_generates_deterministic_candidate(self):
        gh = _fake_gh_legacy(9, pr_data=_pr_data())
        res = bootstrap_legacy_machine_state(
            issue=9, pr=_LEGACY_PR, gh_cmd=gh,
            git_cmd=lambda c: (0, "a" * 40, ""))
        self.assertTrue(res.ok, res.diagnostics)
        self.assertIsNone(res.block_code)
        self.assertEqual(list(res.unresolved_fields), [])
        self.assertIsNotNone(res.candidate)
        self.assertIsNotNone(res.candidate_text)
        # candidate is strictly machine-state/v1 and round-trips via existing parser
        reparsed = parse_machine_state_record(res.candidate_text)
        self.assertIsNotNone(reparsed)
        self.assertEqual(reparsed.work_goal_id, "AI-LEGACY-WG-01")
        self.assertEqual(reparsed.carrier_issue, 9)
        self.assertEqual(reparsed.route, "code.cpp")
        self.assertEqual(reparsed.current_round, 1)
        self.assertEqual(reparsed.max_rounds, 3)
        self.assertEqual(reparsed.active_pr, _LEGACY_PR)
        self.assertEqual(reparsed.active_branch, "fix/legacy-9")
        self.assertEqual(reparsed.head_sha, _LEGACY_HEAD_SHA)
        # authority verification consumes the candidate directly
        self.assertEqual(
            verify_machine_state_authority(res.candidate_text).work_goal_id,
            "AI-LEGACY-WG-01")
        # deterministic: running twice yields the same candidate
        res2 = bootstrap_legacy_machine_state(
            issue=9, pr=_LEGACY_PR, gh_cmd=_fake_gh_legacy(9, pr_data=_pr_data()),
            git_cmd=lambda c: (0, "a" * 40, ""))
        self.assertEqual(res.candidate, res2.candidate)

    def test_bootstrap_ambiguous_fields_block_no_guess(self):
        # #2291-shaped: canonical fields are absent -> BLOCK with the exact list.
        empty_body = "## Some legacy prose\nStatus: active"
        res = bootstrap_legacy_machine_state(
            issue=9, gh_cmd=_fake_gh_legacy(9, comments=[], body=empty_body),
            git_cmd=lambda c: (0, "a" * 40, ""))
        self.assertFalse(res.ok)
        self.assertEqual(res.block_code, "GATE147")
        self.assertIsNone(res.candidate)
        for field in ("work_goal_id", "current_round", "max_rounds", "dod_identity"):
            self.assertIn(field, res.unresolved_fields, f"{field} must be listed")

    def test_bootstrap_new_task_with_machine_state_not_eligible(self):
        # A task that already carries machine-state must NOT auto-enter bootstrap.
        new_body = _machine_record_text()
        res = bootstrap_legacy_machine_state(
            issue=9, gh_cmd=_fake_gh_legacy(9, comments=[], body=new_body),
            git_cmd=lambda c: (0, "a" * 40, ""))
        self.assertFalse(res.ok)
        self.assertEqual(res.block_code, "GATE147")
        self.assertIsNone(res.candidate)

    def test_bootstrap_closed_issue_not_eligible(self):
        closed_body = _LEGACY_BODY
        gh = _fake_gh_legacy(9, comments=[], body=closed_body)

        def closed_gh(cmd):
            args = list(cmd)
            if "issues/9" in args[2] and "comments" not in args[2]:
                import json as _json
                return 0, _json.dumps({"state": "closed", "body": closed_body,
                                       "created_at": _PRE_ROLLOUT_CREATED}), ""
            return gh(cmd)
        res = bootstrap_legacy_machine_state(
            issue=9, gh_cmd=closed_gh, git_cmd=lambda c: (0, "a" * 40, ""))
        self.assertFalse(res.ok)
        self.assertEqual(res.block_code, "GATE147")
        self.assertIn("status", res.unresolved_fields)

    def test_bootstrap_never_writes_and_no_caller_fields(self):
        # The channel is read-only: it returns a candidate, it does not mutate
        # GitHub. No caller-supplied field value is accepted (only selectors).
        # Uses a genuine no-PR authority record (H4 branch proof) so the
        # bootstrap is a valid no-PR candidate.
        gh = _fake_gh_legacy(
            9, comments=[{"body": _LEGACY_COORD_COMMENT_NO_PR,
                          "user": {"login": "skawu"}}])
        res = bootstrap_legacy_machine_state(
            issue=9, gh_cmd=gh, git_cmd=lambda c: (0, "a" * 40, ""))
        self.assertTrue(res.ok, res.diagnostics)
        # candidate uses the existing MachineStateRecord schema (no second schema)
        self.assertEqual(res.candidate.schema_version, "machine-state/v1")


if __name__ == "__main__":
    raise SystemExit(unittest.main())
