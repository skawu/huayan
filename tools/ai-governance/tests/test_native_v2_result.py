from __future__ import annotations

import json
import subprocess
import sys
import unittest
from pathlib import Path
from unittest import mock

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import native_v2_continuation as nvc  # noqa: E402
import native_v2_execute as engine  # noqa: E402
import native_v2_result as nvr  # noqa: E402
import native_v2_workspace as nvw  # noqa: E402
import validation_runner  # noqa: E402
from agent_governance import work_control_v2 as wc  # noqa: E402


def control(**over):
    base = dict(
        revision=1, work_goal_id="WG-T", issue=1, package_id="PKG-T",
        state=wc.STATE_READY, dispatch_id="a" * 32, round=1, max_rounds=3,
        mode=wc.MODE_FRESH, priority="P1", queue_order=1,
        executor_profile="HR-DEV-01", route="generic",
        dependencies={"issues": []}, base_policy="protected-main",
        owner_gate="not-required", planned_exit="waiting-review",
        correction=None)
    base.update(over)
    return wc.WorkControlV2(**base)


def publisher():
    published = []

    def _pub(issue, result):
        published.append(result)
        return {"ok": True, "idempotent": False, "result": result}

    return _pub, published


class ResultV2Test(unittest.TestCase):
    def test_waiting_review_requires_exact_pr_head(self):
        r = nvr.build_result(issue=1, work_goal_id="W", package_id="P",
                             dispatch_id="a" * 32, status="waiting-review",
                             round=1, agent_id="agent-A",
                             evidence={"validation": "ok"},
                             required_evidence=(),
                             active_pr=9, head_sha="b" * 40)
        self.assertEqual(9, r["active_pr"])
        with self.assertRaises(nvr.ResultV2Error):
            nvr.build_result(issue=1, work_goal_id="W", package_id="P",
                             dispatch_id="a" * 32, status="waiting-review",
                             round=1, agent_id="agent-A", evidence={"v": 1},
                             required_evidence=(),
                             head_sha="b" * 40)
        with self.assertRaises(nvr.ResultV2Error):
            nvr.build_result(issue=1, work_goal_id="W", package_id="P",
                             dispatch_id="a" * 32, status="waiting-review",
                             round=1, agent_id="agent-A", evidence={"v": 1},
                             required_evidence=(),
                             active_pr=9, head_sha="short")

    def test_pre_pr_terminal_must_not_carry_pr_head(self):
        for status in ("blocked", "needs-decision", "failed-mechanical"):
            with self.subTest(status=status):
                with self.assertRaises(nvr.ResultV2Error):
                    nvr.build_result(issue=1, work_goal_id="W", package_id="P",
                                     dispatch_id="a" * 32, status=status,
                                     round=1, agent_id="agent-A",
                                     evidence={"v": 1}, active_pr=9,
                                     head_sha="b" * 40)
                r = nvr.build_result(issue=1, work_goal_id="W", package_id="P",
                                     dispatch_id="a" * 32, status=status,
                                     round=1, agent_id="agent-A",
                                     evidence={"v": 1})
                self.assertIsNone(r["active_pr"])
                self.assertIsNone(r["head_sha"])

    def test_frozen_owner_routing_per_status(self):
        r = nvr.build_result(issue=1, work_goal_id="W", package_id="P",
                             dispatch_id="a" * 32, status="needs-decision",
                             round=1, agent_id="agent-A", evidence={"v": 1})
        self.assertTrue(r["owner_action_required"])
        self.assertEqual("decision", r["action_type"])
        self.assertTrue(r["blocking"])

    def test_publish_idempotent_and_readback(self):
        ctl = control()
        # the Result must bind to the SAME generation the live control carries,
        # because publication re-verifies that binding before appending.
        r1 = nvr.build_result(issue=1, work_goal_id=ctl.work_goal_id,
                              package_id=ctl.package_id,
                              dispatch_id=ctl.dispatch_id, status="blocked",
                              round=ctl.round, agent_id="agent-A",
                              evidence={"v": 1})
        bodies = []

        def comments(_issue):
            return [] if not bodies else [{"body": bodies[0], "id": 5}]

        def gh_json(cmd, context):
            if "-f" not in cmd:
                # fresh publication binding reads the Issue body
                return {"number": 1, "state": "open",
                        "body": wc.render_work_control(ctl)}
            body_arg = cmd[cmd.index("-f") + 1]
            assert body_arg.startswith("body=")
            bodies.append(body_arg[len("body="):])
            return {"id": 5}

        out = nvr.publish_result(1, r1, repo="skawu/huayan", gh_json=gh_json,
                                 read_comments=comments,
                                 read_issue=lambda i: {"number": i,
                                                       "state": "open"},
                                 expected_revision=ctl.revision)
        self.assertTrue(out["ok"])
        self.assertFalse(out["idempotent"])
        # exact semantic duplicate is idempotent (new result_id replaced)
        r2 = dict(r1)
        r2["result_id"] = "other-id"
        out2 = nvr.publish_result(1, r2, repo="skawu/huayan", gh_json=gh_json,
                                  read_comments=comments,
                                  read_issue=lambda i: {"number": i,
                                                        "state": "open"},
                                  expected_revision=ctl.revision)
        self.assertTrue(out2["idempotent"])
        # conflicting semantics block
        r3 = nvr.build_result(issue=1, work_goal_id=ctl.work_goal_id,
                              package_id=ctl.package_id,
                              dispatch_id=ctl.dispatch_id,
                              status="needs-decision", round=ctl.round,
                              agent_id="agent-A", evidence={"v": 1})
        with self.assertRaisesRegex(nvr.ResultV2Error, "conflicting"):
            nvr.publish_result(1, r3, repo="skawu/huayan", gh_json=gh_json,
                               read_comments=comments,
                               read_issue=lambda i: {"number": i,
                                                     "state": "open"},
                               expected_revision=ctl.revision)


class PublicationBindingTest(unittest.TestCase):
    """#2687 R2: the publication boundary must not append against stale facts.

    The Result is prepared from Work Control facts read earlier; between that
    read and the append the canonical generation can move.  These cases assert
    the writer is NOT called (zero append) when the fresh facts no longer agree.
    """

    def _publish(self, *, live_ctl, result, expected_revision):
        """Publish against ``live_ctl``; ``expected_revision`` is mandatory now.

        The binding is always supplied because it is required at the boundary;
        these cases vary the LIVE control to prove the drift checks fire.
        """
        writes = []

        def gh_json(cmd, context):
            if "-f" not in cmd:
                return {"number": 1, "state": "open",
                        "body": wc.render_work_control(live_ctl)}
            writes.append(list(cmd))
            return {"id": 501}

        try:
            nvr.publish_result(
                1, result, repo="skawu/huayan", gh_json=gh_json,
                read_comments=lambda i: [], read_issue=lambda i: {
                    "number": i, "state": "open"},
                expected_revision=expected_revision)
            outcome = "appended"
        except nvr.ResultV2Error as exc:
            outcome = str(exc)
        return outcome, writes

    def test_dispatch_drift_refuses_with_zero_append(self):
        prepared = control()
        result = nvr.build_result(
            issue=1, work_goal_id=prepared.work_goal_id,
            package_id=prepared.package_id, dispatch_id=prepared.dispatch_id,
            status="blocked", round=prepared.round, agent_id="agent-A",
            evidence={"v": 1})
        drifted = control(dispatch_id="b" * 32)
        outcome, writes = self._publish(live_ctl=drifted, result=result,
                                       expected_revision=prepared.revision)
        self.assertIn("RESULT-PUBLICATION-STALE", outcome)
        self.assertEqual([], writes, "stale generation must not be appended")

    def test_revision_drift_refuses_with_zero_append(self):
        """A revision bump keeps the dispatch but supersedes the generation."""
        prepared = control()
        result = nvr.build_result(
            issue=1, work_goal_id=prepared.work_goal_id,
            package_id=prepared.package_id, dispatch_id=prepared.dispatch_id,
            status="blocked", round=prepared.round, agent_id="agent-A",
            evidence={"v": 1})
        bumped = control(revision=7)
        outcome, writes = self._publish(live_ctl=bumped, result=result,
                                       expected_revision=prepared.revision)
        self.assertIn("RESULT-PUBLICATION-STALE", outcome)
        self.assertEqual([], writes, "superseded revision must not be appended")

    def test_work_goal_drift_refuses_with_zero_append(self):
        prepared = control()
        result = nvr.build_result(
            issue=1, work_goal_id=prepared.work_goal_id,
            package_id=prepared.package_id, dispatch_id=prepared.dispatch_id,
            status="blocked", round=prepared.round, agent_id="agent-A",
            evidence={"v": 1})
        outcome, writes = self._publish(live_ctl=control(work_goal_id="WG-OTHER"),
                                       result=result,
                                       expected_revision=prepared.revision)
        self.assertIn("RESULT-PUBLICATION-STALE", outcome)
        self.assertEqual([], writes)

    def test_unreadable_fresh_control_refuses_with_zero_append(self):
        prepared = control()
        result = nvr.build_result(
            issue=1, work_goal_id=prepared.work_goal_id,
            package_id=prepared.package_id, dispatch_id=prepared.dispatch_id,
            status="blocked", round=prepared.round, agent_id="agent-A",
            evidence={"v": 1})
        writes = []

        def gh_json(cmd, context):
            if "-f" not in cmd:
                return {"number": 1, "state": "open", "body": "no control here"}
            writes.append(list(cmd))
            return {"id": 501}

        with self.assertRaisesRegex(nvr.ResultV2Error,
                                    "RESULT-PUBLICATION-UNREADABLE"):
            nvr.publish_result(1, result, repo="skawu/huayan", gh_json=gh_json,
                               read_comments=lambda i: [],
                               read_issue=lambda i: {"number": i,
                                                     "state": "open"},
                               expected_revision=prepared.revision)
        self.assertEqual([], writes, "unreadable facts must not be appended")

    def test_unchanged_result_publishes_exactly_once(self):
        """B: unchanged facts mean the Result is appended exactly once."""
        ctl = control()
        result = nvr.build_result(
            issue=1, work_goal_id=ctl.work_goal_id,
            package_id=ctl.package_id, dispatch_id=ctl.dispatch_id,
            status="waiting-review", round=ctl.round, agent_id="agent-A",
            evidence={"v": 1}, active_pr=2726, head_sha="a" * 40)
        writes = []
        stored = []

        def gh_json(cmd, context):
            if "-f" not in cmd:
                return {"number": 1, "state": "open",
                        "body": wc.render_work_control(ctl)}
            writes.append(list(cmd))
            body = cmd[cmd.index("-f") + 1][len("body="):]
            stored.append({"id": 900, "body": body})
            return {"id": 900}

        out = nvr.publish_result(
            1, result, repo="skawu/huayan", gh_json=gh_json,
            read_comments=lambda i: list(stored),
            read_issue=lambda i: {"number": i, "state": "open"},
            expected_revision=ctl.revision)
        self.assertTrue(out["ok"])
        self.assertFalse(out["idempotent"])
        self.assertEqual(1, len(writes), "exactly one append")
        self.assertEqual(900, out["comment_id"])

    def test_revision_binding_is_mandatory(self):
        """R2-2: an unbound append would reopen the revision-drift hole."""
        ctl = control()
        result = nvr.build_result(
            issue=1, work_goal_id=ctl.work_goal_id,
            package_id=ctl.package_id, dispatch_id=ctl.dispatch_id,
            status="blocked", round=ctl.round, agent_id="agent-A",
            evidence={"v": 1})
        writes = []

        def gh_json(cmd, context):
            if "-f" not in cmd:
                return {"number": 1, "state": "open",
                        "body": wc.render_work_control(ctl)}
            writes.append(list(cmd))
            return {"id": 501}

        with self.assertRaisesRegex(nvr.ResultV2Error,
                                    "revision binding is mandatory"):
            nvr.publish_result(1, result, repo="skawu/huayan", gh_json=gh_json,
                               read_comments=lambda i: [],
                               read_issue=lambda i: {"number": i,
                                                     "state": "open"})
        self.assertEqual([], writes,
                         "an unbound append must never reach the writer")

    def test_prepared_control_supplies_the_revision(self):
        """R2-2: handing over the prepared control binds its revision."""
        ctl = control()
        result = nvr.build_result(
            issue=1, work_goal_id=ctl.work_goal_id,
            package_id=ctl.package_id, dispatch_id=ctl.dispatch_id,
            status="blocked", round=ctl.round, agent_id="agent-A",
            evidence={"v": 1})
        writes = []
        stored = []

        def gh_json(cmd, context):
            if "-f" not in cmd:
                return {"number": 1, "state": "open",
                        "body": wc.render_work_control(ctl)}
            writes.append(list(cmd))
            stored.append({"id": 501,
                           "body": cmd[cmd.index("-f") + 1][len("body="):]})
            return {"id": 501}

        out = nvr.publish_result(
            1, result, repo="skawu/huayan", gh_json=gh_json,
            read_comments=lambda i: list(stored),
            read_issue=lambda i: {"number": i, "state": "open"},
            prepared_control=ctl)
        self.assertTrue(out["ok"])
        self.assertEqual(1, len(writes))

    def test_same_dispatch_revision_drift_refuses_with_zero_append(self):
        """R2-2: revision may move while dispatch_id stays the same.

        This is the hole the mandatory binding closes: without it, a Result
        prepared for revision N could be appended onto revision N+k of the very
        same dispatch.
        """
        prepared = control()
        result = nvr.build_result(
            issue=1, work_goal_id=prepared.work_goal_id,
            package_id=prepared.package_id, dispatch_id=prepared.dispatch_id,
            status="blocked", round=prepared.round, agent_id="agent-A",
            evidence={"v": 1})
        moved = control(revision=prepared.revision + 4)
        self.assertEqual(prepared.dispatch_id, moved.dispatch_id,
                         "fixture must keep the dispatch identical")
        outcome, writes = self._publish(live_ctl=moved, result=result,
                                       expected_revision=prepared.revision)
        self.assertIn("RESULT-PUBLICATION-STALE", outcome)
        self.assertIn("revision drifted", outcome)
        self.assertEqual([], writes)

    def test_closure_binds_the_prepared_revision(self):
        """R2-2: the closure must hand the prepared revision to the publisher."""
        import native_v2_execute as nve

        seen = {}

        def publisher(issue, res, expected_revision=None):
            seen["rev"] = expected_revision
            return {"ok": True, "idempotent": False}

        nve._publish_with_revision(publisher, 1, {"result_id": "r"},
                                   control(revision=5))
        self.assertEqual(5, seen.get("rev"))

    def test_closure_tolerates_a_legacy_publisher(self):
        """R2-2: a publisher with the legacy two-arg shape still works."""
        import native_v2_execute as nve

        def legacy(issue, res):
            return {"ok": True, "idempotent": False}

        out = nve._publish_with_revision(legacy, 1, {"result_id": "r"},
                                         control(revision=5))
        self.assertTrue(out["ok"])

    def test_repeat_publish_of_unchanged_result_is_idempotent(self):
        """B: an exact semantic duplicate must not append a second record."""
        ctl = control()
        result = nvr.build_result(
            issue=1, work_goal_id=ctl.work_goal_id,
            package_id=ctl.package_id, dispatch_id=ctl.dispatch_id,
            status="waiting-review", round=ctl.round, agent_id="agent-A",
            evidence={"v": 1}, active_pr=2726, head_sha="a" * 40)
        writes = []
        stored = []

        def gh_json(cmd, context):
            if "-f" not in cmd:
                return {"number": 1, "state": "open",
                        "body": wc.render_work_control(ctl)}
            writes.append(list(cmd))
            stored.append({"id": 900,
                           "body": cmd[cmd.index("-f") + 1][len("body="):]})
            return {"id": 900}

        first = nvr.publish_result(
            1, result, repo="skawu/huayan", gh_json=gh_json,
            read_comments=lambda i: list(stored),
            read_issue=lambda i: {"number": i, "state": "open"},
            expected_revision=ctl.revision)
        self.assertFalse(first["idempotent"])
        self.assertEqual(1, len(writes))

        # A second publish of the SAME semantics (fresh result_id) is a no-op.
        repeat = dict(result)
        repeat["result_id"] = "different-id-same-semantics"
        second = nvr.publish_result(
            1, repeat, repo="skawu/huayan", gh_json=gh_json,
            read_comments=lambda i: list(stored),
            read_issue=lambda i: {"number": i, "state": "open"},
            expected_revision=ctl.revision)
        self.assertTrue(second["idempotent"])
        self.assertEqual(1, len(writes),
                         "an exact semantic duplicate must not append again")


class WorkspaceTest(unittest.TestCase):
    def _init_repo(self, root):
        subprocess.run(["git", "init", "-q", "-b", "main", str(root)], check=True)
        (root / "f.txt").write_text("seed\n", encoding="utf-8")
        subprocess.run(["git", "-C", str(root), "add", "f.txt"], check=True)
        subprocess.run(["git", "-C", str(root), "-c", "user.email=a@b",
                        "-c", "user.name=A", "commit", "-m", "seed"], check=True)
        return subprocess.run(["git", "-C", str(root), "rev-parse", "HEAD"],
                              capture_output=True,
                              text=True).stdout.strip()

    def test_materialize_and_commit_push(self):
        import tempfile
        pushes = []
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            start = self._init_repo(root)
            mat = nvw.materialize(root, start_sha=start,
                                  branch="governance/1-WG-T")
            self.assertEqual(start, mat["head"])
            (root / "impl.txt").write_text("impl\n", encoding="utf-8")
            out = nvw.commit_and_push(
                root, message="impl", branch="governance/1-WG-T",
                files=["impl.txt"],
                push_fn=lambda b, h: (pushes.append((b, h)) or (0, "ok")))
            self.assertEqual(1, len(pushes))
            self.assertIn("impl.txt", out["files"])
            # empty implementation blocks
            (root / "impl2.txt").write_text("x\n", encoding="utf-8")
            with self.assertRaisesRegex(nvw.WorkspaceError, "empty"):
                nvw.commit_and_push(root, message="empty", branch="b2",
                                    files=[], push_fn=lambda b, h: (0, "ok"))

    def test_recover_from_remote_no_local_authority(self):
        import tempfile
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            self._init_repo(root)
            # real origin: bare clone + push the delivery branch
            bare = root / "origin.git"
            subprocess.run(["git", "clone", "-q", "--bare", str(root),
                            str(bare)], check=True)
            subprocess.run(["git", "-C", str(root), "remote", "add", "origin",
                            str(bare)], check=True)
            head = subprocess.run(["git", "-C", str(root), "rev-parse", "HEAD"],
                                  capture_output=True, text=True).stdout.strip()
            subprocess.run(["git", "-C", str(root), "push", "-q", "origin",
                            f"main:governance/1-WG-T"], check=True)
            rec = nvw.recover_from_remote(root, branch="governance/1-WG-T",
                                          remote_reader=lambda b: head)
            self.assertTrue(rec["recoverable"])
            self.assertTrue(rec["local_matches_remote"])
            # local drift is disclosed, never authoritative
            rec = nvw.recover_from_remote(root, branch="governance/1-WG-T",
                                          remote_reader=lambda b: "c" * 40)
            self.assertTrue(rec["recoverable"])
            self.assertFalse(rec["local_matches_remote"])
            # absent remote branch / unreadable remote => not recoverable
            rec = nvw.recover_from_remote(root, branch="missing",
                                          remote_reader=lambda b: None)
            self.assertFalse(rec["recoverable"])


class TempGuardTest(unittest.TestCase):
    def test_tracked_scratch_fails(self):
        import tempfile
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            subprocess.run(["git", "init", "-q", "-b", "main", str(root)],
                           check=True)
            (root / "temp").mkdir()
            (root / "temp" / "x.txt").write_text("t\n", encoding="utf-8")
            subprocess.run(["git", "-C", str(root), "add", "temp/x.txt"],
                           check=True)
            violations = temp_guard_scan(root)
            self.assertTrue(any("temp/x.txt" == v[0] for v in violations))

    def test_untracked_temp_is_allowed(self):
        import tempfile
        with tempfile.TemporaryDirectory() as td:
            root = Path(td)
            subprocess.run(["git", "init", "-q", "-b", "main", str(root)],
                           check=True)
            (root / "temp").mkdir()
            (root / "temp" / "x.txt").write_text("t\n", encoding="utf-8")
            self.assertEqual([], temp_guard_scan(root))


def temp_guard_scan(root):
    import temp_workspace_guard
    return temp_workspace_guard.scan_violations(root)


class ValidationRunnerTest(unittest.TestCase):
    def test_plan_requires_list_cmd(self):
        with self.assertRaises(ValueError):
            validation_runner.run_plan(
                {"checks": [{"id": "x", "cmd": "string-not-list"}]}, ".")

    def test_run_plan_reports_exact_failures(self):
        plan = {"checks": [
            {"id": "pass", "cmd": [sys.executable, "-c", "pass"]},
            {"id": "fail", "cmd": [sys.executable, "-c", "raise SystemExit(3)"]}]}
        report = validation_runner.run_plan(plan, ".")
        self.assertFalse(report["ok"])
        self.assertEqual([("pass", True), ("fail", False)],
                         [(c["id"], c["ok"]) for c in report["checks"]])
        self.assertEqual(3, report["checks"][1]["rc"])


class ExecuteClosureTest(unittest.TestCase):
    def _fakes(self, validation_ok=True, existing_prs=None,
               pr_fail=None, commit_fail=None):
        published = []
        pushes = []
        plan = {"checks": [{"id": "t", "cmd": [sys.executable, "-c", "pass"]}]}

        def runner_fn(_plan, _ws):
            return {"ok": validation_ok,
                    "summary": "1/1 passed" if validation_ok else "0/1 passed",
                    "checks": [{"id": "t", "ok": validation_ok,
                                "rc": 0 if validation_ok else 1,
                                "output_tail": ""}]}

        def commit_and_push_stub(ws, *, message, branch, files, runner,
                                 push_fn):
            if commit_fail:
                raise nvw.WorkspaceError(commit_fail)
            if not files:
                raise nvw.WorkspaceError("empty implementation")
            pushes.append((branch, "b" * 40))
            return {"branch": branch, "head": "b" * 40, "files": files}

        def pr_creator(branch, head, title, body):
            if pr_fail:
                raise RuntimeError(pr_fail)
            return 77

        def result_publisher(issue, result):
            published.append(result)
            return {"ok": True, "idempotent": False, "result": result}

        return {"plan": plan, "runner_fn": runner_fn,
                "commit": commit_and_push_stub, "pr_creator": pr_creator,
                "pr_lister": lambda issue: existing_prs or [],
                "publisher": result_publisher, "published": published,
                "pushes": pushes}

    def _run(self, fakes, ctl=None, files=("impl.txt",), workspace=None):
        with mock.patch.object(engine.validation_runner, "run_plan",
                               fakes["runner_fn"]), \
                mock.patch.object(engine, "commit_and_push", fakes["commit"]):
            return engine.run_execution_closure(
                control=ctl or control(), agent_id="agent-A",
                workspace=workspace or _clean_ws(),
                files=list(files), plan=fakes["plan"], commit_message="impl",
                git_runner=None, push_fn=lambda b, h: (0, "ok"),
                pr_creator=fakes["pr_creator"], pr_lister=fakes["pr_lister"],
                result_publisher=fakes["publisher"],
                validation_runner_fn=fakes["runner_fn"])

    def test_success_publishes_waiting_review_bound_to_pr_head(self):
        fakes = self._fakes()
        report = self._run(fakes)
        self.assertEqual("WAITING-REVIEW-PUBLISHED", report["code"])
        self.assertEqual(1, len(fakes["published"]))
        result = fakes["published"][0]
        self.assertEqual("waiting-review", result["status"])
        self.assertEqual(77, result["active_pr"])
        self.assertEqual("b" * 40, result["head_sha"])

    def test_validation_fail_publishes_blocked(self):
        fakes = self._fakes(validation_ok=False)
        report = self._run(fakes)
        self.assertTrue(report["blocked"])
        self.assertEqual("VALIDATION-BLOCK", report["code"])
        self.assertEqual("blocked", fakes["published"][0]["status"])

    def test_q16_violation_publishes_blocked(self):
        fakes = self._fakes()
        with tempfile_deck() as td:
            root = Path(td)
            subprocess.run(["git", "init", "-q", "-b", "main", str(root)],
                           check=True)
            (root / "temp").mkdir()
            (root / "temp" / "tracked.txt").write_text("t\n", encoding="utf-8")
            subprocess.run(["git", "-C", str(root), "add", "temp/tracked.txt"],
                           check=True)
            with mock.patch.object(engine.validation_runner, "run_plan",
                                   fakes["runner_fn"]), \
                    mock.patch.object(engine, "commit_and_push",
                                      fakes["commit"]):
                report = engine.run_execution_closure(
                    control=control(), agent_id="agent-A", workspace=str(root),
                    files=["impl.txt"], plan=fakes["plan"],
                    commit_message="impl", git_runner=None,
                    push_fn=lambda b, h: (0, "ok"),
                    pr_creator=fakes["pr_creator"],
                    pr_lister=fakes["pr_lister"],
                    result_publisher=fakes["publisher"],
                    validation_runner_fn=fakes["runner_fn"])
        self.assertTrue(report["blocked"])
        self.assertEqual("Q16-HYGIENE-BLOCK", report["code"])

    def test_empty_implementation_publishes_failed_mechanical(self):
        fakes = self._fakes()
        report = self._run(fakes, files=[])
        self.assertTrue(report["blocked"])
        self.assertEqual("IMPLEMENTATION-MECHANICAL-FAIL", report["code"])
        self.assertEqual("failed-mechanical", fakes["published"][0]["status"])

    def test_duplicate_pr_publishes_blocked(self):
        fakes = self._fakes(existing_prs=[
            {"number": 5, "base": "main", "head": "x", "head_sha": "b" * 40}])
        report = self._run(fakes)
        self.assertTrue(report["blocked"])
        self.assertEqual("DUPLICATE-PR-BLOCK", report["code"])


def tempfile_deck():
    import tempfile
    return tempfile.TemporaryDirectory()


def _clean_ws():
    """A pristine isolated git workspace for engine tests (Q16-clean)."""
    import tempfile
    td = tempfile.mkdtemp(prefix="engine-ws-")
    root = Path(td)
    subprocess.run(["git", "init", "-q", "-b", "main", str(root)], check=True)
    (root / "README.md").write_text("seed\n", encoding="utf-8")
    subprocess.run(["git", "-C", str(root), "add", "README.md"], check=True)
    subprocess.run(["git", "-C", str(root), "-c", "user.email=a@b",
                    "-c", "user.name=A", "commit", "-m", "seed"], check=True)
    return str(root)


class ContinuationTest(unittest.TestCase):
    def test_context_verify_and_stale_dispatch(self):
        ctl = control()
        claim = nvc.build_claim_v2(ctl, agent_id="agent-A", start_sha="b" * 40)
        ctx = nvc.build_developer_execution_context(ctl, claim=claim,
                                                    start_sha="b" * 40,
                                                    agent_id="agent-A")
        verdict = nvc.verify_continuation(
            ctx, control_fresh=ctl, claim_readable=True, claims=[claim],
            result_readable=True, results=[])
        self.assertTrue(verdict["ok"])
        # dispatch moved -> stale
        verdict = nvc.verify_continuation(
            ctx, control_fresh=control(dispatch_id="d" * 32, revision=2),
            claim_readable=True, claims=[claim], result_readable=True,
            results=[])
        self.assertFalse(verdict["ok"])
        self.assertEqual("DISPATCH-STALE", verdict["code"])
        # terminal result already published
        verdict = nvc.verify_continuation(
            ctx, control_fresh=ctl, claim_readable=True, claims=[claim],
            result_readable=True,
            results=[{"dispatch_id": ctl.dispatch_id,
                      "status": "waiting-review"}])
        self.assertEqual("RESULT-ALREADY-TERMINAL", verdict["code"])
        # foreign claim winner
        other = dict(claim, claim_id="other")
        verdict = nvc.verify_continuation(
            ctx, control_fresh=ctl, claim_readable=True, claims=[other],
            result_readable=True, results=[])
        self.assertEqual("CLAIM-LOST", verdict["code"])

    def test_publish_claim_v2_appends_and_rearbitrates(self):
        ctl = control()
        claim = nvc.build_claim_v2(ctl, agent_id="agent-A", start_sha="b" * 40)
        bodies = []

        def comments(_issue):
            return [] if not bodies else [{"body": bodies[0], "id": 6}]

        def gh_json(cmd, context):
            body_arg = cmd[cmd.index("-f") + 1]
            bodies.append(body_arg[len("body="):])
            return {"id": 6}

        out = nvc.publish_claim_v2(1, claim, repo="skawu/huayan",
                                   gh_json=gh_json, read_comments=comments)
        self.assertTrue(out["ok"])
        self.assertEqual(claim["claim_id"], out["claim"]["claim_id"])

    def test_session_loop_two_ready_tasks_sequential(self):
        controls = [control(issue=1), control(issue=2)]
        calls = {"resolved": 0, "claimed": 0, "executed": 0}

        def resolver():
            if calls["resolved"] >= 2:
                return {"kind": "QUEUE-EMPTY"}
            ctl = controls[calls["resolved"]]
            calls["resolved"] += 1
            return {"kind": "EXECUTE", "control": ctl}

        def claim_appender(decision):
            calls["claimed"] += 1

        def executor(decision):
            calls["executed"] += 1
            return {"ok": True, "code": "WAITING-REVIEW-PUBLISHED"}

        def result_releaser(report):
            return report.get("code") == "WAITING-REVIEW-PUBLISHED"

        loop = nvc.session_loop(resolver=resolver, claim_appender=claim_appender,
                                executor=executor,
                                result_releaser=result_releaser)
        self.assertTrue(loop["queue_empty"])
        self.assertEqual(2, calls["executed"])
        self.assertEqual([1, 2], [e["issue"] for e in loop["executed"]])
        self.assertFalse(loop["v1_fallback"])

    def test_session_loop_no_v1_fallback_on_block(self):
        def resolver():
            return {"kind": "BLOCK", "code": "B-X", "reason": "r"}

        loop = nvc.session_loop(resolver=resolver, claim_appender=lambda d: None,
                                executor=lambda d: {},
                                result_releaser=lambda r: True)
        self.assertFalse(loop["queue_empty"])
        self.assertEqual("B-X", loop["stopped"]["code"])
        self.assertFalse(loop["v1_fallback"])


class BootstrapEntryTest(unittest.TestCase):
    def test_native_v2_session_entry_wires_resolver(self):
        import bootstrap_remote_main as brm
        import native_v2 as nv2
        decision = wc.ResolverDecision(wc.EXECUTE, mode="fresh", code="X-FRESH",
                                       reason="r")
        with mock.patch.object(nv2, "resolve_pre_claim",
                               return_value=decision) as _:
            out = brm.native_v2_session_entry(issue=1, agent_id="agent-A")
        self.assertTrue(out["ok"])
        self.assertEqual("EXECUTE", out["decision"]["kind"])


if __name__ == "__main__":
    unittest.main()
