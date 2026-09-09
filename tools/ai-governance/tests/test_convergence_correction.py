"""#2678: focused hermetic matrix for max-round Convergence reauthorization.

Every test is transport-free (GitHub reads are patched); each refusal carries
its deterministic machine reason.  This AT touches only the governance control
plane: no product/build source is read or written.
"""
import sys
import unittest
from pathlib import Path
from unittest import mock

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import native_v2_owner as owner
import owner_disposition as disp
from agent_governance import work_control_v2 as wc
from agent_governance import work_control_v2_owner as wo

HEAD = "b" * 40
OLD_DISPATCH = "d" * 32
PR = 2676
ISSUE = 960
RESULT_ID = "56579406-e690-426d-aaf2-c077d4de6cb6"
DISPOSITION_ID = "3d7481bc-2d0f-4383-ad83-0059a2a92b3e"
INSTRUCTION_REF = "5596406557"


def _control(**over):
    base = dict(
        revision=4, work_goal_id="WG", issue=ISSUE, package_id="PKG",
        state=wc.STATE_BLOCKED, dispatch_id=OLD_DISPATCH, round=3,
        max_rounds=3, mode=wc.MODE_CORRECTION, priority="P0", queue_order=25,
        executor_profile="HR-DEV-01", route="code.cpp",
        dependencies={"issues": [], "prs": []}, base_policy="remote-main-at-claim",
        owner_gate="not-required", planned_exit="waiting-review",
        correction={"pr": PR, "reviewed_head": HEAD, "instruction_ref": "x"})
    base.update(over)
    return wc.WorkControlV2(**base)


def _body(control, max_rounds_marker=3):
    return ("Task body\nMax Rounds: %d\n" % max_rounds_marker) \
        + wc.render_work_control(control)


def _replan_disposition(**over):
    payload = dict(
        schema_version=2, disposition_id=DISPOSITION_ID, issue=ISSUE,
        result_id=RESULT_ID, dispatch_id=OLD_DISPATCH, head_sha=HEAD,
        owner_role="HR-02", action="replan", next_stage="correction",
        human_owner_required=False, note="convergence replan",
        additional_rounds=1, published_at="2026-09-09T05:40:00+00:00")
    payload.update(over)
    return payload


def _replan_comment(**over):
    return {"id": 9101, "body": disp.render_disposition(_replan_disposition(**over))}


def _raw_replan_comment(**over):
    """Render WITHOUT validate: exercises malformed/budget drift evidence."""
    payload = _replan_disposition(**over)
    import json
    return {"id": 9102, "body": disp.DISPOSITION_MARKER + "\n```json\n"
            + json.dumps({disp.DISPOSITION_PAYLOAD_KEY: payload},
                         ensure_ascii=False, indent=2, sort_keys=True)
            + "\n```"}


def _result_comment(**over):
    import native_v2_result as nvr
    kw = dict(issue=ISSUE, work_goal_id="WG", package_id="PKG",
              dispatch_id=OLD_DISPATCH, status=wc.RESULT_WAITING_REVIEW,
              round=3, agent_id="codebuddy-maoxu-huayan-ws-main",
              evidence={"bounded": "evidence"}, active_pr=PR, head_sha=HEAD,
              owner_role="HR-05", question_or_action="q",
              recommended_next_action="n")
    rid = over.pop("result_id", RESULT_ID)
    result = nvr.build_result(**kw)
    result["result_id"] = rid
    return {"id": 9100, "body": nvr.render_result(result)}


def _fake_gh(pr_state="open", pr_head=HEAD):
    def fake(cmd, ctx):
        target = cmd[2] if len(cmd) > 2 else ""
        if target.endswith("/pulls/%d" % PR):
            return {"state": pr_state, "head": {"sha": pr_head}}
        raise AssertionError("unexpected gh call: %r" % (cmd,))
    return fake


class _Base(unittest.TestCase):
    def setUp(self, *, comments=None, pr_state="open", pr_head=HEAD):
        self.comments = comments if comments is not None else [
            _result_comment(), _replan_comment()]
        patches = [
            mock.patch.object(owner, "read_issue",
                              lambda issue, gh: {"state": "open"}),
            mock.patch.object(owner, "read_issue_comments",
                              lambda issue: self.comments),
            mock.patch.object(owner, "_gh_json",
                              _fake_gh(pr_state=pr_state, pr_head=pr_head)),
        ]
        for p in patches:
            p.start()
            self.addCleanup(p.stop)


class TestDispositionReplan(unittest.TestCase):
    """R1: structured, machine-decidable Convergence replan evidence."""

    def test_replan_build_requires_additional_rounds(self):
        with self.assertRaises(disp.DispositionError):
            disp.build_disposition(
                issue=ISSUE, result_id=RESULT_ID, dispatch_id=OLD_DISPATCH,
                head_sha=HEAD, owner_role="HR-02", action="replan",
                next_stage="correction")

    def test_replan_rejects_budget_other_than_one(self):
        with self.assertRaises(disp.DispositionError):
            disp.build_disposition(
                issue=ISSUE, result_id=RESULT_ID, dispatch_id=OLD_DISPATCH,
                head_sha=HEAD, owner_role="HR-02", action="replan",
                next_stage="correction", additional_rounds=2)

    def test_non_replan_rejects_additional_rounds(self):
        with self.assertRaises(disp.DispositionError):
            disp.build_disposition(
                issue=ISSUE, result_id=RESULT_ID, dispatch_id=OLD_DISPATCH,
                head_sha=HEAD, owner_role="HR-02", action="correction",
                next_stage="correction", additional_rounds=1)

    def test_validate_rejects_malformed_replan(self):
        bad = _replan_disposition(additional_rounds="1")
        with self.assertRaises(disp.DispositionError):
            disp.validate_disposition(bad)

    def test_select_returns_exact_replan(self):
        chosen = disp.select_convergence_replan(
            [_replan_disposition()], result_id=RESULT_ID,
            dispatch_id=OLD_DISPATCH, head_sha=HEAD)
        self.assertEqual(chosen["disposition_id"], DISPOSITION_ID)

    def test_select_returns_none_without_replan(self):
        self.assertIsNone(disp.select_convergence_replan(
            [], result_id=RESULT_ID, dispatch_id=OLD_DISPATCH, head_sha=HEAD))

    def test_select_conflicts_on_drifted_head(self):
        drifted = _replan_disposition(head_sha="c" * 40)
        with self.assertRaises(disp.DispositionError):
            disp.select_convergence_replan(
                [drifted], result_id=RESULT_ID,
                dispatch_id=OLD_DISPATCH, head_sha=HEAD)

    def test_select_conflicts_on_duplicate_bindings(self):
        dup = _replan_disposition(disposition_id="other-id")
        with self.assertRaises(disp.DispositionError):
            disp.select_convergence_replan(
                [_replan_disposition(), dup], result_id=RESULT_ID,
                dispatch_id=OLD_DISPATCH, head_sha=HEAD)

    def test_parse_marks_malformed_replan_unreadable(self):
        comment = {"id": 1, "body": disp.DISPOSITION_MARKER
                   + "\n```json\n{\"huayan_owner_disposition_v2\": "
                     "{\"schema_version\": 2, \"action\": \"replan\"}}\n```"}
        readable, parsed = disp.parse_dispositions([comment])
        self.assertFalse(readable)
        self.assertEqual(parsed, [])


class TestConvergenceFacts(_Base):
    """R2 items 1-10 + R3 anti-loop: mechanical eligibility."""

    def test_legal_facts_pass(self):
        out = owner._require_convergence_correction_facts(
            ISSUE, _control(), pr=PR, reviewed_head=HEAD,
            instruction_ref=INSTRUCTION_REF)
        self.assertEqual(out["additional_rounds"], 1)
        self.assertEqual(out["replan_disposition_id"], DISPOSITION_ID)

    def test_blocks_when_round_below_max(self):
        with self.assertRaises(owner.OwnerAdapterError) as ctx:
            owner._require_convergence_correction_facts(
                ISSUE, _control(round=2), pr=PR, reviewed_head=HEAD,
                instruction_ref=INSTRUCTION_REF)
        self.assertIn("B-CONVERGENCE-REAUTH-REQUIRED", str(ctx.exception))

    def test_blocks_when_state_not_decision_source(self):
        with self.assertRaises(owner.OwnerAdapterError) as ctx:
            owner._require_convergence_correction_facts(
                ISSUE, _control(state=wc.STATE_READY), pr=PR,
                reviewed_head=HEAD, instruction_ref=INSTRUCTION_REF)
        self.assertIn("blocked|needs-decision", str(ctx.exception))

    def test_blocks_without_replan_evidence(self):
        self.setUp(comments=[_result_comment()])
        with self.assertRaises(owner.OwnerAdapterError) as ctx:
            owner._require_convergence_correction_facts(
                ISSUE, _control(), pr=PR, reviewed_head=HEAD,
                instruction_ref=INSTRUCTION_REF)
        self.assertIn("B-CONVERGENCE-REAUTH-REQUIRED", str(ctx.exception))

    def test_blocks_on_additional_rounds_not_one(self):
        # malformed/budget-drifted evidence must never be silently parsed:
        # it makes the disposition fact set unreadable => hard BLOCK.
        self.setUp(comments=[_result_comment(),
                             _raw_replan_comment(additional_rounds=2)])
        with self.assertRaises(owner.OwnerAdapterError) as ctx:
            owner._require_convergence_correction_facts(
                ISSUE, _control(), pr=PR, reviewed_head=HEAD,
                instruction_ref=INSTRUCTION_REF)
        self.assertIn("B-CONVERGENCE-REAUTH", str(ctx.exception))

    def test_blocks_when_human_owner_required(self):
        self.setUp(comments=[_result_comment(),
                             _replan_comment(human_owner_required=True)])
        with self.assertRaises(owner.OwnerAdapterError) as ctx:
            owner._require_convergence_correction_facts(
                ISSUE, _control(), pr=PR, reviewed_head=HEAD,
                instruction_ref=INSTRUCTION_REF)
        self.assertIn("Human Owner", str(ctx.exception))

    def test_blocks_on_head_drift(self):
        self.setUp(pr_head="c" * 40)
        with self.assertRaises(owner.OwnerAdapterError) as ctx:
            owner._require_convergence_correction_facts(
                ISSUE, _control(), pr=PR, reviewed_head=HEAD,
                instruction_ref=INSTRUCTION_REF)
        self.assertIn("B-CONVERGENCE-REAUTH-CONFLICT", str(ctx.exception))

    def test_blocks_when_pr_closed(self):
        self.setUp(pr_state="closed")
        with self.assertRaises(owner.OwnerAdapterError) as ctx:
            owner._require_convergence_correction_facts(
                ISSUE, _control(), pr=PR, reviewed_head=HEAD,
                instruction_ref=INSTRUCTION_REF)
        self.assertIn("not open", str(ctx.exception))

    def test_blocks_when_result_binds_other_pr(self):
        with self.assertRaises(owner.OwnerAdapterError) as ctx:
            owner._require_convergence_correction_facts(
                ISSUE, _control(), pr=999, reviewed_head=HEAD,
                instruction_ref=INSTRUCTION_REF)
        self.assertIn("B-CONVERGENCE-REAUTH-CONFLICT", str(ctx.exception))

    def test_blocks_on_newer_result(self):
        newer = _result_comment(dispatch_id="9" * 32,
                                result_id="99999999-2222-3333-4444-555555555555")
        self.setUp(comments=[_result_comment(), _replan_comment(), newer])
        with self.assertRaises(owner.OwnerAdapterError) as ctx:
            owner._require_convergence_correction_facts(
                ISSUE, _control(), pr=PR, reviewed_head=HEAD,
                instruction_ref=INSTRUCTION_REF)
        # two waiting-review generations / a newer Result both BLOCK
        self.assertIn("B-CONVERGENCE-REAUTH-CONFLICT", str(ctx.exception))

    def test_blocks_on_empty_instruction_ref(self):
        with self.assertRaises(owner.OwnerAdapterError) as ctx:
            owner._require_convergence_correction_facts(
                ISSUE, _control(), pr=PR, reviewed_head=HEAD,
                instruction_ref="")
        self.assertIn("B-CONVERGENCE-REAUTH-REQUIRED", str(ctx.exception))


class TestConvergenceTransition(unittest.TestCase):
    """R2 transaction: round/max extension with static marker sync, no reset."""

    def _prepare(self, **control_over):
        control = _control(**control_over)
        body = _body(control)
        expected = wo.expected_authority(ISSUE, body)
        return control, wo.prepare_convergence_correction(
            body, expected, pr=PR, reviewed_head=HEAD,
            instruction_ref=INSTRUCTION_REF)

    def test_transition_extends_round_and_max(self):
        old, mutation = self._prepare()
        new = mutation.new_control
        self.assertEqual(new.round, old.round + 1)
        self.assertEqual(new.max_rounds, old.max_rounds + 1)
        self.assertEqual(new.revision, old.revision + 1)
        self.assertNotEqual(new.dispatch_id, old.dispatch_id)
        self.assertEqual(new.state, wc.STATE_READY)
        self.assertEqual(new.mode, wc.MODE_CORRECTION)
        self.assertEqual(new.work_goal_id, old.work_goal_id)
        self.assertEqual(new.package_id, old.package_id)
        self.assertEqual(new.correction["pr"], PR)

    def test_static_max_rounds_marker_synchronized(self):
        _old, mutation = self._prepare()
        self.assertIn("Max Rounds: 4", mutation.new_body)
        self.assertNotIn("Max Rounds: 3", mutation.new_body)

    def test_rejects_round_below_max(self):
        with self.assertRaises(wo.OwnerTransitionError):
            self._prepare(round=2)

    def test_rejects_state_ready(self):
        with self.assertRaises(wo.OwnerTransitionError):
            self._prepare(state=wc.STATE_READY)

    def test_rejects_missing_static_marker(self):
        control = _control()
        body = wc.render_work_control(control)
        expected = wo.expected_authority(ISSUE, body)
        with self.assertRaises(wo.OwnerTransitionError):
            wo.prepare_convergence_correction(
                body, expected, pr=PR, reviewed_head=HEAD,
                instruction_ref=INSTRUCTION_REF)

    def test_ordinary_correction_still_blocked_at_max(self):
        """R3: ordinary correction must not bypass the max-rounds guard."""
        control = _control(state=wc.STATE_READY)
        body = _body(control)
        expected = wo.expected_authority(ISSUE, body)
        with self.assertRaises(wo.OwnerTransitionError) as ctx:
            wo.prepare_correction(body, expected, pr=PR, reviewed_head=HEAD,
                                  instruction_ref=INSTRUCTION_REF)
        self.assertIn("max_rounds", str(ctx.exception))

    def test_ordinary_correction_legal_below_max(self):
        control = _control(state=wc.STATE_READY, round=1, max_rounds=3)
        body = _body(control, max_rounds_marker=3)
        expected = wo.expected_authority(ISSUE, body)
        mutation = wo.prepare_correction(body, expected, pr=PR,
                                         reviewed_head=HEAD,
                                         instruction_ref=INSTRUCTION_REF)
        self.assertEqual(mutation.new_control.round, 2)
        self.assertEqual(mutation.new_control.max_rounds, 3)


if __name__ == "__main__":
    unittest.main()
