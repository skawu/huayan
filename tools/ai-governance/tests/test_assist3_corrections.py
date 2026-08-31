#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Focused deterministic tests for the S2-B1..B7 corrections (issue #2552).

These are the Validation-Necessity-Gate tests required by HR-04 packet
`5476956593`: each correction is proven directly, with fake transports where
live GitHub would otherwise be needed (S2-B7 style), and no full-suite /
live-E2E reruns.
"""
from __future__ import annotations

import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path
from unittest import mock

ROOT = Path(__file__).resolve().parents[1]  # tools/ai-governance
REPO = ROOT.parent.parent
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import native_v2 as nv  # noqa: E402
import native_v2_execute as engine  # noqa: E402
import native_v2_readmit as readmit  # noqa: E402
import native_v2_result as rv  # noqa: E402
import transport_taxonomy as tt  # noqa: E402
import validation_runner as vr  # noqa: E402
import validation_tiers as vt  # noqa: E402
import temp_workspace_guard as twg  # noqa: E402
from agent_governance import work_control_v2 as wc  # noqa: E402


def body_text(*, work_type="AtomicTask", owner_gate="approved",
              execution_role="HR-DEV-01",
              developer_closure="Result v2 / waiting-review",
              extra="", with_control=True):
    lines = [
        "Parent WBS: #1449",
        "Product Stage: V0.0",
        "Product Version: V0.0.0.0",
        f"Work Type: {work_type}",
        f"Owner Gate: {owner_gate}",
    ]
    if execution_role is not None:
        lines.append(f"Execution Role: {execution_role}")
    if developer_closure is not None:
        lines.append(f"Developer Closure: {developer_closure}")
    if extra:
        lines.append(extra)
    text = "\n".join(lines) + "\n"
    if with_control:
        text += wc.render_work_control(ready_control())
    return text


def ready_control(issue=100, dependencies=None):
    data = dict(
        revision=1, work_goal_id=f"WG-{issue}", issue=issue,
        package_id=f"PKG-{issue}", state=wc.STATE_READY,
        dispatch_id=f"dispatch-{issue}", round=1, max_rounds=2,
        mode=wc.MODE_FRESH, priority="P0", queue_order=issue,
        executor_profile="local-senior-dev", route="governance.agent-assets",
        dependencies=dependencies or {"issues": [], "prs": []},
        base_policy="remote-main-at-claim", owner_gate="approved",
        planned_exit="completed", correction=None,
    )
    return wc.WorkControlV2(**data)


REGISTRY_POLICIES = json.loads(
    (REPO / ".agents/registry.json").read_bytes().decode("utf-8-sig")
)["governance_policies"]


def init_repo(tmp: Path, *, stage_temp=False) -> Path:
    subprocess.run(["git", "init", "-q", "-b", "main", str(tmp)], check=True)
    (tmp / ".agents").mkdir()
    (tmp / ".agents" / "registry.json").write_text(
        json.dumps({"governance_policies": REGISTRY_POLICIES}, ensure_ascii=False),
        encoding="utf-8")
    (tmp / ".gitignore").write_text("temp/\n", encoding="utf-8")
    subprocess.run(["git", "-C", str(tmp), "add", ".agents", ".gitignore"],
                   check=True)
    if stage_temp:
        # force-add simulates the Q16 violation (an ignored path must never be
        # staged even with --force)
        (tmp / "temp").mkdir()
        (tmp / "temp" / "leak.txt").write_text("x", encoding="utf-8")
        subprocess.run(["git", "-C", str(tmp), "add", "-f", "temp/leak.txt"],
                       check=True)
    subprocess.run(["git", "-C", str(tmp), "commit", "-m", "init"], check=True)
    return tmp


# --------------------------------------------------------------------------- #
# B2 dependency terminal
# --------------------------------------------------------------------------- #

class DependencyTerminalTest(unittest.TestCase):
    def _dep(self, payload):
        with mock.patch.object(nv, "_json", return_value=payload):
            return nv.dependency_status(ready_control(
                dependencies={"issues": [55], "prs": []}))

    def test_closed_completed_satisfies(self):
        readable, met = self._dep({"state": "closed", "state_reason": "completed"})
        self.assertTrue(readable)
        self.assertTrue(met)

    def test_closed_not_planned_does_not_satisfy(self):
        readable, met = self._dep({"state": "closed",
                                   "state_reason": "not_planned"})
        self.assertTrue(readable)
        self.assertFalse(met)

    def test_closed_duplicate_does_not_satisfy(self):
        readable, met = self._dep({"state": "closed",
                                   "state_reason": "duplicate"})
        self.assertTrue(readable)
        self.assertFalse(met)

    def test_closed_without_state_reason_fails_closed(self):
        readable, met = self._dep({"state": "closed"})
        self.assertTrue(readable)
        self.assertFalse(met)

    def test_open_dependency_does_not_satisfy(self):
        readable, met = self._dep({"state": "open", "state_reason": None})
        self.assertTrue(readable)
        self.assertFalse(met)

    def test_static_contract_declares_accepted_terminal(self):
        control = ready_control(dependencies={
            "issues": [55], "prs": [],
            "accepted_issue_terminals": ["not_planned"]})
        with mock.patch.object(nv, "_json",
                               return_value={"state": "closed",
                                             "state_reason": "not_planned"}):
            readable, met = nv.dependency_status(control)
        self.assertTrue(readable)
        self.assertTrue(met)

    def test_unreadable_dependency_fails_closed(self):
        with mock.patch.object(nv, "_json",
                               side_effect=nv.NativeV2Error("gh down")):
            readable, met = nv.dependency_status(
                ready_control(dependencies={"issues": [55], "prs": []}))
        self.assertFalse(readable)
        self.assertIsNone(met)


# --------------------------------------------------------------------------- #
# B3 Q14 on the actual candidate path
# --------------------------------------------------------------------------- #

class Q14CandidatePathTest(unittest.TestCase):
    def _queue(self, body):
        issue = {"number": 100, "state": "open", "body": body}
        return nv.build_native_queue([issue])

    def _q14(self, excluded):
        return [e for e in excluded if e.get("code") == "GATE-Q14"]

    def test_closable_candidate_enters_queue(self):
        candidates, excluded = self._queue(body_text())
        self.assertEqual(1, len(candidates))
        self.assertEqual([], self._q14(excluded))

    def test_epic_is_excluded_with_q14_code(self):
        candidates, excluded = self._queue(body_text(work_type="Epic"))
        self.assertEqual([], candidates)
        self.assertTrue(self._q14(excluded))

    def test_missing_execution_role_fails_closed(self):
        candidates, excluded = self._queue(body_text(execution_role=None))
        self.assertEqual([], candidates)
        self.assertIn("exactly one execution role",
                      self._q14(excluded)[0]["reason"])

    def test_non_developer_role_fails_closed(self):
        candidates, excluded = self._queue(body_text(execution_role="HR-04"))
        self.assertEqual([], candidates)
        self.assertIn("HR-DEV-01", self._q14(excluded)[0]["reason"])

    def test_drifted_closure_statement_fails_closed(self):
        candidates, excluded = self._queue(
            body_text(developer_closure="Result v1 / done"))
        self.assertEqual([], candidates)
        self.assertIn("Developer Closure", self._q14(excluded)[0]["reason"])

    def test_two_execution_roles_ambiguous_fails_closed(self):
        candidates, excluded = self._queue(body_text(
            extra="Execution Role: HR-01"))
        self.assertEqual([], candidates)
        self.assertTrue(self._q14(excluded))


# --------------------------------------------------------------------------- #
# B4 Q16 lifecycle gate covers pre-commit / pre-push / pre-Result
# --------------------------------------------------------------------------- #

class Q16LifecycleGateTest(unittest.TestCase):
    def test_staged_temp_violation_blocks_the_gate(self):
        with tempfile.TemporaryDirectory() as td:
            repo = init_repo(Path(td), stage_temp=True)
            report = twg.safety_gate(repo, base="HEAD")
            self.assertFalse(report["ok"])
            self.assertTrue(any(v.startswith(("staged:", "tracked:"))
                                for v in report["violations"]))

    def test_publish_waiting_review_refuses_without_gate_pass(self):
        with tempfile.TemporaryDirectory() as td:
            repo = init_repo(Path(td), stage_temp=True)
            with mock.patch.object(rv.nv, "read_issue"), \
                 mock.patch.object(rv.nv, "fetch_open_prs"), \
                 mock.patch.object(rv.nv, "_json") as publisher:
                with self.assertRaises(rv.ResultV2Error) as ctx:
                    rv.publish_waiting_review(
                        2552, dispatch_id="d-1", agent_id="agent-A",
                        active_pr=1, head_sha="a" * 40,
                        evidence={"summary": "s", "validation": "v"},
                        repo_root=str(repo), temp_base="main")
            self.assertIn("Q16 pre-Result", str(ctx.exception))
            publisher.assert_not_called()

    def test_engine_blocks_commit_on_q16_violation(self):
        with tempfile.TemporaryDirectory() as td:
            repo = init_repo(Path(td), stage_temp=True)
            report = engine.run_execution_closure(
                issue=2562, dispatch_id="d", work_goal_id="WG",
                package_id="PKG", route="r", branch="b", workspace=str(repo),
                start_sha="0" * 40, agent_id="agent-A", base_ref="main",
                continuation=True)
            self.assertEqual(engine.CODE_Q16_BLOCK, report["code"])
            self.assertTrue(report["blocked"])

    def test_engine_blocks_push_boundary_on_q16_violation(self):
        with tempfile.TemporaryDirectory() as td:
            repo = init_repo(Path(td))
            (repo / "tools").mkdir()
            (repo / "tools" / "deliverable.txt").write_text("x", encoding="utf-8")

            real_gate = twg.safety_gate
            calls = {"n": 0}

            def gate_with_late_violation(root, *, base="origin/main"):
                calls["n"] += 1
                report = real_gate(root, base=base)
                if calls["n"] == 2:
                    # violation appears only between commit and push
                    (repo / "temp").mkdir(exist_ok=True)
                    (repo / "temp" / "x.txt").write_text("x", encoding="utf-8")
                    subprocess.run(["git", "-C", str(repo), "add", "-f",
                                    "temp/x.txt"], check=True)
                    report = real_gate(root, base=base)
                return report

            pushes = []
            runner = mock.Mock(return_value={"check_id": "c", "outcome": "PASS",
                                             "reason": "", "returncode": 0,
                                             "elapsed": 0, "timed_out": False,
                                             "heartbeats": 0})
            with mock.patch.object(engine.twg, "safety_gate",
                                   side_effect=gate_with_late_violation), \
                 mock.patch.object(engine.vr, "run_check", runner):
                report = engine.run_execution_closure(
                    issue=2562, dispatch_id="d", work_goal_id="WG",
                    package_id="PKG", route="r", branch="b",
                    workspace=str(repo), start_sha="0" * 40,
                    agent_id="agent-A", base_ref="main",
                    continuation=True,
                    push_fn=lambda ws, br: pushes.append(br) or (0, ""))
            self.assertEqual(engine.CODE_Q16_BLOCK, report["code"])
            self.assertIn("pre-push", report["reason"])
            self.assertEqual([], pushes)


# --------------------------------------------------------------------------- #
# B1 execution closure engine
# --------------------------------------------------------------------------- #

class ExecutionClosureEngineTest(unittest.TestCase):
    def test_engine_is_continuation_only(self):
        with tempfile.TemporaryDirectory() as td:
            repo = init_repo(Path(td))
            with self.assertRaises(engine.ExecutionError) as ctx:
                engine.run_execution_closure(
                    issue=2562, dispatch_id="d", work_goal_id="WG",
                    package_id="PKG", route="r", branch="b",
                    workspace=str(repo), start_sha="0" * 40,
                    agent_id="agent-A")
            self.assertIn("continuation-only", str(ctx.exception))

    def test_no_deliverable_delta_is_canonical_needs_decision(self):
        with tempfile.TemporaryDirectory() as td:
            repo = init_repo(Path(td))
            report = engine.run_execution_closure(
                issue=2562, dispatch_id="d", work_goal_id="WG",
                package_id="PKG", route="r", branch="b", workspace=str(repo),
                start_sha="0" * 40, agent_id="agent-A", base_ref="main",
                continuation=True)
            self.assertEqual(engine.CODE_EXECUTION_EMPTY, report["code"])
            self.assertTrue(report["blocked"])
            self.assertFalse(report["needs_decision"])

    def test_closes_fully_to_waiting_review(self):
        with tempfile.TemporaryDirectory() as td:
            repo = init_repo(Path(td))
            (repo / "tools").mkdir()
            (repo / "tools" / "deliverable.txt").write_text("x", encoding="utf-8")
            published = {}
            pushes = []
            gh_calls = []

            def fake_gh(args):
                gh_calls.append(args)
                if args[:2] == ["pr", "list"]:
                    return 0, "[]"
                if args[:2] == ["pr", "create"]:
                    return 0, "https://github.com/skawu/huayan/pull/99"
                raise AssertionError(f"unexpected gh: {args[:2]}")

            def fake_push(ws, branch):
                pushes.append(branch)
                return 0, ""

            def fake_result(**kwargs):
                published.update(kwargs)
                return {"ok": True, "idempotent": False,
                        "result": {"status": "waiting-review"}}

            with mock.patch.object(engine, "_changed_paths",
                                   return_value=["tools/deliverable.txt"]), \
                 mock.patch.object(engine.vr, "run_check") as runner:
                runner.return_value = {"check_id": "c", "outcome": "PASS",
                                       "reason": "", "returncode": 0,
                                       "elapsed": 0, "timed_out": False,
                                       "heartbeats": 0}
                report = engine.run_execution_closure(
                    issue=2562, dispatch_id="d", work_goal_id="WG",
                    package_id="PKG", route="r", branch="b",
                    workspace=str(repo), start_sha="0" * 40,
                    agent_id="agent-A", base_ref="main",
                    continuation=True,
                    push_fn=fake_push, gh_fn=fake_gh,
                    result_publish_fn=fake_result)
            self.assertEqual(engine.CODE_WAITING_REVIEW, report["code"])
            self.assertFalse(report["blocked"])
            self.assertEqual(99, report["active_pr"])
            self.assertEqual(["b"], pushes)
            self.assertEqual(2562, published["issue"])
            self.assertEqual(str(repo), published["repo_root"])
            log = subprocess.run(["git", "-C", str(repo), "log", "--oneline"],
                                 capture_output=True, text=True).stdout
            self.assertIn("mechanical execution closure", log)

    def test_validation_failure_terminates_before_commit(self):
        with tempfile.TemporaryDirectory() as td:
            repo = init_repo(Path(td))
            (repo / "deliverable.txt").write_text("x", encoding="utf-8")
            git_calls = []
            with mock.patch.object(engine, "_changed_paths",
                                   return_value=["deliverable.txt"]), \
                 mock.patch.object(engine.vr, "run_check") as runner, \
                 mock.patch.object(engine, "_git",
                                   side_effect=lambda ws, args:
                                   git_calls.append(args) or
                                   subprocess.CompletedProcess([], 0, "", "")):
                runner.return_value = {"check_id": "c", "outcome": "FAIL",
                                       "reason": "exit 1", "returncode": 1,
                                       "elapsed": 0, "timed_out": False,
                                       "heartbeats": 0}
                report = engine.run_execution_closure(
                    issue=2562, dispatch_id="d", work_goal_id="WG",
                    package_id="PKG", route="r", branch="b",
                    workspace=str(repo), start_sha="0" * 40,
                    agent_id="agent-A", base_ref="main",
                    continuation=True)
            self.assertEqual(engine.CODE_VALIDATION_BLOCK, report["code"])
            self.assertTrue(report["blocked"])
            # no commit / no add was performed after the validation failure
            self.assertEqual([], [c for c in git_calls
                                  if c[:1] == ["commit"] or c[:1] == ["add"]])


# --------------------------------------------------------------------------- #
# B5 Q17 escalation + heartbeat semantics
# --------------------------------------------------------------------------- #

class Q17SemanticsTest(unittest.TestCase):
    def test_production_control_plane_fact_now_escalates(self):
        tiers = vt.select_tiers_for_task(is_production_control_plane=True)
        self.assertIn("full-profile", tiers)

    def test_hard_cutover_also_escalates(self):
        tiers = vt.select_tiers_for_task(is_hard_cutover=True)
        self.assertIn("full-profile", tiers)

    def test_ordinary_task_stays_focused(self):
        tiers = vt.select_tiers_for_task()
        self.assertEqual(("focused", "impacted-profile"), tiers)


class HeartbeatSemanticsTest(unittest.TestCase):
    def _sink(self):
        return open("nul" if sys.platform == "win32" else "/dev/null", "w",
                    encoding="utf-8")

    def test_silent_child_produces_heartbeat_after_silence(self):
        report = vr.run_check(
            [sys.executable, "-c", "import time; time.sleep(1.4); print('done')"],
            check_id="hb", heartbeat_seconds=1, out=self._sink())
        self.assertGreaterEqual(report["heartbeats"], 1)
        self.assertEqual("PASS", report["outcome"])

    def test_chatty_child_never_heartbeats(self):
        report = vr.run_check(
            [sys.executable, "-c",
             "import time\nfor _ in range(6):\n    print('tick', flush=True)\n"
             "    time.sleep(0.12)\n"],
            check_id="chatty", heartbeat_seconds=1, out=self._sink())
        self.assertEqual(0, report["heartbeats"])
        self.assertEqual("PASS", report["outcome"])

    def test_first_heartbeat_not_immediate(self):
        # a child that stays silent for 0.4s (< interval) must not produce a
        # heartbeat before it finishes -- the old code emitted one instantly.
        report = vr.run_check(
            [sys.executable, "-c", "import time; time.sleep(0.4); print('ok')"],
            check_id="quick", heartbeat_seconds=1, out=self._sink())
        self.assertEqual(0, report["heartbeats"])
        self.assertEqual("PASS", report["outcome"])


# --------------------------------------------------------------------------- #
# B6 historical re-admission
# --------------------------------------------------------------------------- #

OWNER_DISPATCH = {
    "id": 900,
    "body": "Owner Decision: legacy re-admission for #2199 (bounded, no runtime "
            "guessing).",
}

HISTORICAL_BODY = (
    "Parent: #1314\n"
    "Owner Gate: approved\n"
    "Execution Role: HR-DEV-01\n"
    "Developer Closure: Result v2 / waiting-review\n"
)

PROJECT_FIELDS = {
    "wt": {"name": "AtomicTask"},
    "ps": {"name": "V0.0"},
    "pv": {"text": "V0.0.0.0"},
    "pr": {"name": "P1"},
}


class HistoricalReadmissionTest(unittest.TestCase):
    def _gh(self, issue_body, issue_number=2199, parent=1314,
            project=None, dispatch=None):
        dispatch = dispatch if dispatch is not None else OWNER_DISPATCH

        def fn(cmd):
            joined = " ".join(cmd)
            if joined.startswith("api repos/skawu/huayan/issues/comments/"):
                return dispatch
            if joined.startswith(f"api repos/skawu/huayan/issues/{issue_number}"):
                return {"number": issue_number, "state": "open",
                        "body": issue_body,
                        "parent": {"number": parent} if parent else None}
            if "graphql" in joined:
                nodes = [dict(project={"number": 2}, **(project or {}))]
                return {"data": {"repository": {"issue": {"projectItems": {
                    "nodes": nodes}}}}}
            raise AssertionError(f"unexpected gh call: {joined[:80]}")
        return fn

    def test_provable_historical_shape_emits_canonical_input(self):
        fn = self._gh(HISTORICAL_BODY, project=PROJECT_FIELDS)
        report = readmit.derive_readmission(
            2199, owner_dispatch_comment_id=900, gh_json_fn=fn)
        self.assertTrue(report["ok"])
        self.assertEqual(1314, report["historical_alias_parent"])
        self.assertIn("Parent WBS: #1314",
                      report["canonical_admission_input"][4])
        self.assertIn("Execution Role: HR-DEV-01",
                      report["canonical_admission_input"][5])
        self.assertTrue(report["normalizations"])
        self.assertTrue(report["zero_mutation"])

    def test_unprovable_owner_gate_blocks_with_zero_mutation(self):
        fn = self._gh("Parent: #1314\n", project=PROJECT_FIELDS)
        report = readmit.derive_readmission(
            2199, owner_dispatch_comment_id=900, gh_json_fn=fn)
        self.assertFalse(report["ok"])
        self.assertEqual(readmit.BLOCK_CODE, report["code"])
        self.assertEqual(tt.OWNER_GATE_UNKNOWN, report["owner_gate_fact_state"])

    def test_transport_failure_is_technical_not_owner_gate(self):
        def fn(cmd):
            raise OSError("gh: connection refused")
        report = readmit.derive_readmission(
            2199, owner_dispatch_comment_id=900, gh_json_fn=fn)
        self.assertFalse(report["ok"])
        self.assertEqual(tt.OWNER_GATE_UNKNOWN, report["owner_gate_fact_state"])
        self.assertTrue(report["zero_mutation"])
        self.assertEqual(tt.TRANSPORT_BLOCK_CODE, report["code"])

    def test_dispatch_for_other_issue_fails_closed(self):
        fn = self._gh(HISTORICAL_BODY, project=PROJECT_FIELDS,
                      dispatch={"id": 900,
                                "body": "legacy re-admission for #1234"})
        report = readmit.derive_readmission(
            2199, owner_dispatch_comment_id=900, gh_json_fn=fn)
        self.assertFalse(report["ok"])
        self.assertIn("different Issue", report["reason"])

    def test_v1_block_task_ineligible(self):
        body = HISTORICAL_BODY + "<!-- huayan-execution:v1 -->"
        fn = self._gh(body, project=PROJECT_FIELDS)
        report = readmit.derive_readmission(
            2199, owner_dispatch_comment_id=900, gh_json_fn=fn)
        self.assertFalse(report["ok"])
        self.assertIn("v1 execution block", report["reason"])

    def test_already_admitted_task_ineligible(self):
        body = HISTORICAL_BODY + "huayan_work_control"
        fn = self._gh(body, project=PROJECT_FIELDS)
        report = readmit.derive_readmission(
            2199, owner_dispatch_comment_id=900, gh_json_fn=fn)
        self.assertFalse(report["ok"])
        self.assertIn("Work Control v2", report["reason"])

    def test_duplicate_project_items_block(self):
        def fn(cmd):
            joined = " ".join(cmd)
            if joined.startswith("api repos/skawu/huayan/issues/comments/"):
                return OWNER_DISPATCH
            if joined.startswith("api repos/skawu/huayan/issues/2199"):
                return {"number": 2199, "state": "open", "body": HISTORICAL_BODY,
                        "parent": {"number": 1314}}
            if "graphql" in joined:
                nodes = [dict(project={"number": 2}, **PROJECT_FIELDS)
                         for _ in range(2)]
                return {"data": {"repository": {"issue": {"projectItems": {
                    "nodes": nodes}}}}}
            raise AssertionError("unexpected call")
        report = readmit.derive_readmission(
            2199, owner_dispatch_comment_id=900, gh_json_fn=fn)
        self.assertFalse(report["ok"])
        self.assertIn("missing/duplicate", report["reason"])


# --------------------------------------------------------------------------- #
# B7 transport taxonomy
# --------------------------------------------------------------------------- #

class TransportTaxonomyTest(unittest.TestCase):
    def test_decode_failure_classified_technical(self):
        report = tt.classify(UnicodeDecodeError("utf-8", b"\xff", 0, 1, "bad"))
        self.assertEqual(tt.CLASS_DECODE, report["class"])
        self.assertEqual(tt.TRANSPORT_BLOCK_CODE, report["code"])
        self.assertFalse(report["synthetic_owner_gate"])
        self.assertEqual(tt.OWNER_GATE_UNKNOWN, report["owner_gate_fact_state"])

    def test_subprocess_transport_classified_technical(self):
        report = tt.classify(subprocess.CalledProcessError(1, "gh"))
        self.assertIn(report["class"], (tt.CLASS_TRANSPORT, tt.CLASS_TOOLING))
        self.assertEqual(tt.OWNER_GATE_UNKNOWN, report["owner_gate_fact_state"])

    def test_transport_code_is_never_a_canonical_owner_gate_code(self):
        self.assertFalse(tt.is_canonical_owner_gate_code(tt.TRANSPORT_BLOCK_CODE))
        self.assertTrue(tt.is_canonical_owner_gate_code("GATE-ST-207"))

    def test_structural_admission_transport_outage_uses_taxonomy_code(self):
        body = body_text(with_control=False)
        with mock.patch.object(nv.ra, "collect_project_admission",
                               side_effect=UnicodeDecodeError(
                                   "utf-8", b"\xff", 0, 1, "bad")):
            result = nv.structural_admission(2552, body)
        self.assertFalse(result.ok)
        self.assertEqual(tt.TRANSPORT_BLOCK_CODE, result.code)
        self.assertFalse(tt.is_canonical_owner_gate_code(result.code))

    def test_canonical_owner_gate_block_still_maps_to_owner_gate_code(self):
        body = body_text(owner_gate="blocked", with_control=False)
        facts = mock.Mock(item_count=1, work_type="AtomicTask",
                          product_stage="V0.0", product_version="V0.0.0.0",
                          parent_item_count=1, parent_issue=1449,
                          github_parent_number=1449)
        with mock.patch.object(nv.ra, "collect_project_admission",
                               return_value=facts):
            result = nv.structural_admission(2552, body)
        self.assertFalse(result.ok)
        self.assertEqual("GATE-ST-207", result.code)
        self.assertTrue(tt.is_canonical_owner_gate_code(result.code))

    def test_taxonomy_never_synthesizes_owner_verdict(self):
        report = tt.classify(OSError("gh: connection refused"))
        self.assertNotIn(report["owner_gate_fact_state"],
                         (tt.OWNER_GATE_EXECUTABLE, tt.OWNER_GATE_BLOCKED))


if __name__ == "__main__":
    unittest.main()
