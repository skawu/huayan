#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Focused tests for the S2-B1 runtime boundary (HR-04 correction `5477573450`).

Proves the packet's required focused evidence:
- a fresh claimed task yields an exact dispatch-bound ``must_continue=true``
  ``developer-execution-context``, NOT ``EXECUTE-IMPLEMENTATION-PENDING``;
- same-session continuation after a (synthetic) implementation delta re-rereads
  authority and reaches validation / PR / Result closure;
- stale dispatch / changed Control / foreign Claim / wrong branch / dependency
  drift between context and continuation fail closed;
- continuation without an implementation delta fails mechanically without
  synthesizing a Human Owner Gate;
- the ordinary generic path still has zero v1 fallback.
"""
from __future__ import annotations

import json
import subprocess
import sys
import tempfile
import unittest
from datetime import datetime, timedelta, timezone
from pathlib import Path
from unittest import mock

ROOT = Path(__file__).resolve().parents[1]  # tools/ai-governance
REPO = ROOT.parent.parent
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import native_v2 as nv  # noqa: E402
import native_v2_continuation as nvc  # noqa: E402
import native_v2_execute as engine  # noqa: E402
import transport_taxonomy as tt  # noqa: E402
from agent_governance import work_control_v2 as wc  # noqa: E402

NOW = datetime(2026, 8, 31, 15, 0, tzinfo=timezone.utc)
CTX = {
    "issue": 2562,
    "dispatch_id": "DISP-9",
    "work_goal_id": "WG-9",
    "package_id": "PKG-9",
    "claim_id": "CLAIM-9",
    "agent_id": "agent-A",
    "branch": "chore/2562",
    "workspace": "/tmp/ws",
    "start_sha": "b" * 40,
    "validation_profile": "docs",
}


def control_body(issue=2562, dispatch="DISP-9", package="PKG-9",
                 goal="WG-9", state="ready", revision=1):
    ctl = dict(
        revision=revision, work_goal_id=goal, issue=issue,
        package_id=package, state=state, dispatch_id=dispatch, round=1,
        max_rounds=2, mode=wc.MODE_FRESH, priority="P0", queue_order=1,
        executor_profile="local-senior-dev", route="docs.formal",
        dependencies={"issues": [], "prs": []},
        base_policy="remote-main-at-claim", owner_gate="approved",
        planned_exit="completed", correction=None,
    )
    return wc.render_work_control(wc.WorkControlV2(**ctl))


def claim(agent="agent-A", claim_id="CLAIM-9", package="PKG-9",
          claimed_hours_ago=1, lease_hours=2, dispatch="DISP-9"):
    return {
        "schema_version": 1,
        "claim_id": claim_id,
        "agent_id": agent,
        "package_id": package,
        "claimed_at": (NOW - timedelta(hours=claimed_hours_ago)).isoformat(),
        "lease_until": (NOW + timedelta(hours=lease_hours)).isoformat(),
        "remote_main_sha": "b" * 40,
        "round": 1,
        "issue": 2562,
        "start_sha": "b" * 40,
        "branch": "chore/2562",
        "dispatch_id": dispatch,
        "work_goal_id": "WG-9",
        "mode": "fresh",
        "max_rounds": 2,
        "signature": "sig",
    }


def good_gh(body_issue=2562, dispatch="DISP-9", package="PKG-9",
            goal="WG-9", state="ready", revision=1):
    def fn(cmd):
        joined = " ".join(cmd)
        assert joined.startswith("api repos/skawu/huayan/issues/"), joined[:80]
        return {"number": body_issue, "state": "open",
                "body": control_body(body_issue, dispatch, package, goal,
                                     state, revision)}
    return fn


def good_env(repo: Path):
    """A git repo on the canonical branch, HEAD descendant of start_sha."""
    subprocess.run(["git", "init", "-q", "-b", "chore/2562", str(repo)],
                   check=True)
    (repo / "f.txt").write_text("seed\n", encoding="utf-8")
    subprocess.run(["git", "-C", str(repo), "add", "f.txt"], check=True)
    subprocess.run(
        ["git", "-C", str(repo), "-c", "user.email=a@b", "-c", "user.name=A",
         "commit", "-m", "seed"], check=True)
    seed = subprocess.run(["git", "-C", str(repo), "rev-parse", "HEAD"],
                          capture_output=True, text=True).stdout.strip()
    return seed


def always_pass_runner(cmd, check_id="c", **kwargs):
    return {"check_id": check_id, "outcome": "PASS", "reason": "",
            "returncode": 0, "elapsed": 0, "timed_out": False,
            "heartbeats": 0}


class ContextShapeTest(unittest.TestCase):
    """packet proof 1: fresh claimed task -> exact dispatch-bound context."""

    def test_context_is_exact_and_dispatch_bound(self):
        context = nvc.build_developer_execution_context(
            issue=2562, dispatch_id="DISP-9", work_goal_id="WG-9",
            package_id="PKG-9", claim_id="CLAIM-9", route="docs.formal",
            branch="chore/2562", workspace="/tmp/ws", start_sha="b" * 40,
            agent_id="agent-A", validation_profile="docs")
        self.assertEqual("DEVELOPER-EXECUTION-CONTEXT", context["code"])
        self.assertTrue(context["must_continue"])
        self.assertFalse(context["terminal"])
        self.assertEqual("DISP-9", context["dispatch_id"])
        self.assertEqual("CLAIM-9", context["claim_id"])
        self.assertEqual(2562, context["issue"])
        self.assertEqual("agent-A", context["agent_id"])
        self.assertNotIn("EXECUTE-IMPLEMENTATION-PENDING", json.dumps(context))
        self.assertNotIn("NATIVE-V2-HANDOFF", json.dumps(context))
        cmd = context["continuation_command"]
        for needle in ("native_v2_continuation.py", "--dispatch-id DISP-9",
                       "--claim-id CLAIM-9", "--package-id PKG-9",
                       "--work-goal-id WG-9", "--issue 2562"):
            self.assertIn(needle, cmd)
        self.assertIn("implement", context["next"])
        self.assertIn("Work Control v2 mutation", context["forbidden_scope"])

    def test_production_entry_publishes_context_not_pending(self):
        source = (ROOT / "bootstrap_remote_main.py").read_text(encoding="utf-8")
        self.assertNotIn("NATIVE-V2-HANDOFF", source)
        self.assertNotIn("EXECUTE-IMPLEMENTATION-PENDING", source)
        self.assertIn("build_developer_execution_context", source)


class ContinuationVerifyTest(unittest.TestCase):
    """packet proof 3: authority re-read failures fail closed, mechanically."""

    def _verify(self, ctx=None, *, gh=None, claims=None, deps=(True, True),
                prs=None, repo_seed=True, now=NOW):
        ctx = {**CTX, **(ctx or {})}
        # P0-G: continuation authority is the remote canonical branch HEAD, not
        # local workspace git state. Mock the remote facts so the happy path has
        # a well-formed remote ancestry (HEAD descendant of the claimed start).
        with mock.patch.object(nv, "fetch_remote_main_sha",
                               return_value=ctx["start_sha"]), \
                mock.patch.object(nv, "ancestry_status",
                                  return_value=(True, True)):
            with tempfile.TemporaryDirectory() as td:
                repo = Path(td)
                if repo_seed:
                    subprocess.run(["git", "init", "-q", "-b", "chore/2562",
                                    str(repo)], check=True)
                    (repo / "f.txt").write_text("seed\n", encoding="utf-8")
                    subprocess.run(["git", "-C", str(repo), "add", "f.txt"],
                                   check=True)
                    subprocess.run(
                        ["git", "-C", str(repo), "-c", "user.email=a@b",
                         "-c", "user.name=A", "commit", "-m", "seed"], check=True)
                    seed = subprocess.run(
                        ["git", "-C", str(repo), "rev-parse", "HEAD"],
                        capture_output=True, text=True).stdout.strip()
                    if ctx["start_sha"] == "b" * 40:
                        ctx = {**ctx, "start_sha": seed}
                return nvc.verify_continuation(
                    ctx, workspace=repo, control_root=ROOT,
                    gh_json_fn=gh or good_gh(),
                    claims_reader=claims or (lambda n: [claim()]),
                    dependency_reader=(lambda control: deps),
                    pr_lister=(lambda: prs if prs is not None else []),
                    now=now)

    def test_current_generation_verifies(self):
        report = self._verify()
        self.assertTrue(report["ok"], json.dumps(report, ensure_ascii=False))
        self.assertEqual("CONTINUATION-VERIFIED", report["code"])

    def test_work_control_changed_fails_closed(self):
        report = self._verify(gh=good_gh(dispatch="DISP-OTHER"))
        self.assertFalse(report["ok"])
        self.assertEqual(nvc.CODE_CONTROL_CHANGED, report["code"])

    def test_work_control_state_drift_fails_closed(self):
        report = self._verify(gh=good_gh(state="blocked"))
        self.assertFalse(report["ok"])
        self.assertEqual(nvc.CODE_CONTROL_CHANGED, report["code"])

    def test_work_control_revision_change_fails_closed(self):
        report = self._verify(gh=good_gh(revision=2),
                              ctx={"control_revision": 1})
        self.assertFalse(report["ok"])
        self.assertEqual(nvc.CODE_CONTROL_CHANGED, report["code"])

    def test_stale_dispatch_fails_closed(self):
        # live claim is a different generation
        report = self._verify(claims=lambda n: [
            claim(claim_id="CLAIM-OTHER", claimed_hours_ago=0, lease_hours=2)])
        self.assertFalse(report["ok"])
        self.assertEqual(nvc.CODE_DISPATCH_STALE, report["code"])

    def test_no_live_claim_fails_closed(self):
        report = self._verify(claims=lambda n: [])
        self.assertFalse(report["ok"])
        self.assertEqual(nvc.CODE_DISPATCH_STALE, report["code"])

    def test_foreign_claim_fails_closed(self):
        report = self._verify(claims=lambda n: [
            claim(agent="agent-B", claim_id="CLAIM-B", claimed_hours_ago=0,
                  lease_hours=2)])
        self.assertFalse(report["ok"])
        self.assertEqual(nvc.CODE_CLAIM_FOREIGN, report["code"])

    def test_expired_lease_fails_closed(self):
        report = self._verify(claims=lambda n: [
            claim(claimed_hours_ago=5, lease_hours=-1)])
        self.assertFalse(report["ok"])
        self.assertEqual(nvc.CODE_CLAIM_EXPIRED, report["code"])

    def test_dependency_drift_fails_closed(self):
        report = self._verify(deps=(True, False))
        self.assertFalse(report["ok"])
        self.assertEqual(nvc.CODE_DEPENDENCY_DRIFT, report["code"])

    def test_dependency_unreadable_fails_closed(self):
        report = self._verify(deps=(False, None))
        self.assertFalse(report["ok"])
        self.assertEqual(nvc.CODE_DEPENDENCY_DRIFT, report["code"])

    def test_duplicate_pr_fails_closed(self):
        two = [{"headRefName": "chore/2562", "number": 1},
               {"headRefName": "chore/2562", "number": 2}]
        report = self._verify(prs=two)
        self.assertFalse(report["ok"])
        self.assertEqual(nvc.CODE_PR_DUPLICATE, report["code"])

    def test_wrong_branch_fails_closed(self):
        # P0-G: branch identity is taken from the dispatch contract (context),
        # never local workspace git. The fails-closed path for a non-descendant
        # remote HEAD is CODE_ANCESTRY_BROKEN.
        with mock.patch.object(nv, "fetch_remote_main_sha",
                               return_value="c" * 40), \
                mock.patch.object(nv, "ancestry_status",
                                  return_value=(False, None)):
            with tempfile.TemporaryDirectory() as td:
                repo = Path(td)
                subprocess.run(["git", "init", "-q", "-b", "chore/2562",
                                str(repo)], check=True)
                (repo / "f.txt").write_text("seed\n", encoding="utf-8")
                subprocess.run(["git", "-C", str(repo), "add", "f.txt"], check=True)
                subprocess.run(
                    ["git", "-C", str(repo), "-c", "user.email=a@b",
                     "-c", "user.name=A", "commit", "-m", "seed"], check=True)
                seed = subprocess.run(["git", "-C", str(repo), "rev-parse", "HEAD"],
                                      capture_output=True,
                                      text=True).stdout.strip()
                report = nvc.verify_continuation(
                    {**CTX, "start_sha": seed}, workspace=repo, control_root=ROOT,
                    gh_json_fn=good_gh(),
                    claims_reader=(lambda n: [claim()]),
                    dependency_reader=(lambda control: (True, True)),
                    pr_lister=(lambda: []), now=NOW)
        self.assertFalse(report["ok"])
        self.assertEqual(nvc.CODE_ANCESTRY_BROKEN, report["code"])

    def test_broken_ancestry_fails_closed(self):
        with tempfile.TemporaryDirectory() as td:
            repo = Path(td)
            subprocess.run(["git", "init", "-q", "-b", "chore/2562", str(repo)],
                           check=True)
            (repo / "f.txt").write_text("seed\n", encoding="utf-8")
            subprocess.run(["git", "-C", str(repo), "add", "f.txt"], check=True)
            subprocess.run(
                ["git", "-C", str(repo), "-c", "user.email=a@b",
                 "-c", "user.name=A", "commit", "-m", "seed"], check=True)
            # unrelated start_sha -> ancestry broken
            report = nvc.verify_continuation(
                CTX, workspace=repo, control_root=ROOT,
                gh_json_fn=good_gh(),
                claims_reader=(lambda n: [claim()]),
                dependency_reader=(lambda control: (True, True)),
                pr_lister=(lambda: []), now=NOW)
        self.assertFalse(report["ok"])
        self.assertEqual(nvc.CODE_ANCESTRY_BROKEN, report["code"])

    def test_transport_outage_is_technical_not_owner_gate(self):
        def gh(cmd):
            raise OSError("gh: connection refused")
        report = self._verify(gh=gh)
        self.assertFalse(report["ok"])
        self.assertEqual(tt.TRANSPORT_BLOCK_CODE, report["code"])
        self.assertEqual(tt.OWNER_GATE_UNKNOWN, report["owner_gate_fact_state"])


class ContinuationClosureTest(unittest.TestCase):
    """packet proofs 2 + 4."""

    def test_continuation_without_delta_fails_mechanically(self):
        with tempfile.TemporaryDirectory() as td:
            repo = Path(td)
            subprocess.run(["git", "init", "-q", "-b", "chore/2562", str(repo)],
                           check=True)
            (repo / "f.txt").write_text("seed\n", encoding="utf-8")
            subprocess.run(["git", "-C", str(repo), "add", "f.txt"], check=True)
            subprocess.run(
                ["git", "-C", str(repo), "-c", "user.email=a@b",
                 "-c", "user.name=A", "commit", "-m", "seed"], check=True)
            seed = subprocess.run(["git", "-C", str(repo), "rev-parse", "HEAD"],
                                  capture_output=True,
                                  text=True).stdout.strip()
            with mock.patch.object(engine.twg, "safety_gate",
                                   return_value={"ok": True, "violations": []}), \
                 mock.patch.object(engine.nvr, "publish_waiting_review") as pub:
                report = engine.run_execution_closure(
                    issue=2562, dispatch_id="DISP-9", work_goal_id="WG-9",
                    package_id="PKG-9", route="docs.formal", branch="chore/2562",
                    workspace=str(repo), start_sha=seed, agent_id="agent-A",
                    continuation=True)
            self.assertEqual(engine.CODE_EXECUTION_EMPTY, report["code"])
            self.assertTrue(report["blocked"])
            # mechanical failure only: no Human Owner Gate synthesized
            self.assertFalse(report["needs_decision"])
            self.assertNotIn("owner_gate_fact_state", report)
            pub.assert_not_called()

    def test_continuation_after_delta_reaches_waiting_review(self):
        with tempfile.TemporaryDirectory() as td:
            repo = Path(td)
            subprocess.run(["git", "init", "-q", "-b", "chore/2562", str(repo)],
                           check=True)
            (repo / "f.txt").write_text("seed\n", encoding="utf-8")
            subprocess.run(["git", "-C", str(repo), "add", "f.txt"], check=True)
            subprocess.run(
                ["git", "-C", str(repo), "-c", "user.email=a@b",
                 "-c", "user.name=A", "commit", "-m", "seed"], check=True)
            seed = subprocess.run(["git", "-C", str(repo), "rev-parse", "HEAD"],
                                  capture_output=True,
                                  text=True).stdout.strip()
            # synthetic implementation delta (the coding Agent's work)
            (repo / "tools").mkdir()
            (repo / "tools" / "deliverable.txt").write_text("delta\n",
                                                            encoding="utf-8")
            published = {}
            pushes = []

            def fake_gh(args):
                if args[:2] == ["pr", "list"]:
                    return 0, "[]"
                if args[:2] == ["pr", "create"]:
                    return 0, "https://github.com/skawu/huayan/pull/77"
                raise AssertionError(args[:2])

            with mock.patch.object(engine.twg, "safety_gate",
                                   return_value={"ok": True, "violations": []}), \
                 mock.patch.object(engine.vr, "run_check",
                                   side_effect=always_pass_runner), \
                 mock.patch.object(engine.nvr, "publish_waiting_review",
                                   side_effect=lambda **k:
                                   published.update(k) or
                                   {"ok": True, "idempotent": False,
                                    "result": {"status": "waiting-review"}}):
                report = engine.run_execution_closure(
                    issue=2562, dispatch_id="DISP-9", work_goal_id="WG-9",
                    package_id="PKG-9", route="docs.formal", branch="chore/2562",
                    workspace=str(repo), start_sha=seed, agent_id="agent-A",
                    continuation=True,
                    push_fn=lambda ws, br: pushes.append(br) or (0, ""),
                    gh_fn=fake_gh)
            self.assertEqual(engine.CODE_WAITING_REVIEW, report["code"])
            self.assertFalse(report["blocked"])
            self.assertEqual(77, report["active_pr"])
            self.assertEqual(["chore/2562"], pushes)
            self.assertEqual(2562, published["issue"])
            log = subprocess.run(["git", "-C", str(repo), "log", "--oneline"],
                                 capture_output=True, text=True).stdout
            self.assertIn("mechanical execution closure", log)

    def test_full_continuation_entry_verifies_then_closes(self):
        """run_continuation: verify (fake live facts) -> engine -> Result."""
        with tempfile.TemporaryDirectory() as td:
            repo = Path(td)
            subprocess.run(["git", "init", "-q", "-b", "chore/2562", str(repo)],
                           check=True)
            (repo / "f.txt").write_text("seed\n", encoding="utf-8")
            subprocess.run(["git", "-C", str(repo), "add", "f.txt"], check=True)
            subprocess.run(
                ["git", "-C", str(repo), "-c", "user.email=a@b",
                 "-c", "user.name=A", "commit", "-m", "seed"], check=True)
            seed = subprocess.run(["git", "-C", str(repo), "rev-parse", "HEAD"],
                                  capture_output=True,
                                  text=True).stdout.strip()
            (repo / "tools").mkdir()
            (repo / "tools" / "deliverable.txt").write_text("delta\n",
                                                            encoding="utf-8")

            with mock.patch.object(engine.twg, "safety_gate",
                                   return_value={"ok": True, "violations": []}), \
                 mock.patch.object(engine.vr, "run_check",
                                   side_effect=always_pass_runner), \
                 mock.patch.object(engine.nvr, "publish_waiting_review",
                                   return_value={"ok": True,
                                                 "idempotent": False,
                                                 "result": {"status":
                                                            "waiting-review"}}), \
                 mock.patch.object(nvc, "verify_continuation",
                                   return_value={
                                       "ok": True, "blocked": False,
                                       "code": "CONTINUATION-VERIFIED",
                                       "reason": "verified", "authority": False}):
                report = nvc.run_continuation(
                    issue=2562, dispatch_id="DISP-9", work_goal_id="WG-9",
                    package_id="PKG-9", claim_id="CLAIM-9",
                    branch="chore/2562", workspace=str(repo), start_sha=seed,
                    agent_id="agent-A", validation_profile="docs",
                    control_root=str(ROOT),
                    push_fn=lambda ws, br: (0, ""),
                    gh_fn=lambda args: (0, "[]") if args[:2] == ["pr", "list"]
                    else (0, "https://github.com/skawu/huayan/pull/77"))
            self.assertEqual(engine.CODE_WAITING_REVIEW, report["code"])


class ZeroV1FallbackTest(unittest.TestCase):
    """packet proof 5: the ordinary generic path still has zero v1 fallback."""

    def test_production_entries_have_no_v1_marker(self):
        for name in ("native_v2_execute.py", "native_v2_continuation.py"):
            text = (ROOT / name).read_text(encoding="utf-8")
            self.assertNotIn("huayan-execution:v1", text, name)
            self.assertNotIn("NATIVE-V2-HANDOFF", text, name)
            self.assertNotIn("EXECUTE-IMPLEMENTATION-PENDING", text, name)
        bootstrap = (ROOT / "bootstrap_remote_main.py").read_text(
            encoding="utf-8")
        self.assertNotIn("NATIVE-V2-HANDOFF", bootstrap)
        self.assertNotIn("EXECUTE-IMPLEMENTATION-PENDING", bootstrap)
        # the v1 migration removal invariant: no v1 adapter import/call
        self.assertNotIn("native_v1", bootstrap)


if __name__ == "__main__":
    unittest.main()
