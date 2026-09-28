from __future__ import annotations

import json
import tempfile
import unittest
from pathlib import Path
from types import SimpleNamespace
from unittest import mock

import executor_host_broker as broker
import native_v2_result as nvr
from agent_governance import work_control_v2 as wc
from agent_governance import workspace_ownership as ownership

WRITER = "exec-terminal-writer"
WORKSPACE = "ws-terminal-workspace"
RUNTIME = "b" * 32
LEASE = "c" * 32
DISPATCH = "d" * 32
HEAD = "e" * 40
REPO = "skawu/huayan"
ISSUE = 2776
PR = 2997
BRANCH = "feature/terminal-test"


def control(*, required=()):
    return wc.WorkControlV2(
        revision=9, work_goal_id="WG-TERM", issue=ISSUE,
        package_id="PKG-TERM", state=wc.STATE_READY,
        dispatch_id=DISPATCH, round=1, max_rounds=2, mode=wc.MODE_FRESH,
        priority="P0", queue_order=1, executor_profile="EXECUTOR.DEVELOPER",
        route="local", dependencies={"issues": [], "prs": []},
        base_policy="protected-main", owner_gate="approved",
        planned_exit="waiting-review", correction=None,
        required_evidence=tuple(required))


def packet():
    return {
        "schema": "huayan-local-execution-packet/v1",
        "packet_id": "terminal-packet", "issue": ISSUE, "pr": PR,
        "repository": REPO, "work_goal_id": "WG-TERM",
        "package_id": "PKG-TERM", "dispatch_id": DISPATCH, "round": 1,
        "writer_id": WRITER, "workspace_id": WORKSPACE, "lease_id": LEASE,
        "branch": BRANCH, "expected_remote_head": "f" * 40,
        "accepted_control_plane_commit": "a" * 40,
        "temporary_helper_budget": 0, "allow_commit": True,
        "allow_push": True, "stop_after_push": True,
        "assignment_generation": 4, "allowed_files": ["src/**"],
        "allowed_maintained_tools": [], "wall_deadline_seconds": 30,
    }


class _ReadBack:
    def __init__(self, payload):
        self.payload = payload


class FakeStore:
    def __init__(self, ctl):
        self.ctl = ctl
        self.comments = []
        self.posts = 0

    def read_issue(self, issue):
        assert issue == ISSUE
        return {"number": ISSUE, "state": "open", "body": wc.render_work_control(self.ctl)}

    def fetch_comments(self, issue):
        assert issue == ISSUE
        return list(self.comments)

    def read_pr(self, pr):
        assert pr == PR
        return {"number": PR, "state": "open",
                "head": {"sha": HEAD, "ref": BRANCH,
                         "repo": {"full_name": REPO}}}

    def read_branch_head(self, branch):
        assert branch == BRANCH
        return HEAD

    def create_comment(self, issue, body, verifier=None):
        assert issue == ISSUE
        item = {"id": 900 + self.posts, "body": body}
        if verifier is not None:
            assert verifier(item)
        self.posts += 1
        self.comments.append(item)
        return _ReadBack(item)

    def json(self, command, label):
        del label
        # Result-v2 only needs this fallback for read operations in special
        # correction/rebind paths.  The basic Host terminal fixture is fresh.
        raise AssertionError(f"unexpected generic Store read: {command}")


class ExecutorHostTerminalTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name).resolve()
        (self.root / ".git").mkdir()
        ownership.acquire_ownership(
            self.root, writer_id=WRITER, workspace_id=WORKSPACE,
            runtime_instance_id=RUNTIME, lease_id=LEASE)
        self.context = broker.HostContext(
            self.root, REPO, WRITER, WORKSPACE, RUNTIME, LEASE,
            "EXECUTOR.DEVELOPER")
        self.assignment = SimpleNamespace(
            packet=packet(), assignment_generation=4, source="test")

    def tearDown(self):
        self.tmp.cleanup()

    def _fresh(self, context, gh_json=None):
        del gh_json
        return ownership.require_ownership(
            context.repository_root, writer_id=WRITER,
            workspace_id=WORKSPACE, runtime_instance_id=RUNTIME,
            lease_id=LEASE), self.assignment

    def _git_text(self, argv, **kwargs):
        del kwargs
        key = tuple(argv)
        if key == ("git", "symbolic-ref", "--quiet", "--short", "HEAD"):
            return BRANCH
        if key == ("git", "status", "--porcelain=v1", "--untracked-files=all"):
            return ""
        if key == ("git", "rev-parse", "HEAD"):
            return HEAD
        raise AssertionError(argv)

    def payload(self, *, status=nvr.STATUS_WAITING_REVIEW, evidence=None):
        return {"status": status, "summary": "mechanical DoD complete",
                "evidence_json": json.dumps(evidence or {"proof": {"ok": True}})}

    def test_waiting_review_result_is_terminal_but_broker_retains_exact_owner(self):
        store = FakeStore(control())
        with mock.patch.object(broker._core, "_fresh_assignment", side_effect=self._fresh), \
             mock.patch.object(broker._core, "_git_text", side_effect=self._git_text):
            out = broker.terminal_action(self.context, self.payload(), store=store)
        self.assertEqual("RESULT0", out["code"])
        self.assertFalse(out["ownership_released"])
        self.assertTrue(out["ownership_retained"])
        self.assertEqual(1, store.posts)
        live = ownership.read_ownership(self.root)
        self.assertIsNotNone(live)
        self.assertEqual(RUNTIME, live.runtime_instance_id)
        readable, results = nvr.parse_results(store.comments)
        self.assertTrue(readable)
        self.assertEqual(1, len(results))
        self.assertEqual(RUNTIME, results[0]["agent_id"])
        self.assertEqual(PR, results[0]["active_pr"])
        self.assertEqual(HEAD, results[0]["head_sha"])

    def test_duplicate_terminal_is_refused_after_one_durable_result(self):
        store = FakeStore(control())
        with mock.patch.object(broker._core, "_fresh_assignment", side_effect=self._fresh), \
             mock.patch.object(broker._core, "_git_text", side_effect=self._git_text):
            first = broker.terminal_action(self.context, self.payload(), store=store)
            self.assertEqual("RESULT0", first["code"])
            with self.assertRaises(broker.BrokerError) as caught:
                broker.terminal_action(self.context, self.payload(), store=store)
        self.assertEqual(broker.ADS_TERMINAL_RESULT_REFUSED, caught.exception.code)
        self.assertEqual(1, store.posts)
        readable, results = nvr.parse_results(store.comments)
        self.assertTrue(readable)
        self.assertEqual(1, len(results))
        live = ownership.read_ownership(self.root)
        self.assertIsNotNone(live)
        self.assertEqual(RUNTIME, live.runtime_instance_id)

    def test_waiting_review_without_source_delta_refuses_before_result(self):
        store = FakeStore(control())
        no_delta_packet = dict(packet())
        no_delta_packet["expected_remote_head"] = HEAD
        no_delta = SimpleNamespace(
            packet=no_delta_packet, assignment_generation=4, source="test:no-delta")

        def fresh(context, gh_json=None):
            del gh_json
            live = ownership.require_ownership(
                context.repository_root, writer_id=WRITER,
                workspace_id=WORKSPACE, runtime_instance_id=RUNTIME,
                lease_id=LEASE)
            return live, no_delta

        with mock.patch.object(broker._core, "_fresh_assignment", side_effect=fresh), \
             mock.patch.object(broker._core, "_git_text", side_effect=self._git_text):
            with self.assertRaises(broker.BrokerError) as caught:
                broker.terminal_action(self.context, self.payload(), store=store)
        self.assertEqual(broker.ADS_TERMINAL_DELIVERY_REFUSED, caught.exception.code)
        self.assertEqual(0, store.posts)
        self.assertEqual([], store.comments)
        self.assertIsNotNone(ownership.read_ownership(self.root))

    def test_same_generation_assignment_scope_drift_refuses_before_result_publication(self):
        store = FakeStore(control())
        drifted_packet = dict(packet())
        drifted_packet["allowed_files"] = ["different/**"]
        drifted = SimpleNamespace(
            packet=drifted_packet, assignment_generation=4, source="test:drifted")
        assignments = iter((self.assignment, drifted))

        def fresh(context, gh_json=None):
            del gh_json
            live = ownership.require_ownership(
                context.repository_root, writer_id=WRITER,
                workspace_id=WORKSPACE, runtime_instance_id=RUNTIME,
                lease_id=LEASE)
            return live, next(assignments)

        with mock.patch.object(broker._core, "_fresh_assignment", side_effect=fresh), \
             mock.patch.object(broker._core, "_git_text", side_effect=self._git_text):
            with self.assertRaises(broker.BrokerError) as caught:
                broker.terminal_action(self.context, self.payload(), store=store)
        self.assertEqual(broker.ADS_TERMINAL_CONTROL_REFUSED, caught.exception.code)
        self.assertEqual(0, store.posts)
        self.assertEqual([], store.comments)
        self.assertIsNotNone(ownership.read_ownership(self.root))

    def test_dirty_workspace_refuses_result_and_preserves_owner(self):
        store = FakeStore(control())

        def dirty(argv, **kwargs):
            if tuple(argv) == ("git", "symbolic-ref", "--quiet", "--short", "HEAD"):
                return BRANCH
            if tuple(argv) == ("git", "status", "--porcelain=v1", "--untracked-files=all"):
                return " M src/x.cpp"
            raise AssertionError(argv)

        with mock.patch.object(broker._core, "_fresh_assignment", side_effect=self._fresh), \
             mock.patch.object(broker._core, "_git_text", side_effect=dirty):
            with self.assertRaises(broker.BrokerError) as caught:
                broker.terminal_action(self.context, self.payload(), store=store)
        self.assertEqual(broker.ADS_TERMINAL_HYGIENE_REFUSED, caught.exception.code)
        self.assertEqual(0, store.posts)
        self.assertIsNotNone(ownership.read_ownership(self.root))

    def test_missing_required_runtime_evidence_cannot_wait_review(self):
        required = ({"evidence_id": "Q17", "kind": wc.RUNTIME_PROOF,
                     "assertion_id": "Q17", "waiver": {}},)
        store = FakeStore(control(required=required))
        with mock.patch.object(broker._core, "_fresh_assignment", side_effect=self._fresh), \
             mock.patch.object(broker._core, "_git_text", side_effect=self._git_text):
            with self.assertRaises(broker.BrokerError) as caught:
                broker.terminal_action(self.context, self.payload(evidence={}), store=store)
        self.assertEqual(broker.ADS_TERMINAL_RESULT_REFUSED, caught.exception.code)
        self.assertEqual(0, store.posts)
        self.assertIsNotNone(ownership.read_ownership(self.root))

    def test_profile_drift_refuses_before_result(self):
        store = FakeStore(control())
        foreign = broker.HostContext(
            self.root, REPO, WRITER, WORKSPACE, RUNTIME, LEASE,
            "EXECUTOR.OTHER")
        with mock.patch.object(broker._core, "_fresh_assignment", side_effect=self._fresh):
            with self.assertRaises(broker.BrokerError) as caught:
                broker.terminal_action(foreign, self.payload(), store=store)
        self.assertEqual(broker.ADS_TERMINAL_CONTROL_REFUSED, caught.exception.code)
        self.assertEqual(0, store.posts)


if __name__ == "__main__":
    unittest.main()
