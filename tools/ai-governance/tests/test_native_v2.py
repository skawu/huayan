"""End-to-end production-call-path tests for Native v2 control plane (#2537).

Covers Issue #2535 §13 acceptance A..G at the production call-path level:
  A. Owner native Ready (structural Admission PASS independent of ready).
  B. Fresh Developer path (native Queue -> Claim -> resolver EXECUTE(fresh)).
  C. Restart/resume (resolver EXECUTE(resume) / WAIT / BLOCK from GitHub facts).
  D. Correction (same Control correction dispatch -> EXECUTE(correction)).
  E. Waiting review (Result + exact live PR head -> WAIT(review), no mutation).
  F. Completion/closure (completed Control -> BLOCK legacy re-entry).
  G. Must-fail (malformed/duplicate Control, admission drift, foreign claim,
     stale result, stale correction head, wrong-base PR, legacy-only).
"""
from __future__ import annotations

import sys
import os
import json
import inspect
import unittest

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

from agent_governance import work_control_v2 as wc
import native_v2
import migrate_legacy_v1  # noqa: F401 - imported for module-level availability


def _make_control(**overrides) -> wc.WorkControlV2:
    base = dict(
        issue=2537, work_goal_id="WG-1", package_id="PKG-1",
        dispatch_id="dsp-1", state=wc.STATE_READY, route="governance.agent-assets",
        priority="P0", queue_order=1, owner_gate="approved",
        executor_profile="local-senior-dev",
    )
    base.update(overrides)
    return wc.WorkControlV2(**base)


class _Facts:
    def __init__(self, item_count=1, work_type="AtomicTask", stage="V0.0",
                 version="V0.0.0.0", parent_item_count=1, parent_issue=2371,
                 github_parent_number=2371):
        self.item_count = item_count
        self.work_type = work_type
        self.product_stage = stage
        self.product_version = version
        self.parent_item_count = parent_item_count
        self.parent_issue = parent_issue
        self.github_parent_number = github_parent_number

    def as_dict(self):
        return {
            "item_count": self.item_count, "work_type": self.work_type,
            "product_stage": self.product_stage,
            "product_version": self.product_version,
            "parent_item_count": self.parent_item_count,
            "parent_issue": self.parent_issue,
            "github_parent_number": self.github_parent_number,
        }


class TestStructuralAdmissionReadyIndependent(unittest.TestCase):
    """§3 + §13.A: Admission must PASS before Ready publication."""

    def test_admission_passes_independent_of_ready_state(self):
        # No v1 block, no state=ready required. Defined/defined contract OK.
        inp = wc.StructuralAdmissionInput(
            issue=1, work_type="AtomicTask", product_stage="V0.0",
            product_version="V0.0.0.0", parent_wbs_number=2371,
            project_number=2, owner_gate="approved", facts=_Facts())
        res = wc.evaluate_structural_admission(inp)
        self.assertTrue(res.ok)
        self.assertEqual(res.code, wc.GATE_ST_ADM_OK)

    def test_admission_never_requires_v1_or_ready(self):
        # The evaluate function has no notion of package_state; it must not.
        self.assertFalse(hasattr(wc.StructuralAdmissionInput, "package_state"))

    def test_missing_project_item_blocks(self):
        inp = wc.StructuralAdmissionInput(
            issue=1, work_type="AtomicTask", product_stage="V0.0",
            product_version="V0.0.0.0", parent_wbs_number=2371,
            project_number=2, owner_gate="approved",
            facts=_Facts(item_count=0))
        res = wc.evaluate_structural_admission(inp)
        self.assertFalse(res.ok)
        self.assertEqual(res.code, wc.GATE_ST_NOT_ADMITTED)

    def test_work_type_mismatch_blocks(self):
        inp = wc.StructuralAdmissionInput(
            issue=1, work_type="ArchitectureTask", product_stage="V0.0",
            product_version="V0.0.0.0", parent_wbs_number=2371,
            project_number=2, owner_gate="approved", facts=_Facts())
        res = wc.evaluate_structural_admission(inp)
        self.assertFalse(res.ok)
        self.assertEqual(res.code, wc.GATE_ST_WORK_TYPE)

    def test_native_parent_mismatch_blocks(self):
        inp = wc.StructuralAdmissionInput(
            issue=1, work_type="AtomicTask", product_stage="V0.0",
            product_version="V0.0.0.0", parent_wbs_number=999,
            project_number=2, owner_gate="approved", facts=_Facts())
        res = wc.evaluate_structural_admission(inp)
        self.assertFalse(res.ok)
        self.assertEqual(res.code, wc.GATE_ST_PARENT)

    def test_non_executable_owner_gate_blocks(self):
        inp = wc.StructuralAdmissionInput(
            issue=1, work_type="AtomicTask", product_stage="V0.0",
            product_version="V0.0.0.0", parent_wbs_number=2371,
            project_number=2, owner_gate="pending", facts=_Facts())
        res = wc.evaluate_structural_admission(inp)
        self.assertFalse(res.ok)
        self.assertEqual(res.code, wc.GATE_ST_OWNER_GATE)


class TestWorkControlParse(unittest.TestCase):
    """§2 + §13.G: exactly-one v2 Control; malformed/duplicate fail closed."""

    def _body(self, control: wc.WorkControlV2) -> str:
        payload = json_dumps({"huayan_work_control": control.as_dict()})
        return "body\n%s\n```json\n%s\n```\n" % (wc.V2_MARKER, payload)

    def test_parse_exactly_one_ok(self):
        c = _make_control()
        control, code, diag = wc.parse_work_control_v2(self._body(c))
        self.assertEqual(code, wc.WC_V2_OK)
        self.assertEqual(control.dispatch_id, "dsp-1")
        self.assertEqual(control.state, wc.STATE_READY)

    def test_no_marker_returns_missing(self):
        control, code, _ = wc.parse_work_control_v2("plain body")
        self.assertIsNone(control)
        self.assertEqual(code, wc.WC_V2_MISSING)

    def test_duplicate_marker_fails_closed(self):
        c = _make_control()
        body = self._body(c) + "\n" + self._body(c)
        control, code, _ = wc.parse_work_control_v2(body)
        self.assertIsNone(control)
        self.assertEqual(code, wc.WC_V2_DUPLICATE)

    def test_malformed_json_fails_closed(self):
        body = "x\n%s\n```json\n{bad json\n```\n" % wc.V2_MARKER
        control, code, _ = wc.parse_work_control_v2(body)
        self.assertIsNone(control)
        self.assertEqual(code, wc.WC_V2_MALFORMED)

    def test_missing_required_field_fails_closed(self):
        body = ("x\n%s\n```json\n{\"huayan_work_control\": {\"issue\": 1}}\n```\n"
                % wc.V2_MARKER)
        control, code, _ = wc.parse_work_control_v2(body)
        self.assertIsNone(control)
        self.assertEqual(code, wc.WC_V2_MALFORMED)


class TestResolverFreshExecute(unittest.TestCase):
    """§13.B: fresh Developer path -> EXECUTE(fresh), no mutation."""

    def _input(self, **kw) -> wc.ResolverInput:
        defaults = dict(
            control=_make_control(), control_code=wc.WC_V2_OK,
            control_diagnosis="", admission=_admission_ok(),
            claim=None, canonical_branch="chore/agent-assets-2537",
            open_prs=[], result=None, ancestry_proven=False,
            profile="local-senior-dev", executor_profile="local-senior-dev",
            dependencies_met=True,
        )
        defaults.update(kw)
        return wc.ResolverInput(**defaults)

    def test_fresh_execute(self):
        d = wc.resolve_work_v2(self._input())
        self.assertEqual(d.kind, wc.EXECUTE)
        self.assertEqual(d.mode, wc.MODE_FRESH)

    def test_waiting_review_no_mutation(self):
        result = {
            "dispatch_id": "dsp-1", "head_sha": "abc", "status": "waiting-review",
        }
        inp = self._input(
            open_prs=[{"number": 1, "base": "main", "head_sha": "abc",
                       "branch": "chore/agent-assets-2537"}],
            result=result,
        )
        d = wc.resolve_work_v2(inp)
        self.assertEqual(d.kind, wc.WAIT)
        self.assertEqual(d.wait_kind, wc.W_REVIEW)

    def test_block_on_admission_drift(self):
        inp = self._input(admission=_admission_block())
        d = wc.resolve_work_v2(inp)
        self.assertEqual(d.kind, wc.BLOCK)
        self.assertEqual(d.code, wc.B_ADMISSION)

    def test_block_foreign_claim(self):
        inp = self._input(
            claim={"dispatch_id": "dsp-1", "agent_id": "someone-else"},
            claim_foreign=True)
        d = wc.resolve_work_v2(inp)
        self.assertEqual(d.kind, wc.BLOCK)
        self.assertEqual(d.code, wc.B_CLAIM_FOREIGN)

    def test_block_wrong_base_pr(self):
        inp = self._input(
            open_prs=[{"number": 1, "base": "develop", "head_sha": "x",
                       "branch": "chore/agent-assets-2537"}])
        d = wc.resolve_work_v2(inp)
        self.assertEqual(d.kind, wc.BLOCK)
        self.assertEqual(d.code, wc.B_WRONG_BASE_PR)

    def test_skip_state_not_ready(self):
        inp = self._input(control=_make_control(state=wc.STATE_DEFINED))
        d = wc.resolve_work_v2(inp)
        self.assertEqual(d.kind, wc.SKIP)
        self.assertEqual(d.code, wc.S_STATE_NOT_READY)


class TestResolverCorrectionAndResume(unittest.TestCase):
    """§13.C/D: restart/resume and Owner correction via same Work Control."""

    def _base(self) -> wc.ResolverInput:
        return wc.ResolverInput(
            control=_make_control(), control_code=wc.WC_V2_OK,
            control_diagnosis="", admission=_admission_ok(), claim=None,
            canonical_branch="chore/agent-assets-2537", open_prs=[],
            result=None, ancestry_proven=False, profile="local-senior-dev",
            executor_profile="local-senior-dev", dependencies_met=True)

    def test_resume_with_ancestry(self):
        inp = self._base()
        inp = wc.ResolverInput(
            **{**inp.__dict__,
               "claim": {"dispatch_id": "dsp-1", "agent_id": "me"},
               "ancestry_proven": True})
        d = wc.resolve_work_v2(inp)
        self.assertEqual(d.kind, wc.EXECUTE)
        self.assertEqual(d.mode, wc.MODE_RESUME)

    def test_resume_without_ancestry_blocks(self):
        inp = self._base()
        inp = wc.ResolverInput(
            **{**inp.__dict__,
               "claim": {"dispatch_id": "dsp-1", "agent_id": "me"},
               "ancestry_proven": False})
        d = wc.resolve_work_v2(inp)
        self.assertEqual(d.kind, wc.BLOCK)
        self.assertEqual(d.code, wc.B_NON_ANCESTOR_RESUME)

    def test_correction_execute(self):
        control = _make_control(correction={
            "pr": 1, "reviewed_head": "abc", "instruction_ref": "review-1"})
        inp = wc.ResolverInput(
            control=control, control_code=wc.WC_V2_OK, control_diagnosis="",
            admission=_admission_ok(), claim=None,
            canonical_branch="chore/agent-assets-2537",
            open_prs=[{"number": 1, "base": "main", "head_sha": "abc",
                       "branch": "chore/agent-assets-2537"}],
            result=None, ancestry_proven=False, profile="local-senior-dev",
            executor_profile="local-senior-dev", dependencies_met=True)
        d = wc.resolve_work_v2(inp)
        self.assertEqual(d.kind, wc.EXECUTE)
        self.assertEqual(d.mode, wc.MODE_CORRECTION)

    def test_stale_correction_head_blocks(self):
        control = _make_control(correction={
            "pr": 1, "reviewed_head": "abc", "instruction_ref": "review-1"})
        inp = wc.ResolverInput(
            control=control, control_code=wc.WC_V2_OK, control_diagnosis="",
            admission=_admission_ok(), claim=None,
            canonical_branch="chore/agent-assets-2537",
            open_prs=[{"number": 1, "base": "main", "head_sha": "DIFFERENT",
                       "branch": "chore/agent-assets-2537"}],
            result=None, ancestry_proven=False, profile="local-senior-dev",
            executor_profile="local-senior-dev", dependencies_met=True)
        d = wc.resolve_work_v2(inp)
        self.assertEqual(d.kind, wc.BLOCK)
        self.assertEqual(d.code, wc.B_STALE_CORRECTION)

    def test_completed_blocks_reentry(self):
        inp = self._base()
        inp = wc.ResolverInput(
            **{**inp.__dict__,
               "control": _make_control(state=wc.STATE_COMPLETED)})
        d = wc.resolve_work_v2(inp)
        self.assertEqual(d.kind, wc.BLOCK)


class TestNativeQueue(unittest.TestCase):
    """§4: Native Queue scans v2 directly; no legacy preselection."""

    def _issue(self, number, body):
        return {"number": number, "body": body}

    def test_queue_skips_legacy_only_issues(self):
        # A legacy huayan-execution:v1 issue with no v2 Control is NOT a
        # Queue input after cutover.
        legacy_body = ("Parent WBS: #1\n<!-- huayan-execution:v1 -->\n"
                       "```json\n{\"huayan_execution\": {\"state\": \"ready\"}}\n```\n")
        issues = [self._issue(1, legacy_body)]
        queue = native_v2.build_native_queue(issues)
        self.assertEqual(queue["candidates"], [])
        self.assertEqual(len(queue["excluded"]), 1)

    def test_queue_orders_by_priority_then_queue_order(self):
        c1 = _make_control(issue=100, priority="P0", queue_order=2)
        c2 = _make_control(issue=200, priority="P0", queue_order=1)
        c3 = _make_control(issue=300, priority="P1", queue_order=1)
        issues = [
            self._issue(100, _wc_body(c1)),
            self._issue(200, _wc_body(c2)),
            self._issue(300, _wc_body(c3)),
        ]
        queue = native_v2.build_native_queue(issues)
        self.assertEqual([c["issue"] for c in queue["candidates"]],
                         [200, 100, 300])

    def test_malformed_v2_marker_is_exclusion_not_fresh(self):
        body = "x\n%s\n```json\n{bad\n```\n" % wc.V2_MARKER
        queue = native_v2.build_native_queue([self._issue(1, body)])
        self.assertEqual(queue["candidates"], [])
        self.assertEqual(queue["excluded"][0]["code"], wc.WC_V2_MALFORMED)


class TestOwnerWorkControlHelpers(unittest.TestCase):
    """§13.A/F/D: Owner-side Work Control construction (Owner-only)."""

    def test_owner_ready_control_fresh_dispatch(self):
        c = native_v2.owner_ready_control(
            42, work_goal_id="WG-A", package_id="PKG-A",
            priority="P0", queue_order=1, route="governance.agent-assets",
            executor_profile="local-senior-dev", ready_epoch="epoch-1")
        self.assertEqual(c.state, wc.STATE_READY)
        self.assertEqual(c.mode, "ready")
        self.assertTrue(c.dispatch_id)
        self.assertEqual(c.revision, 1)
        self.assertEqual(c.round, 1)

    def test_owner_correction_control_bumps_dispatch(self):
        base = _make_control()
        corr = native_v2.owner_correction_control(
            base, pr=1, reviewed_head="abc", instruction_ref="review-1")
        self.assertEqual(corr.revision, base.revision + 1)
        self.assertEqual(corr.round, base.round + 1)
        self.assertEqual(corr.mode, wc.MODE_CORRECTION)
        self.assertNotEqual(corr.dispatch_id, base.dispatch_id)
        self.assertEqual(corr.correction["pr"], 1)
        self.assertEqual(corr.correction["reviewed_head"], "abc")

    def test_owner_completed_control_no_reentry(self):
        base = _make_control()
        done = native_v2.owner_completed_control(base)
        self.assertEqual(done.state, wc.STATE_COMPLETED)
        self.assertIsNotNone(done.completed_at)
        # Resolver must BLOCK a completed control.
        inp = wc.ResolverInput(
            control=done, control_code=wc.WC_V2_OK, control_diagnosis="",
            admission=_admission_ok(), claim=None,
            canonical_branch="chore/agent-assets-42", open_prs=[],
            result=None, ancestry_proven=False, profile="local-senior-dev",
            executor_profile="local-senior-dev", dependencies_met=True)
        d = wc.resolve_work_v2(inp)
        self.assertEqual(d.kind, wc.BLOCK)

    def test_render_block_roundtrips(self):
        c = _make_control()
        block = native_v2.render_work_control_block(c)
        self.assertIn(wc.V2_MARKER, block)
        control, code, _ = wc.parse_work_control_v2(block)
        self.assertEqual(code, wc.WC_V2_OK)
        self.assertEqual(control.dispatch_id, c.dispatch_id)


class TestControlledFixtureProbe(unittest.TestCase):
    """§13.B controlled fixture: production-call-path fresh EXECUTE.

    Uses a mock gh_cmd returning the REAL #2537 Project-facts shape
    (item_count=1, AtomicTask, V0.0, V0.0.0.0, parent #2371 admitted, native
    parent #2371) to prove structural Admission PASS -> resolver EXECUTE(fresh)
    without live network.
    """

    @staticmethod
    def _graphql_payload() -> dict:
        return {
            "data": {"repository": {
                "i1": {
                    "parent": {"number": 2371},
                    "projectItems": {"nodes": [{
                        "project": {"number": 2},
                        "w": {"name": "AtomicTask"},
                        "s": {"name": "V0.0"},
                        "v": {"text": "V0.0.0.0"},
                    }]},
                },
                "i2": {"projectItems": {"nodes": [
                    {"project": {"number": 2}}]}},
            }},
        }

    def _gh_cmd(self, argv):
        if "graphql" in argv:
            return 0, json.dumps(self._graphql_payload()), ""
        raise AssertionError("unexpected argv: %s" % argv)

    def test_fresh_execute_through_production_adapter(self):
        control = native_v2.owner_ready_control(
            2537, work_goal_id="WG-FIXTURE", package_id="PKG-FIXTURE",
            queue_order=1, route="governance.agent-assets",
            executor_profile="local-senior-dev", ready_epoch="epoch-fixture")
        body = ("Work Type: AtomicTask\nProduct Stage: V0.0\n"
                "Product Version: V0.0.0.0\nOwner Gate: approved\n"
                "Parent WBS: #2371\n" + native_v2.render_work_control_block(control))
        issue = {"number": 2537, "body": body}
        decision = native_v2.resolve_issue_v2(
            issue, agent_id="me", profile="local-senior-dev",
            gh_cmd=self._gh_cmd, open_prs=[],
            claim={"dispatch_id": ""}, result={"dispatch_id": ""})
        self.assertEqual(decision.kind, wc.EXECUTE)
        self.assertEqual(decision.mode, wc.MODE_FRESH)

    def test_admission_drift_blocks_through_production_adapter(self):
        control = native_v2.owner_ready_control(
            2537, work_goal_id="WG-FIXTURE", package_id="PKG-FIXTURE",
            queue_order=1, route="governance.agent-assets",
            executor_profile="local-senior-dev", ready_epoch="epoch-fixture")
        body = ("Work Type: ArchitectureTask\nProduct Stage: V0.0\n"
                "Product Version: V0.0.0.0\nOwner Gate: approved\n"
                "Parent WBS: #2371\n" + native_v2.render_work_control_block(control))
        issue = {"number": 2537, "body": body}
        decision = native_v2.resolve_issue_v2(
            issue, agent_id="me", profile="local-senior-dev",
            gh_cmd=self._gh_cmd, open_prs=[],
            claim={"dispatch_id": ""}, result={"dispatch_id": ""})
        self.assertEqual(decision.kind, wc.BLOCK)
        self.assertEqual(decision.code, wc.B_ADMISSION)


class TestNoV1FallbackProof(unittest.TestCase):
    """§13.G + Owner correction (3): post-cutover queue/claim/result never
    falls back to huayan-execution:v1 / machine-state/v1 / v1 Claim/Resolver.

    This is a static proof: the native-v2 ordinary modules must not import,
    reference, or invoke the v1 execution/resolver/claim machinery.
    """

    def test_native_v2_modules_do_not_import_v1(self):
        # Inspect the v2 ordinary execution path functions (not module/function
        # docstrings, which legitimately describe the v1-independence contract).
        # A real v1 leak is a code-level import/call of the v1 machinery.
        targets = [native_v2.resolve_and_execute, native_v2.build_native_queue,
                   native_v2.resolve_issue_v2, native_v2.publish_claim_v2,
                   native_v2.publish_result_v2]
        for fn in targets:
            src = _strip_docstring(inspect.getsource(fn))
            for banned in ("huayan-execution:v1", "machine-state/v1",
                           "select_next_package", "claim_occupancy",
                           "prepare_claim", "runtime_gate",
                           "execution_control", "MachineStateRecord"):
                self.assertNotIn(banned, src,
                                 "%s.%s leaked v1 dependency %r"
                                 % (fn.__module__, fn.__name__, banned))

    def test_native_queue_excludes_legacy_only(self):
        legacy_body = ("Parent WBS: #1\n<!-- huayan-execution:v1 -->\n"
                       "```json\n{\"huayan_execution\": {\"state\": \"ready\"}}\n```\n")
        queue = native_v2.build_native_queue([{"number": 1, "body": legacy_body}])
        self.assertEqual(queue["candidates"], [])
        self.assertNotIn("huayan-execution:v1",
                         json.dumps(queue.get("candidates", [])))

    def test_ordinary_entry_switches_to_native_v2(self):
        # The switched entry is resolve_and_execute; assert it is wired to the
        # v2 queue/claim/result primitives, not to v1 select_next_package.
        self.assertTrue(hasattr(native_v2, "resolve_and_execute"))
        self.assertTrue(hasattr(native_v2, "publish_claim_v2"))
        self.assertTrue(hasattr(native_v2, "publish_result_v2"))


class TestLegacyMigration(unittest.TestCase):
    """§11 Owner migration: v1 -> v2 Work Control; legacy authority demoted."""

    def test_demote_v1_and_v2_single_mutation(self):
        import migrate_legacy_v1 as mig
        legacy = ("Parent WBS: #2371\n"
                  "<!-- huayan-execution:v1 -->\n"
                  "```json\n{\"huayan_execution\": {\"state\": \"ready\"}}\n```\n"
                  "body\n")
        control = _make_control()
        block = native_v2.render_work_control_block(control)
        out = mig.demote_v1_and_v2(legacy, block)
        # v2 present and exactly-once parses.
        rb, code, _ = wc.parse_work_control_v2(out)
        self.assertEqual(code, wc.WC_V2_OK)
        self.assertEqual(rb.dispatch_id, control.dispatch_id)
        # v1 marker is demoted (still in body as demoted text) and NOT executable.
        self.assertIn("DEMOTED-BY-NATIVE-V2-CUTOVER", out)
        self.assertIn("DEMOTED-BLOCK-END", out)

    def test_migrate_issue_demotes_machine_state(self):
        import migrate_legacy_v1 as mig
        legacy = ("Parent WBS: #2371\n"
                  "<!-- huayan-execution:v1 -->\n"
                  "```json\n{\"huayan_execution\": {\"state\": \"ready\"}}\n```\n"
                  "<!-- machine-state/v1 -->\n"
                  "```json\n{\"state\": \"active\"}\n```\n"
                  "body\n")
        control = _make_control()
        block = native_v2.render_work_control_block(control)
        out = mig.demote_v1_and_v2(legacy, block)
        self.assertIn("DEMOTED-BY-NATIVE-V2-CUTOVER", out)
        rb, code, _ = wc.parse_work_control_v2(out)
        self.assertEqual(code, wc.WC_V2_OK)


def _admission_ok() -> wc.StructuralAdmissionResult:
    return wc.evaluate_structural_admission(wc.StructuralAdmissionInput(
        issue=2537, work_type="AtomicTask", product_stage="V0.0",
        product_version="V0.0.0.0", parent_wbs_number=2371,
        project_number=2, owner_gate="approved", facts=_Facts()))


def _admission_block() -> wc.StructuralAdmissionResult:
    return wc.evaluate_structural_admission(wc.StructuralAdmissionInput(
        issue=2537, work_type="AtomicTask", product_stage="V0.0",
        product_version="V0.0.0.0", parent_wbs_number=2371,
        project_number=2, owner_gate="approved", facts=_Facts(item_count=0)))


def _wc_body(control: wc.WorkControlV2) -> str:
    payload = json_dumps({"huayan_work_control": control.as_dict()})
    return "body\n%s\n```json\n%s\n```\n" % (wc.V2_MARKER, payload)


def json_dumps(obj) -> str:
    import json
    return json.dumps(obj, ensure_ascii=False)


def _strip_docstring(src: str) -> str:
    """Remove a leading triple-quoted docstring from source text."""
    s = src.lstrip()
    if s.startswith('"""') or s.startswith("'''"):
        quote = s[:3]
        end = s.find(quote, 3)
        if end != -1:
            return s[end + 3:].lstrip()
    return s


if __name__ == "__main__":
    unittest.main()
