"""#2688 R3 acceptance regressions for the ONE canonical Local Execution Adapter.

Deterministic, no network, no real GitHub and no Queue/Claim/Result machinery:
every test either exercises the adapter's pure decision layer or patches the
explicit seams (git plumbing, control-plane snapshot, observable runner).
"""
from __future__ import annotations

import io
import json
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from contextlib import redirect_stdout
from pathlib import Path
from unittest import mock

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import bootstrap_remote_main as brm  # noqa: E402
import local_execution_adapter as lea  # noqa: E402
import local_execution_bootstrap as bootstrap  # noqa: E402
import self_discovery  # noqa: E402
from agent_governance import observable_process as obs  # noqa: E402

HEAD = "a" * 40
PLANE = "b" * 40
WRITER_ID = "writer-1"
WORKSPACE_ID = "workspace-1"
LEASE_ID = "c" * 32
os.environ[lea.WRITER_ID_ENV_VAR] = WRITER_ID
os.environ[lea.WORKSPACE_ID_ENV_VAR] = WORKSPACE_ID
os.environ[lea.LEASE_ID_ENV_VAR] = LEASE_ID


def packet(**over) -> dict:
    base = {
        "schema": lea.PACKET_SCHEMA,
        "packet_id": "R3-OWNER-LOCAL-ADAPTER-TEST",
        "issue": 2688,
        "branch": "governance/test-branch",
        "expected_remote_head": HEAD,
        "accepted_control_plane_commit": PLANE,
        "writer_id": WRITER_ID,
        "workspace_id": WORKSPACE_ID,
        "lease_id": LEASE_ID,
        "temporary_helper_budget": 0,
        "allow_commit": True,
        "allow_push": True,
        "stop_after_push": True,
    }
    base.update(over)
    return base


def body_for(pkt: dict | None = None, *, markers: int = 1,
             blocks: int = 1) -> str:
    text = "# Canonical carrier\n\nRefs #2688.\n"
    for _ in range(markers):
        text += f"\n{lea.PACKET_MARKER}\n"
        for _ in range(blocks):
            text += "```json\n" + json.dumps(pkt or packet()) + "\n```\n"
    return text


class TrustBoundaryGuardTest(unittest.TestCase):
    """#2928 generation-2: legal start state + pre-materialization guard."""

    MAIN = "9" * 40
    OTHER = "8" * 40
    src_pkt_extra = {}

    def setUp(self):
        self._tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self._tmp.cleanup)
        self.repo = Path(self._tmp.name)
        self.packet_file = self.repo / "packet.md"

    def source(self, **over):
        base = dict(pr=2934, repository="skawu/huayan",
                    branch="feature/2928-generic-assignment-entry",
                    expected_remote_head=HEAD)
        base.update(over)
        return packet(**base)

    def non_source(self, **over):
        base = dict(carrier_kind="NON_SOURCE_VALIDATION", truth_ref="develop",
                    truth_head=HEAD, allow_commit=False, allow_push=False,
                    issue=2928, repository="skawu/huayan")
        base.update(over)
        pkt = packet(**base)
        pkt.pop("branch", None)
        pkt.pop("expected_remote_head", None)
        return pkt

    def start_state(self, pkt, *, head, branch, tracked_main=None):
        with mock.patch.object(lea, "workspace_is_clean_idle",
                               return_value=(True, "clean idle")), \
                mock.patch.object(lea, "current_head", return_value=head), \
                mock.patch.object(lea, "current_branch", return_value=branch), \
                mock.patch.object(lea, "local_ref_head",
                                  return_value=tracked_main):
            return lea.workspace_start_state(pkt, repo=self.repo)

    # --- §5 legal start states ------------------------------------------------
    def test_idle_main_at_origin_main_is_the_legal_baseline(self):
        ok, _, kind = self.start_state(self.source(), head=self.MAIN,
                                       branch="main", tracked_main=self.MAIN)
        self.assertTrue(ok)
        self.assertEqual("idle_main", kind)

    def test_attached_main_off_origin_main_is_refused(self):
        ok, why, _ = self.start_state(self.source(), head=self.OTHER,
                                      branch="main", tracked_main=self.MAIN)
        self.assertFalse(ok)
        self.assertIn("origin/main", why)

    def test_arbitrary_clean_branch_is_refused(self):
        for branch, head in (("recovery/legacy-2024", self.MAIN),
                             ("feature/2926-non-source-local-assignment", self.MAIN),
                             (None, self.OTHER)):
            with self.subTest(branch=branch):
                ok, _, _ = self.start_state(self.source(), head=head,
                                            branch=branch, tracked_main=self.MAIN)
                self.assertFalse(ok)

    def test_exact_assigned_states_are_legal(self):
        ok, _, kind = self.start_state(self.source(), head=HEAD,
                                       branch="feature/2928-generic-assignment-entry")
        self.assertTrue(ok)
        self.assertEqual("assigned_exact", kind)
        ok, _, kind = self.start_state(self.non_source(), head=HEAD, branch=None)
        self.assertTrue(ok)
        self.assertEqual("assigned_exact", kind)

    # --- §4 pre-materialization guard ----------------------------------------
    def drive(self, pkt, *, stale=False, origin="skawu/huayan",
              start=(True, "idle main", "idle_main"), run=None):
        self.packet_file.write_text(body_for(pkt), encoding="utf-8")
        snapshot = dict(snapshot_for())
        snapshot["packet_control_plane_stale"] = stale
        materialize = mock.Mock(return_value={"transition": "t", "materialized": True,
                                              "carrier_kind": "SOURCE",
                                              "target": HEAD, "branch": "b"})
        argv = ["--repo", str(self.repo), "--packet-file", str(self.packet_file),
                "--stage", "entry", "--materialize-exact-checkout"]
        if run:
            argv += ["--run", *run]
        with mock.patch.object(
                lea, "origin_url",
                return_value=f"https://github.com/{origin}.git"), \
                mock.patch.object(lea, "_control_plane_snapshot",
                                  return_value=snapshot), \
                mock.patch.object(lea, "workspace_start_state", return_value=start), \
                mock.patch.object(lea, "materialize_exact_checkout", materialize), \
                mock.patch.object(lea, "_fetch_exact_ref",
                                  side_effect=AssertionError("fetch attempted")), \
                mock.patch.object(lea, "git_dir", return_value=self.repo):
            buffer = io.StringIO()
            with redirect_stdout(buffer):
                rc = lea.main(argv)
        return rc, evidence_from(buffer.getvalue()), materialize

    def test_stale_control_plane_blocks_before_any_materialization(self):
        rc, payload, materialize = self.drive(self.source(), stale=True)
        self.assertEqual(lea.EXIT_CONTROL_PLANE_STALE, rc)
        self.assertEqual(lea.CONTROL_PLANE_STALE, payload["code"])
        materialize.assert_not_called()

    def test_wrong_repository_blocks_before_any_materialization(self):
        rc, payload, materialize = self.drive(self.source(), origin="someone/else")
        self.assertEqual(lea.EXIT_MISMATCH, rc)
        self.assertEqual(lea.PACKET_REPO_MISMATCH, payload["code"])
        materialize.assert_not_called()

    def test_illegal_start_state_blocks_before_any_materialization(self):
        rc, payload, materialize = self.drive(
            self.source(), start=(False, "clean branch neither idle nor exact", ""))
        self.assertEqual(lea.EXIT_MATERIALIZATION_REFUSED, rc)
        self.assertEqual(lea.MATERIALIZATION_REFUSED, payload["code"])
        materialize.assert_not_called()

    def test_pre_guard_records_the_legal_start_state(self):
        rc, payload, materialize = self.drive(self.source())
        self.assertEqual("idle_main", payload["pre_materialization"]["start_state"])
        materialize.assert_called_once()


class GenericEntryMaterializationTest(unittest.TestCase):
    """#2928: the generic entry materializes the EXACT packet checkout."""

    HEAD_A = "a" * 40
    TRUTH = "d" * 40
    BRANCH = "feature/2928-generic-assignment-entry"

    def setUp(self):
        self._tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self._tmp.cleanup)
        self.repo = Path(self._tmp.name)

    def source(self, **over):
        base = dict(pr=2934, branch=self.BRANCH,
                    expected_remote_head=self.HEAD_A)
        base.update(over)
        return packet(**base)

    def non_source(self, **over):
        base = dict(carrier_kind="NON_SOURCE_VALIDATION", truth_ref="develop",
                    truth_head=self.TRUTH, allow_commit=False, allow_push=False,
                    issue=2928)
        base.update(over)
        pkt = packet(**base)
        pkt.pop("branch", None)
        pkt.pop("expected_remote_head", None)
        return pkt

    def _ok(self):
        return type("P", (), {"returncode": 0})()

    def materialize(self, pkt, *, clean=True, fence=None, head=None,
                    branch=None, remote=None, local=None, switch_ok=True,
                    after_head=None, after_branch=None):
        """Drive the real materializer with a stateful fake checkout."""
        fetch_calls, switch_calls = [], []
        state = {"head": head, "branch": branch}

        def fake_fetch(repo, ref):
            fetch_calls.append(ref)
            return self._ok()

        def fake_switch(repo, *args):
            switch_calls.append(tuple(args))
            if switch_ok:
                # the checkout succeeds: the fake checkout lands on the exact
                # target state the materializer then re-verifies
                state["head"] = after_head
                state["branch"] = after_branch
            return self._ok() if switch_ok else type("P", (), {"returncode": 1})()

        with mock.patch.object(
                lea, "workspace_start_state",
                return_value=(clean, "clean idle" if clean else "dirty",
                              "idle_main" if clean else "")), \
                mock.patch.object(lea, "read_fence", return_value=fence), \
                mock.patch.object(lea, "current_head",
                                  side_effect=lambda repo: state["head"]), \
                mock.patch.object(lea, "current_branch",
                                  side_effect=lambda repo: state["branch"]), \
                mock.patch.object(lea, "remote_branch_head", return_value=remote), \
                mock.patch.object(lea, "local_ref_head", return_value=local), \
                mock.patch.object(lea, "_git_text",
                                  return_value=local if local else None):
            transition = lea.materialize_exact_checkout(
                pkt, repo=self.repo, fetcher=fake_fetch, switcher=fake_switch)
        return transition, fetch_calls, switch_calls

    # --- SOURCE ---------------------------------------------------------------
    def test_source_entry_attaches_the_exact_existing_carrier(self):
        transition, fetch_calls, switch_calls = self.materialize(
            self.source(), head=None, branch=None, remote=self.HEAD_A,
            local=None, after_head=self.HEAD_A, after_branch=self.BRANCH)
        self.assertEqual([self.BRANCH], fetch_calls)
        self.assertEqual([("checkout", "-b", self.BRANCH, "--track",
                           f"origin/{self.BRANCH}")], switch_calls)
        self.assertEqual(self.HEAD_A, transition["target"])
        self.assertTrue(transition["materialized"])

    def test_source_entry_reuses_an_existing_local_branch_at_the_exact_head(self):
        transition, _, switch_calls = self.materialize(
            self.source(), remote=self.HEAD_A, local=self.HEAD_A,
            after_head=self.HEAD_A, after_branch=self.BRANCH)
        self.assertEqual([("checkout", self.BRANCH)], switch_calls)

    def test_source_entry_never_rewrites_a_diverged_local_branch(self):
        with self.assertRaises(lea.AdapterStop) as ctx:
            self.materialize(self.source(), remote=self.HEAD_A,
                             local="e" * 40)
        self.assertEqual(lea.MATERIALIZATION_REFUSED, ctx.exception.code)

    def test_source_entry_rejects_a_wrong_remote_head(self):
        with self.assertRaises(lea.AdapterStop) as ctx:
            self.materialize(self.source(), remote="f" * 40)
        self.assertEqual(lea.MATERIALIZATION_REFUSED, ctx.exception.code)

    # --- NON_SOURCE -----------------------------------------------------------
    def test_non_source_entry_places_the_checkout_on_the_exact_truth(self):
        transition, fetch_calls, switch_calls = self.materialize(
            self.non_source(), head=None, local=self.TRUTH,
            after_head=self.TRUTH, after_branch=None)
        self.assertEqual(["develop"], fetch_calls)
        self.assertEqual([("checkout", "--detach", self.TRUTH)], switch_calls)
        self.assertEqual(self.TRUTH, transition["target"])

    def test_non_source_entry_is_a_noop_when_already_exact(self):
        transition, _, switch_calls = self.materialize(
            self.non_source(), head=self.TRUTH, local=self.TRUTH)
        self.assertEqual([], switch_calls)
        self.assertFalse(transition["materialized"])

    def test_non_source_entry_rejects_an_arbitrary_or_stale_truth(self):
        with self.assertRaises(lea.AdapterStop) as ctx:
            self.materialize(self.non_source(truth_ref="feature/2928-x"),
                             local=self.TRUTH)
        self.assertEqual(lea.MATERIALIZATION_REFUSED, ctx.exception.code)
        with self.assertRaises(lea.AdapterStop) as stale:
            self.materialize(self.non_source(), local="1" * 40)
        self.assertEqual(lea.MATERIALIZATION_REFUSED, stale.exception.code)

    # --- idle-state preconditions --------------------------------------------
    def test_dirty_workspace_blocks_materialization(self):
        with self.assertRaises(lea.AdapterStop) as ctx:
            self.materialize(self.source(), clean=False)
        self.assertEqual(lea.MATERIALIZATION_REFUSED, ctx.exception.code)

    def test_foreign_writer_fence_blocks_materialization(self):
        with self.assertRaises(lea.AdapterStop) as ctx:
            self.materialize(self.source(), fence={"token": "x" * 32})
        self.assertEqual(lea.MATERIALIZATION_REFUSED, ctx.exception.code)

    def test_git_operation_state_is_detected(self):
        base = Path(self._tmp.name) / "gitdir"
        (base / "rebase-merge").mkdir(parents=True)
        with mock.patch.object(lea, "git_dir", return_value=base), \
                mock.patch.object(lea, "_git_text", return_value=None):
            ok, why = lea.workspace_is_clean_idle(self.repo)
        self.assertFalse(ok)
        self.assertIn("in-progress Git operation", why)

    # --- §9 read-only maintained validator classification ---------------------
    def test_packet_authorized_checker_is_a_read_only_validator(self):
        pkt = self.non_source()
        pkt["allowed_maintained_tools"] = [
            "tools/ai-governance/check_git_delivery_boundaries.py"]
        with mock.patch.object(lea, "tracked_file", return_value=True):
            command_class, reason = lea.classify_command(
                ["python", "tools/ai-governance/check_git_delivery_boundaries.py"],
                pkt, repo=ROOT)
        self.assertEqual(lea.CLASS_BUILD_TEST, command_class)
        self.assertIn("read-only governance validator", reason)

    def test_arbitrary_tracked_python_stays_edit_denied(self):
        pkt = self.non_source()
        pkt["allowed_maintained_tools"] = [
            "tools/ai-governance/check_git_delivery_boundaries.py"]
        for script in ("tools/ai-governance/run_something.py",
                       "scripts/build_everything.py",
                       "tools/ai-governance/check_not_authorized.py"):
            with self.subTest(script=script):
                with mock.patch.object(lea, "tracked_file", return_value=True):
                    command_class, reason = lea.classify_command(
                        ["python", script], pkt, repo=ROOT)
                self.assertEqual("FORBIDDEN_MUTATION", command_class)

    def test_packet_authorized_but_noncanonical_checker_stays_denied(self):
        # #2928 §7 gen2: naming like ``check_*.py`` never infers read-only
        # safety; a packet-listed but noncanonical ``check_mutating.py`` stays
        # EDIT/default-denied.
        pkt = self.non_source()
        pkt["allowed_maintained_tools"] = [
            "tools/ai-governance/check_mutating.py"]
        with mock.patch.object(lea, "tracked_file", return_value=True):
            command_class, _ = lea.classify_command(
                ["python", "tools/ai-governance/check_mutating.py"], pkt,
                repo=ROOT)
        self.assertEqual("FORBIDDEN_MUTATION", command_class)

    def test_canonical_checker_without_packet_authorization_is_denied(self):
        pkt = self.non_source()
        pkt["allowed_maintained_tools"] = [
            "tools/ai-governance/check_text_encoding.py"]
        with mock.patch.object(lea, "tracked_file", return_value=True):
            command_class, _ = lea.classify_command(
                ["python", "tools/ai-governance/check_agent_root_contract.py"],
                pkt, repo=ROOT)
        self.assertEqual("FORBIDDEN_MUTATION", command_class)

    def test_real_checker_execution_leaves_tree_index_and_head_unchanged(self):
        # §9: prove that actually running a packet-authorized read-only checker
        # through the adapter's observable runner changes no tracked state.
        before = subprocess.run(["git", "-C", str(ROOT), "status",
                                 "--porcelain=v1", "-uall"],
                                capture_output=True, text=True).stdout
        head_before = subprocess.run(["git", "-C", str(ROOT), "rev-parse", "HEAD"],
                                     capture_output=True, text=True).stdout.strip()
        result = lea.execute_command(
            ["python", "-B", "check_text_encoding.py"],
            lea.CLASS_BUILD_TEST, repo=ROOT, deadline=120)
        after = subprocess.run(["git", "-C", str(ROOT), "status",
                                "--porcelain=v1", "-uall"],
                               capture_output=True, text=True).stdout
        head_after = subprocess.run(["git", "-C", str(ROOT), "rev-parse", "HEAD"],
                                    capture_output=True, text=True).stdout.strip()
        self.assertEqual(0, result.rc)
        self.assertEqual(before, after)
        self.assertEqual(head_before, head_after)


class NonSourceRuntimeBindingTest(unittest.TestCase):
    """#2926 generation-2: NON_SOURCE runtime binding through the real entry.

    The correction under test is the ACTUAL Adapter control flow (entry guard,
    branch-movement classification, command classification and evidence
    projection) - not only ``validate_packet_shape()``.
    """

    TRUTH = "d" * 40
    _UNSET = object()

    def setUp(self):
        self._tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self._tmp.cleanup)
        self.repo = Path(self._tmp.name)
        self.packet_file = self.repo / "non-source-packet.md"
        self.packet_file.write_text(body_for(self.non_source()), encoding="utf-8")

    def non_source(self, **over) -> dict:
        base = dict(carrier_kind="NON_SOURCE_VALIDATION", truth_ref="develop",
                    truth_head=self.TRUTH, allow_commit=False, allow_push=False,
                    stop_after_push=False, issue=2926)
        base.update(over)
        pkt = packet(**base)
        # NON_SOURCE binds an exact truth ref/head, never SOURCE branch facts.
        pkt.pop("branch", None)
        pkt.pop("expected_remote_head", None)
        return pkt

    def drive(self, *, head=_UNSET, remote=_UNSET, local=_UNSET, run=None,
              stage="entry", pkt=None, snapshot=None, execute=None):
        if pkt is not None:
            self.packet_file.write_text(body_for(pkt), encoding="utf-8")
        runner = execute if execute is not None else mock.Mock(
            side_effect=AssertionError("child executed"))
        unset = self._UNSET
        head_value = self.TRUTH if head is unset else head
        remote_value = self.TRUTH if remote is unset else remote
        local_value = self.TRUTH if local is unset else local
        argv = ["--repo", str(self.repo), "--packet-file", str(self.packet_file),
                "--stage", stage]
        if run:
            argv += ["--run", *run]
        with mock.patch.object(lea, "current_head",
                               return_value=head_value), \
                mock.patch.object(lea, "current_branch", return_value=None), \
                mock.patch.object(lea, "remote_branch_head",
                                  return_value=remote_value), \
                mock.patch.object(lea, "local_ref_head",
                                  return_value=local_value), \
                mock.patch.object(lea, "_control_plane_snapshot",
                                  return_value=(snapshot if snapshot is not None
                                                else snapshot_for())), \
                mock.patch.object(lea, "git_dir", return_value=self.repo), \
                mock.patch.object(lea.obs, "run_observable", runner):
            buffer = io.StringIO()
            with redirect_stdout(buffer):
                rc = lea.main(argv)
        return rc, evidence_from(buffer.getvalue()), runner

    # --- positive: exact truth binding reaches an allowed child ---------------
    def test_exact_truth_binding_reaches_an_allowed_child(self):
        def fake_run(argv, **kwargs):
            return obs.ObservableResult(
                rc=0, classification=obs.CLASSIFICATION_PASS, stdout="",
                stderr="", output_tail="", elapsed=0.01, timed_out=False,
                heartbeat_count=1)

        rc, payload, _ = self.drive(run=["python", "-m", "pytest", "-q"],
                                    stage="pre-write", execute=fake_run)
        self.assertEqual(0, rc)
        self.assertEqual("PACKET-OK", payload["code"])
        self.assertEqual("NON_SOURCE_VALIDATION", payload["carrier_kind"])
        self.assertEqual("truth_bound", payload["packet_state"])
        self.assertEqual("develop", payload["packet_truth_ref"])
        self.assertEqual(self.TRUTH, payload["packet_truth_head"])
        # kind-aware projection: no SOURCE-only field is indexed or invented
        self.assertIsNone(payload["packet_branch"])
        self.assertIsNone(payload["expected_remote_head"])
        self.assertFalse(payload["mutation_authority"])
        self.assertEqual("BUILD_TEST", payload["command"]["class"])

    def test_non_source_entry_never_enters_source_branch_movement(self):
        rc, payload, _ = self.drive()
        self.assertEqual(0, rc)
        self.assertEqual("truth_bound", payload["packet_state"])

    # --- negatives -----------------------------------------------------------
    def test_wrong_local_checkout_truth_fails_closed(self):
        rc, payload, runner = self.drive(head="e" * 40)
        self.assertEqual(lea.EXIT_NON_SOURCE_TRUTH_MISMATCH, rc)
        self.assertEqual(lea.NON_SOURCE_TRUTH_MISMATCH, payload["code"])
        runner.assert_not_called()

    def test_stale_local_truth_ref_fails_closed(self):
        rc, payload, runner = self.drive(local="f" * 40)
        self.assertEqual(lea.EXIT_NON_SOURCE_TRUTH_MISMATCH, rc)
        self.assertEqual(lea.NON_SOURCE_TRUTH_MISMATCH, payload["code"])
        runner.assert_not_called()

    def test_wrong_remote_truth_fails_closed(self):
        rc, payload, runner = self.drive(remote="1" * 40)
        self.assertEqual(lea.EXIT_NON_SOURCE_TRUTH_MISMATCH, rc)
        self.assertEqual(lea.NON_SOURCE_TRUTH_MISMATCH, payload["code"])
        runner.assert_not_called()

    def test_unreadable_truth_fails_closed(self):
        for remote, local in ((None, self.TRUTH), (self.TRUTH, None)):
            with self.subTest(remote=remote, local=local):
                rc, payload, runner = self.drive(remote=remote, local=local)
                self.assertEqual(lea.EXIT_NON_SOURCE_TRUTH_MISMATCH, rc)
                self.assertEqual(lea.NON_SOURCE_TRUTH_MISMATCH, payload["code"])
                runner.assert_not_called()

    def test_source_field_injection_fails_closed_at_entry(self):
        pkt = self.non_source()
        pkt["branch"] = "feature/2926-non-source-local-assignment"
        pkt["expected_remote_head"] = self.TRUTH
        rc, payload, runner = self.drive(pkt=pkt)
        self.assertEqual(lea.EXIT_NON_SOURCE_MUTATION_FORBIDDEN, rc)
        self.assertEqual(lea.NON_SOURCE_MUTATION_FORBIDDEN, payload["code"])
        runner.assert_not_called()

    def test_mutation_class_is_refused_under_any_stage_and_fence(self):
        for stage in ("entry", "pre-write", "pre-push"):
            for command_class in (lea.CLASS_EDIT, lea.CLASS_VCS_WRITE):
                with self.subTest(stage=stage, cls=command_class):
                    with self.assertRaises(lea.AdapterStop) as ctx:
                        lea._require_mutation_binding(
                            command_class, stage, "c" * 32, self.repo,
                            self.non_source())
                    self.assertEqual(lea.NON_SOURCE_MUTATION_FORBIDDEN,
                                     ctx.exception.code)

    def test_non_source_commit_child_never_executes(self):
        rc, payload, runner = self.drive(run=["git", "commit", "-m", "x"],
                                         stage="pre-write")
        runner.assert_not_called()
        self.assertNotEqual(0, rc)
        self.assertIn(payload["code"], (lea.COMMAND_DENIED,
                                        lea.NON_SOURCE_MUTATION_FORBIDDEN))

    def test_source_packet_runtime_binding_is_unchanged(self):
        rc, payload, _ = self.drive(pkt=packet(pr=2927), head=HEAD, remote=HEAD)
        self.assertEqual(0, rc)
        self.assertEqual("SOURCE", payload["carrier_kind"])
        self.assertEqual(HEAD, payload["expected_remote_head"])
        self.assertEqual("governance/test-branch", payload["packet_branch"])


class NonSourceCarrierGuardTest(unittest.TestCase):
    """#2926 §8.2: NON_SOURCE_VALIDATION carries zero source/ref mutation."""
    def non_source(self, **over) -> dict:
        base = dict(carrier_kind="NON_SOURCE_VALIDATION", truth_ref="develop",
                    truth_head=HEAD, allow_commit=False, allow_push=False,
                    stop_after_push=False)
        base.update(over)
        pkt = packet(**base)
        # A non-source assignment binds an exact truth ref/head, never a source
        # branch/head.
        pkt.pop("branch", None)
        pkt.pop("expected_remote_head", None)
        return pkt

    def test_non_source_shape_is_valid_without_source_facts(self):
        shaped = lea.validate_packet_shape(self.non_source())
        self.assertEqual("NON_SOURCE_VALIDATION", shaped["carrier_kind"])
        self.assertEqual("develop", shaped["truth_ref"])
        self.assertEqual(HEAD, shaped["truth_head"])
        self.assertIs(False, shaped["allow_commit"])
        self.assertIs(False, shaped["allow_push"])
        self.assertNotIn("branch", shaped)
        self.assertNotIn("expected_remote_head", shaped)

    def test_non_source_cannot_claim_commit_or_push(self):
        for over in ({"allow_commit": True}, {"allow_push": True}):
            with self.subTest(over=over):
                with self.assertRaises(lea.AdapterStop) as ctx:
                    lea.validate_packet_shape(self.non_source(**over))
                self.assertEqual(lea.NON_SOURCE_MUTATION_FORBIDDEN,
                                 ctx.exception.code)

    def test_non_source_cannot_bind_a_source_branch(self):
        pkt = self.non_source()
        pkt["branch"] = "feature/2926-non-source-local-assignment"
        pkt["expected_remote_head"] = HEAD
        with self.assertRaises(lea.AdapterStop) as ctx:
            lea.validate_packet_shape(pkt)
        self.assertEqual(lea.NON_SOURCE_MUTATION_FORBIDDEN, ctx.exception.code)

    def test_non_source_requires_exact_truth_binding(self):
        for over in ({"truth_ref": "feature/2926-x"}, {"truth_head": "not-a-sha"}):
            with self.subTest(over=over):
                with self.assertRaises(lea.AdapterStop) as ctx:
                    lea.validate_packet_shape(self.non_source(**over))
                self.assertEqual(lea.PACKET_INVALID, ctx.exception.code)

    def test_unknown_carrier_kind_is_invalid(self):
        with self.assertRaises(lea.AdapterStop) as ctx:
            lea.validate_packet_shape(self.non_source(carrier_kind="SOMETHING_ELSE"))
        self.assertEqual(lea.PACKET_INVALID, ctx.exception.code)

    def test_source_packet_shape_stays_unchanged(self):
        shaped = lea.validate_packet_shape(packet())
        self.assertEqual("SOURCE", shaped["carrier_kind"])
        self.assertEqual(HEAD, shaped["expected_remote_head"])


def snapshot_for(*, packet_stale=False, worktree_stale=True) -> dict:
    return {
        "accepted_commit": PLANE,
        "accepted_fingerprint": "f" * 64,
        "packet_control_plane_stale": packet_stale,
        "worktree_control_plane_stale": worktree_stale,
    }


def evidence_from(text: str) -> dict:
    for line in text.splitlines():
        line = line.strip()
        if line.startswith("{") and line.endswith("}"):
            return json.loads(line)
    raise AssertionError(f"no evidence line in output:\n{text}")


class AdapterHygieneTest(unittest.TestCase):
    """D1/D5/D6: fail closed, zero child, observable runner only."""

    def run_adapter(self, argv, **patches):
        buffer = io.StringIO()
        with mock.patch.object(lea.obs, "run_observable",
                               side_effect=AssertionError("child executed")) \
                as runner, redirect_stdout(buffer):
            rc = lea.main(argv)
        return rc, evidence_from(buffer.getvalue()), runner

    def setUp(self):
        self._tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self._tmp.cleanup)
        self.repo = Path(self._tmp.name)
        self.packet_file = self.repo / "packet.md"
        self.packet_file.write_text(body_for(), encoding="utf-8")
        os.environ.pop(lea.PACKET_ENV_VAR, None)
        self.addCleanup(
            os.environ.pop, lea.PACKET_ENV_VAR, None)

    def test_no_packet_source_without_identity_fails_closed_with_zero_mutation(self):
        # #2770 packet-003 zero-authority fast-fail, reclassified by packet-007:
        # this fixture is not even a git checkout, so the local identity cannot be
        # bound and the adapter reports the distinct invalid-identity outcome
        # instead of claiming "no packet".
        saved = {var: os.environ.pop(var, None) for var in (
            lea.WRITER_ID_ENV_VAR, lea.WORKSPACE_ID_ENV_VAR, lea.LEASE_ID_ENV_VAR)}
        self.addCleanup(
            lambda: [os.environ.__setitem__(k, v) for k, v in saved.items() if v])
        with mock.patch.object(lea.obs, "run_observable",
                               side_effect=AssertionError("child executed")) \
                as runner, redirect_stdout(io.StringIO()) as buffer:
            rc = lea.main(["--repo", str(self.repo)])
        self.assertEqual(lea.EXIT_EXECUTOR_IDENTITY_INVALID, rc)
        payload = evidence_from(buffer.getvalue())
        self.assertEqual(lea.EXECUTOR_IDENTITY_INVALID, payload["code"])
        self.assertFalse(payload["mutation_authority"])
        self.assertFalse(payload["lifecycle_authority"])
        runner.assert_not_called()
        self.assertEqual([], list(self.repo.glob("**/huayan-local-execution-fence*")))

    def test_bound_identity_with_unreadable_assignment_is_not_an_empty_pool(self):
        with mock.patch.object(lea.obs, "run_observable",
                               side_effect=AssertionError("child executed")) \
                as runner, redirect_stdout(io.StringIO()) as buffer:
            rc = lea.main(["--repo", str(self.repo)])
        self.assertEqual(lea.EXIT_ASSIGNMENT_READBACK_UNAVAILABLE, rc)
        payload = evidence_from(buffer.getvalue())
        self.assertEqual("ASSIGNMENT_READBACK_UNAVAILABLE", payload["code"])
        self.assertFalse(payload["mutation_authority"])
        self.assertFalse(payload["lifecycle_authority"])
        runner.assert_not_called()
        self.assertEqual([], list(self.repo.glob("**/huayan-local-execution-fence*")))

    def test_missing_marker_is_no_packet(self):
        bare = self.repo / "bare.md"
        bare.write_text("# no packet here\n", encoding="utf-8")
        rc, payload, runner = self.run_adapter(
            ["--repo", str(self.repo), "--packet-file", str(bare)])
        self.assertEqual(lea.EXIT_NO_PACKET, rc)
        self.assertEqual(lea.NO_LOCAL_EXECUTION_PACKET, payload["code"])
        runner.assert_not_called()

    def test_missing_packet_file_is_no_packet(self):
        rc, payload, _ = self.run_adapter(
            ["--repo", str(self.repo), "--packet-file",
             str(self.repo / "absent.md")])
        self.assertEqual(lea.EXIT_NO_PACKET, rc)
        self.assertEqual(lea.NO_LOCAL_EXECUTION_PACKET, payload["code"])

    def test_duplicate_marker_or_json_block_is_invalid(self):
        for text in (body_for(markers=2), body_for(blocks=2)):
            path = self.repo / "dup.md"
            path.write_text(text, encoding="utf-8")
            rc, payload, _ = self.run_adapter(
                ["--repo", str(self.repo), "--packet-file", str(path)])
            self.assertEqual(lea.EXIT_PACKET_INVALID, rc)
            self.assertEqual(lea.PACKET_INVALID, payload["code"])

    def test_shape_validation_rejects_unknown_schema_and_bad_head(self):
        cases = (packet(schema="other/v9"), packet(expected_remote_head="zz"))
        for pkt in cases:
            path = self.repo / "bad.md"
            path.write_text(body_for(pkt), encoding="utf-8")
            rc, payload, _ = self.run_adapter(
                ["--repo", str(self.repo), "--packet-file", str(path)])
            self.assertEqual(lea.EXIT_PACKET_INVALID, rc)
            self.assertEqual(lea.PACKET_INVALID, payload["code"])

    def test_denied_command_reaches_zero_child_execution(self):
        with mock.patch.object(lea, "current_head", return_value=HEAD), \
                mock.patch.object(lea, "current_branch", return_value=None), \
                mock.patch.object(lea, "remote_branch_head", return_value=HEAD), \
                mock.patch.object(lea, "_control_plane_snapshot",
                                  return_value=snapshot_for()), \
                mock.patch.object(lea, "git_dir", return_value=self.repo):
            with mock.patch.object(lea.obs, "run_observable",
                                   side_effect=AssertionError("child executed")) \
                    as runner, redirect_stdout(io.StringIO()) as buffer:
                rc = lea.main(["--repo", str(self.repo),
                               "--packet-file", str(self.packet_file),
                               "--stage", "pre-write",
                               "--acquire-fence",
                               "--run", "python", "-c", "print(1)"])
        payload = evidence_from(buffer.getvalue())
        self.assertEqual(lea.EXIT_COMMAND_DENIED, rc)
        self.assertEqual(lea.COMMAND_DENIED, payload["code"])
        self.assertEqual("FORBIDDEN_MUTATION", payload["command"]["class"])
        self.assertEqual({}, payload["child"])
        runner.assert_not_called()

    def test_allowed_child_runs_through_observable_runner(self):
        calls = []

        def fake_run(argv, **kwargs):
            calls.append((argv, kwargs))
            return obs.ObservableResult(
                rc=0, classification=obs.CLASSIFICATION_PASS, stdout="",
                stderr="", output_tail="", elapsed=0.02, timed_out=False,
                heartbeat_count=1)

        with mock.patch.object(lea, "current_head", return_value=HEAD), \
                mock.patch.object(lea, "current_branch", return_value=None), \
                mock.patch.object(lea, "remote_branch_head", return_value=HEAD), \
                mock.patch.object(lea, "_control_plane_snapshot",
                                  return_value=snapshot_for()), \
                mock.patch.object(lea, "git_dir", return_value=self.repo), \
                mock.patch.object(lea.obs, "run_observable", side_effect=fake_run):
            buffer = io.StringIO()
            with redirect_stdout(buffer):
                rc = lea.main(["--repo", str(self.repo),
                               "--packet-file", str(self.packet_file),
                               "--stage", "pre-write", "--acquire-fence",
                               "--run", "python", "-m", "pytest", "-q"])
        payload = evidence_from(buffer.getvalue())
        self.assertEqual(0, rc)
        self.assertEqual("BUILD_TEST", payload["command"]["class"])
        self.assertEqual(0, payload["child"]["rc"])
        self.assertEqual(1, len(calls))
        self.assertEqual(["python", "-m", "pytest", "-q"], calls[0][0])
        self.assertIn("START local-execution-adapter", buffer.getvalue())
        self.assertIn("DONE local-execution-adapter", buffer.getvalue())

    def test_aligned_packet_returns_evidence_when_requested(self):
        pkt_path = self.repo / "aligned-evidence.md"
        pkt_path.write_text(body_for(packet(pr=2771)), encoding="utf-8")
        facts = {
            "head": HEAD,
            "branch": "governance/test-branch",
            "checkout": "attached",
            "remote_head": HEAD,
            "accepted_control_plane_commit": PLANE,
            "accepted_fingerprint": "f" * 64,
            "packet_control_plane_stale": False,
            "worktree_control_plane_stale": True,
        }
        assignment = {
            "writer_id": WRITER_ID,
            "workspace_id": WORKSPACE_ID,
            "lease_id": LEASE_ID,
            "assignment_generation": 1,
            "lease_source": "packet",
        }
        with mock.patch.object(lea, "classify_branch_movement",
                               return_value=lea.PACKET_STATE_ALIGNED), \
                mock.patch.object(lea, "validate_executor_assignment",
                                  return_value=assignment), \
                mock.patch.object(lea, "validate_packet_binding",
                                  return_value=facts), \
                mock.patch.object(lea, "run_stage_guard",
                                  return_value=facts), \
                mock.patch.object(lea, "read_fence", return_value=None), \
                mock.patch.object(lea, "_return_evidence") as return_evidence, \
                redirect_stdout(io.StringIO()) as buffer:
            rc = lea.main([
                "--repo", str(self.repo), "--packet-file", str(pkt_path),
                "--return-evidence", str(self.repo / "evidence.json")])
        self.assertEqual(0, rc)
        return_evidence.assert_called_once()
        self.assertIn("DONE local-execution-adapter", buffer.getvalue())

    def test_control_plane_reads_keep_the_frozen_no_progress_limit(self):
        captured = {}

        def fake_run(argv, **kwargs):
            captured[kwargs["step_id"]] = kwargs.get("no_progress_limit")
            return obs.ObservableResult(
                rc=0, classification=obs.CLASSIFICATION_PASS, stdout="",
                stderr="", output_tail="", elapsed=0.01, timed_out=False,
                heartbeat_count=0)

        self.assertEqual(
            lea.CONTROL_PLANE_NO_PROGRESS_SECONDS,
            lea.command_requires_no_progress_limit(lea.CLASS_VCS_READ))
        self.assertIsNone(
            lea.command_requires_no_progress_limit(lea.CLASS_BUILD_TEST))

        with mock.patch.object(lea, "current_head", return_value=HEAD), \
                mock.patch.object(lea, "current_branch", return_value=None), \
                mock.patch.object(lea, "remote_branch_head", return_value=HEAD), \
                mock.patch.object(lea, "_control_plane_snapshot",
                                  return_value=snapshot_for()), \
                mock.patch.object(lea, "git_dir", return_value=self.repo), \
                mock.patch.object(lea.obs, "run_observable", side_effect=fake_run):
            with redirect_stdout(io.StringIO()):
                lea.main(["--repo", str(self.repo),
                          "--packet-file", str(self.packet_file),
                          "--stage", "pre-write", "--acquire-fence",
                          "--run", "git", "status", "--short"])
        self.assertEqual(3.0, captured["adapter-vcs_read"])


class BindingGuardTest(unittest.TestCase):
    """D2: branch / head / control-plane mismatch fails closed."""

    def setUp(self):
        self._tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self._tmp.cleanup)
        self.repo = Path(self._tmp.name)
        self.packet_file = self.repo / "packet.md"
        self.packet_file.write_text(body_for(), encoding="utf-8")

    def run_entry(self, *, head=HEAD, branch=None, remote=HEAD, snapshot=None,
                  pkt=None):
        if pkt is not None:
            self.packet_file.write_text(body_for(pkt), encoding="utf-8")
        snapshot = snapshot if snapshot is not None else snapshot_for()
        with mock.patch.object(lea, "current_head", return_value=head), \
                mock.patch.object(lea, "current_branch", return_value=branch), \
                mock.patch.object(lea, "remote_branch_head", return_value=remote), \
                mock.patch.object(lea, "_control_plane_snapshot",
                                  return_value=snapshot), \
                mock.patch.object(lea, "git_dir", return_value=self.repo), \
                mock.patch.object(lea.obs, "run_observable",
                                  side_effect=AssertionError("child executed")):
            buffer = io.StringIO()
            with redirect_stdout(buffer):
                rc = lea.main(["--repo", str(self.repo),
                               "--packet-file", str(self.packet_file),
                               "--stage", "entry"])
        return rc, evidence_from(buffer.getvalue())

    def test_non_assigned_writer_fails_before_git_or_child(self):
        with mock.patch.object(
                lea, "classify_branch_movement",
                side_effect=AssertionError("git binding inspected")), \
                mock.patch.object(
                    lea.obs, "run_observable",
                    side_effect=AssertionError("child executed")) as runner, \
                redirect_stdout(io.StringIO()) as buffer:
            rc = lea.main([
                "--repo", str(self.repo),
                "--packet-file", str(self.packet_file),
                "--writer-id", "other-writer",
                "--workspace-id", WORKSPACE_ID,
                "--stage", "entry",
            ])
        payload = evidence_from(buffer.getvalue())
        self.assertEqual(lea.EXIT_PACKET_NOT_ASSIGNED, rc)
        self.assertEqual(lea.PACKET_NOT_ASSIGNED, payload["code"])
        self.assertFalse(payload["mutation_authority"])
        runner.assert_not_called()

    def test_non_assigned_workspace_fails_closed(self):
        with self.assertRaises(lea.AdapterStop) as ctx:
            lea.validate_executor_assignment(
                packet(), writer_id=WRITER_ID, workspace_id="other-workspace",
                lease_id=LEASE_ID)
        self.assertEqual(lea.PACKET_NOT_ASSIGNED, ctx.exception.code)

    def test_non_assigned_lease_fails_closed(self):
        with self.assertRaises(lea.AdapterStop) as ctx:
            lea.validate_executor_assignment(
                packet(), writer_id=WRITER_ID, workspace_id=WORKSPACE_ID,
                lease_id="d" * 32)
        self.assertEqual(lea.PACKET_NOT_ASSIGNED, ctx.exception.code)

    def test_omitted_lease_adopts_the_canonical_epoch(self):
        # #2770 packet-005: the stable writer+workspace identity may discover the
        # assignment without pre-knowing the Owner-rotated lease; the canonical
        # packet lease then becomes this invocation's resolved epoch.
        assignment = lea.validate_executor_assignment(
            packet(assignment_generation=3), writer_id=WRITER_ID,
            workspace_id=WORKSPACE_ID, lease_id=None)
        self.assertEqual(LEASE_ID, assignment["lease_id"])
        self.assertEqual("canonical", assignment["lease_source"])
        self.assertEqual(3, assignment["assignment_generation"])
        matched = lea.validate_executor_assignment(
            packet(assignment_generation=3), writer_id=WRITER_ID,
            workspace_id=WORKSPACE_ID, lease_id=LEASE_ID,
            assignment_generation=3)
        self.assertEqual(LEASE_ID, matched["lease_id"])
        self.assertEqual("caller", matched["lease_source"])

    def test_supplied_stale_generation_fails_closed(self):
        with self.assertRaises(lea.AdapterStop) as ctx:
            lea.validate_executor_assignment(
                packet(assignment_generation=3), writer_id=WRITER_ID,
                workspace_id=WORKSPACE_ID, lease_id=None,
                assignment_generation=2)
        self.assertEqual("ASSIGNMENT_GENERATION_STALE", ctx.exception.code)

    def test_head_mismatch_fails_closed(self):
        rc, payload = self.run_entry(head="c" * 40)
        self.assertEqual(lea.EXIT_MISMATCH, rc)
        self.assertEqual(lea.PACKET_HEAD_MISMATCH, payload["code"])

    def test_remote_head_mismatch_fails_closed(self):
        rc, payload = self.run_entry(remote="d" * 40)
        self.assertEqual(lea.EXIT_MISMATCH, rc)
        self.assertEqual(lea.PACKET_HEAD_MISMATCH, payload["code"])

    def test_unreadable_remote_head_fails_closed(self):
        rc, payload = self.run_entry(remote=None)
        self.assertEqual(lea.EXIT_MISMATCH, rc)
        self.assertEqual(lea.PACKET_HEAD_MISMATCH, payload["code"])

    def test_branch_mismatch_fails_closed(self):
        rc, payload = self.run_entry(branch="some-other-branch")
        self.assertEqual(lea.EXIT_MISMATCH, rc)
        self.assertEqual(lea.PACKET_BRANCH_MISMATCH, payload["code"])

    def test_matching_branch_is_accepted(self):
        rc, payload = self.run_entry(branch="governance/test-branch")
        self.assertEqual(0, rc)
        self.assertEqual("PACKET-OK", payload["code"])
        self.assertEqual("attached", payload["checkout"])

    def test_stale_control_plane_fails_closed(self):
        rc, payload = self.run_entry(snapshot=snapshot_for(packet_stale=True))
        self.assertEqual(lea.EXIT_CONTROL_PLANE_STALE, rc)
        self.assertEqual(lea.CONTROL_PLANE_STALE, payload["code"])
        self.assertFalse(payload["mutation_authority"])

    def test_repository_declaration_mismatch_fails_closed(self):
        pkt = packet(repository="someone/else")
        with mock.patch.object(lea, "origin_url",
                               return_value="https://github.com/skawu/huayan.git"):
            rc, payload = self.run_entry(pkt=pkt)
        self.assertEqual(lea.EXIT_MISMATCH, rc)
        self.assertEqual(lea.PACKET_REPO_MISMATCH, payload["code"])

    def test_candidate_branch_governance_is_not_runtime_authority(self):
        """D9: a drifted *candidate* control plane never invalidates the packet."""
        rc, payload = self.run_entry(
            snapshot=snapshot_for(packet_stale=False, worktree_stale=True))
        self.assertEqual(0, rc)
        self.assertEqual("PACKET-OK", payload["code"])
        self.assertFalse(payload["packet_control_plane_stale"])
        self.assertTrue(payload["worktree_control_plane_stale"])


class WriterFenceTest(unittest.TestCase):
    """D3/D4: one writer per mutable workspace, no silent takeover, no fixed N."""

    def setUp(self):
        self._tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self._tmp.cleanup)
        self.repo = Path(self._tmp.name)
        patcher = mock.patch.object(lea, "git_dir", return_value=self.repo)
        patcher.start()
        self.addCleanup(patcher.stop)

    def test_single_writer_and_second_independent_session_fails(self):
        token = lea.acquire_fence(self.repo)
        record = json.loads(lea.fence_path(self.repo).read_text("utf-8"))
        self.assertEqual(token, record["token"])
        with self.assertRaises(lea.AdapterStop) as ctx:
            lea.acquire_fence(self.repo)
        self.assertEqual(lea.WORKSPACE_FENCE_HELD, ctx.exception.code)
        self.assertEqual(token, json.loads(
            lea.fence_path(self.repo).read_text("utf-8"))["token"])

    def test_acquire_is_idempotent_for_the_same_token(self):
        token = lea.acquire_fence(self.repo, "token-1")
        self.assertEqual("token-1", lea.acquire_fence(self.repo, "token-1"))
        self.assertEqual(token, lea.require_fence(self.repo, "token-1"))

    def test_release_requires_the_issuing_token(self):
        lea.acquire_fence(self.repo, "token-1")
        with self.assertRaises(lea.AdapterStop) as ctx:
            lea.release_fence(self.repo, "token-2")
        self.assertEqual(lea.WORKSPACE_FENCE_HELD, ctx.exception.code)
        self.assertTrue(lea.fence_path(self.repo).exists())
        lea.release_fence(self.repo, "token-1")
        self.assertFalse(lea.fence_path(self.repo).exists())

    def test_unknown_or_malformed_fence_is_owner_action(self):
        lea.fence_path(self.repo).write_text("{not json", encoding="utf-8")
        with self.assertRaises(lea.AdapterStop) as ctx:
            lea.read_fence(self.repo)
        self.assertEqual(lea.WORKSPACE_FENCE_UNKNOWN, ctx.exception.code)
        with self.assertRaises(lea.AdapterStop) as ctx:
            lea.acquire_fence(self.repo)
        self.assertEqual(lea.WORKSPACE_FENCE_UNKNOWN, ctx.exception.code)
        self.assertEqual("{not json",
                         lea.fence_path(self.repo).read_text("utf-8"))

    def test_unknown_fence_record_without_token_is_owner_action(self):
        lea.fence_path(self.repo).write_text(json.dumps({"schema": "x"}),
                                             encoding="utf-8")
        with self.assertRaises(lea.AdapterStop) as ctx:
            lea.acquire_fence(self.repo)
        self.assertEqual(lea.WORKSPACE_FENCE_UNKNOWN, ctx.exception.code)

    def test_independent_workspaces_fence_independently_without_fixed_n(self):
        with tempfile.TemporaryDirectory() as other_a, \
                tempfile.TemporaryDirectory() as other_b:
            tokens = []
            for workspace in (self.repo, Path(other_a), Path(other_b)):
                with mock.patch.object(lea, "git_dir", return_value=workspace):
                    tokens.append(lea.acquire_fence(workspace))
            self.assertEqual(3, len(set(tokens)))
            for workspace, token in zip((self.repo, Path(other_a),
                                         Path(other_b)), tokens):
                with mock.patch.object(lea, "git_dir", return_value=workspace):
                    lea.release_fence(workspace, token)


class OwnFenceTerminalCleanupTest(unittest.TestCase):
    """F13 ``own_fence_terminal_cleanup`` + F12 local-side drift handling.

    Fixture required by the epoch-13 packet: acquire the invocation's own fence,
    hit a terminal fail-closed exit (here a denied mutation command), prove the
    source is unchanged and that the token **this** invocation acquired is
    released — while a foreign/stale fence is never stolen.
    """

    def setUp(self):
        self._tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self._tmp.cleanup)
        self.repo = Path(self._tmp.name)
        self.packet_file = self.repo / "packet.md"
        self.packet_file.write_text(body_for(), encoding="utf-8")

    def _run(self, argv):
        runner = mock.Mock(side_effect=AssertionError("child executed"))
        with mock.patch.object(lea, "current_head", return_value=HEAD), \
                mock.patch.object(lea, "current_branch", return_value=None), \
                mock.patch.object(lea, "remote_branch_head", return_value=HEAD), \
                mock.patch.object(lea, "_control_plane_snapshot",
                                  return_value=snapshot_for()), \
                mock.patch.object(lea, "git_dir", return_value=self.repo), \
                mock.patch.object(lea.obs, "run_observable", runner):
            buffer = io.StringIO()
            with redirect_stdout(buffer):
                rc = lea.main(["--repo", str(self.repo),
                               "--packet-file", str(self.packet_file),
                               "--stage", "entry"] + list(argv))
        return rc, evidence_from(buffer.getvalue()), runner

    def _fence_record(self):
        with mock.patch.object(lea, "git_dir", return_value=self.repo):
            return lea.read_fence(self.repo)

    def test_denied_child_after_acquire_releases_our_own_token(self):
        rc, payload, runner = self._run(
            ["--acquire-fence", "--run", "not-a-maintained-tool", "run"])
        self.assertEqual(lea.EXIT_COMMAND_DENIED, rc)
        self.assertEqual(lea.COMMAND_DENIED, payload["code"])
        self.assertEqual("released", payload["own_fence_cleanup"])
        self.assertEqual("released", payload["fence"]["state"])
        self.assertIsNone(self._fence_record(),
                          "the token this invocation acquired must not be stranded")
        runner.assert_not_called()

    def test_foreign_fence_is_never_stolen_by_a_failing_invocation(self):
        with mock.patch.object(lea, "git_dir", return_value=self.repo):
            lea.acquire_fence(self.repo, "foreign-token")
        rc, payload, _ = self._run(
            ["--run", "not-a-maintained-tool", "run"])
        self.assertEqual(lea.EXIT_COMMAND_DENIED, rc)
        self.assertEqual("no-own-token", payload["own_fence_cleanup"])
        record = self._fence_record()
        self.assertIsNotNone(record)
        self.assertEqual("foreign-token", record["token"])

    def test_successful_entry_keeps_the_fence_held(self):
        rc, payload, _ = self._run(["--acquire-fence"])
        self.assertEqual(0, rc)
        self.assertEqual("PACKET-OK", payload["code"])
        self.assertNotIn("own_fence_cleanup", payload)
        self.assertEqual("held", payload["fence"]["state"])
        self.assertIsNotNone(self._fence_record())


class StageGuardAdvanceTest(unittest.TestCase):
    """#2688 R3: later stage guards accept only a fast-forward local advance.

    ``entry`` must sit exactly on the packet starting head; ``pre-write`` and
    ``pre-push`` may see the packet's own commits, but never a rewritten or
    diverged history.
    """

    def setUp(self):
        self._tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self._tmp.cleanup)
        self.repo = Path(self._tmp.name)
        self.packet_file = self.repo / "packet.md"
        self.packet_file.write_text(body_for(), encoding="utf-8")

    def _run(self, stage, *, advance, head):
        with mock.patch.object(lea, "current_head", return_value=head), \
                mock.patch.object(lea, "current_branch", return_value=None), \
                mock.patch.object(lea, "remote_branch_head", return_value=HEAD), \
                mock.patch.object(lea, "_control_plane_snapshot",
                                  return_value=snapshot_for()), \
                mock.patch.object(lea, "git_dir", return_value=self.repo), \
                mock.patch.object(lea, "require_fence", return_value="t-fence"), \
                mock.patch.object(lea, "is_fast_forward_advance",
                                  return_value=advance):
            buffer = io.StringIO()
            with redirect_stdout(buffer):
                rc = lea.main(["--repo", str(self.repo),
                               "--packet-file", str(self.packet_file),
                               "--stage", stage,
                               "--fence-token", "t-fence"])
        return rc, evidence_from(buffer.getvalue())

    def test_pre_push_allows_fast_forward_local_advance(self):
        rc, payload = self._run("pre-push", advance=True, head="c" * 40)
        self.assertEqual(0, rc)
        self.assertEqual("PACKET-OK", payload["code"])

    def test_pre_write_allows_fast_forward_local_advance(self):
        rc, payload = self._run("pre-write", advance=True, head="c" * 40)
        self.assertEqual(0, rc)
        self.assertEqual("PACKET-OK", payload["code"])

    def test_pre_push_rejects_rewritten_history(self):
        rc, payload = self._run("pre-push", advance=False, head="c" * 40)
        self.assertEqual(lea.EXIT_MISMATCH, rc)
        self.assertEqual(lea.PACKET_HEAD_MISMATCH, payload["code"])

    def test_entry_never_accepts_a_local_advance(self):
        rc, payload = self._run("entry", advance=True, head="c" * 40)
        self.assertEqual(lea.EXIT_MISMATCH, rc)
        self.assertEqual(lea.PACKET_HEAD_MISMATCH, payload["code"])


class ConsumedTerminalTest(unittest.TestCase):
    """HR-05 bounded correction: explicit consumed terminal, zero mutation.

    Covers: successful push releasing the fence in the same invocation;
    consumed re-entry with zero child execution / zero mutation; fence release
    and carrier evidence return still permitted; divergent or unreadable branch
    movement still fail-closed (never a benign terminal state).
    """

    def setUp(self):
        self._tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self._tmp.cleanup)
        self.repo = Path(self._tmp.name)
        self.packet_file = self.repo / "packet.md"
        self.packet_file.write_text(body_for(), encoding="utf-8")
        self.evidence_file = self.repo / "evidence.md"
        self.evidence_file.write_text("evidence body", encoding="utf-8")

    def _run(self, argv, *, remote=HEAD, head=HEAD, advance=True, runner=None):
        runner = runner or mock.Mock(return_value=obs.ObservableResult(
            rc=0, classification=obs.CLASSIFICATION_PASS, stdout="", stderr="",
            output_tail="", elapsed=0.01, timed_out=False, heartbeat_count=0))
        with mock.patch.object(lea, "current_head", return_value=head), \
                mock.patch.object(lea, "current_branch", return_value=None), \
                mock.patch.object(lea, "remote_branch_head", return_value=remote), \
                mock.patch.object(lea, "is_fast_forward_advance",
                                  return_value=advance), \
                mock.patch.object(lea, "_control_plane_snapshot",
                                  return_value=snapshot_for()), \
                mock.patch.object(lea, "git_dir", return_value=self.repo), \
                mock.patch.object(lea.obs, "run_observable", runner):
            buffer = io.StringIO()
            with redirect_stdout(buffer):
                rc = lea.main(["--repo", str(self.repo),
                               "--packet-file", str(self.packet_file)] + argv)
        return rc, evidence_from(buffer.getvalue()), runner

    def _fence(self, action, *args):
        with mock.patch.object(lea, "git_dir", return_value=self.repo):
            return action(self.repo, *args)

    def _fence_record(self):
        with mock.patch.object(lea, "git_dir", return_value=self.repo):
            return lea.read_fence(self.repo)

    def test_successful_push_releases_the_fence_in_flow(self):
        self._fence(lea.acquire_fence, "t-push")
        rc, payload, runner = self._run(
            ["--stage", "pre-push", "--fence-token", "t-push",
             "--run", "git", "push", "origin",
             "HEAD:refs/heads/governance/test-branch"])
        self.assertEqual(0, rc)
        self.assertEqual("writer-fence-released", payload["post_push_cleanup"])
        self.assertEqual("released", payload["fence"]["state"])
        self.assertEqual(1, runner.call_count)
        self.assertIsNone(self._fence_record())

    def test_push_without_stop_after_push_keeps_the_fence(self):
        self.packet_file.write_text(
            body_for(packet(stop_after_push=False)), encoding="utf-8")
        self._fence(lea.acquire_fence, "t-keep")
        rc, payload, _ = self._run(
            ["--stage", "pre-push", "--fence-token", "t-keep",
             "--run", "git", "push", "origin",
             "HEAD:refs/heads/governance/test-branch"])
        self.assertEqual(0, rc)
        self.assertEqual("", payload["post_push_cleanup"])
        self.assertIsNotNone(self._fence_record())

    def test_consumed_reentry_is_terminal_with_zero_child(self):
        runner = mock.Mock(side_effect=AssertionError("child executed"))
        rc, payload, _ = self._run(["--stage", "entry"], remote="c" * 40,
                                   head="c" * 40, runner=runner)
        self.assertEqual(lea.EXIT_PACKET_CONSUMED, rc)
        self.assertEqual(lea.PACKET_CONSUMED, payload["code"])
        self.assertEqual("consumed", payload["packet_state"])
        self.assertFalse(payload["mutation_authority"])
        self.assertFalse(payload["lifecycle_authority"])
        self.assertEqual({}, payload["child"])
        runner.assert_not_called()

    def test_consumed_packet_refuses_a_child_command(self):
        runner = mock.Mock(side_effect=AssertionError("child executed"))
        rc, payload, _ = self._run(
            ["--stage", "pre-write", "--fence-token", "whatever",
             "--run", "git", "commit", "-m", "x"],
            remote="c" * 40, head="c" * 40, runner=runner)
        self.assertEqual(lea.EXIT_PACKET_CONSUMED, rc)
        self.assertEqual(lea.PACKET_CONSUMED, payload["code"])
        runner.assert_not_called()

    def test_consumed_packet_refuses_a_fresh_fence(self):
        rc, payload, _ = self._run(["--acquire-fence", "--fence-token", "new"],
                                   remote="c" * 40, head="c" * 40)
        self.assertEqual(lea.EXIT_PACKET_CONSUMED, rc)
        self.assertEqual(lea.PACKET_CONSUMED, payload["code"])
        self.assertIsNone(self._fence_record())

    def test_consumed_packet_allows_fence_release(self):
        self._fence(lea.acquire_fence, "t-term")
        rc, payload, _ = self._run(["--release-fence", "t-term"],
                                   remote="c" * 40, head="c" * 40)
        self.assertEqual(0, rc)
        self.assertEqual(lea.PACKET_CONSUMED, payload["code"])
        self.assertIsNone(self._fence_record())
        self.assertFalse(payload["mutation_authority"])
        self.assertIn("release-fence", payload["detail"])

    def test_consumed_packet_allows_the_carrier_evidence_return(self):
        self.packet_file.write_text(body_for(packet(pr=2760)), encoding="utf-8")
        rc, payload, runner = self._run(
            ["--return-evidence", str(self.evidence_file)],
            remote="c" * 40, head="c" * 40)
        self.assertEqual(0, rc)
        self.assertEqual(lea.PACKET_CONSUMED, payload["code"])
        self.assertEqual(["gh", "pr", "comment", "2760", "--body-file",
                          str(self.evidence_file)], runner.call_args[0][0])
        self.assertFalse(payload["mutation_authority"])
        self.assertFalse(payload["lifecycle_authority"])
        self.assertIn("return-evidence", payload["detail"])

    def test_aligned_packet_returns_evidence_to_the_carrier(self):
        self.packet_file.write_text(body_for(packet(pr=2760)), encoding="utf-8")
        rc, payload, runner = self._run(
            ["--return-evidence", str(self.evidence_file)],
            remote=HEAD, head=HEAD)
        self.assertEqual(0, rc)
        self.assertEqual("PACKET-OK", payload["code"])
        self.assertEqual(["gh", "pr", "comment", "2760", "--body-file",
                          str(self.evidence_file)], runner.call_args[0][0])
        self.assertTrue(payload["ok"])
        self.assertFalse(payload["lifecycle_authority"])

    def test_divergent_branch_movement_is_not_a_terminal_state(self):
        runner = mock.Mock(side_effect=AssertionError("child executed"))
        rc, payload, _ = self._run(["--stage", "entry"], remote="c" * 40,
                                   head="d" * 40, advance=False, runner=runner)
        self.assertEqual(lea.EXIT_MISMATCH, rc)
        self.assertEqual(lea.PACKET_HEAD_MISMATCH, payload["code"])
        self.assertNotEqual("consumed", payload["packet_state"])
        runner.assert_not_called()

    def test_remote_only_fast_forward_advance_is_fail_closed(self):
        """Packet 003: a remote-only advance is never this packet's terminal.

        Canonical rule: consumed requires ``remote == local HEAD``.  A branch
        that advanced to a fast-forward descendant while the local checkout sits
        somewhere else is external/concurrent movement and must fail closed with
        zero child execution and zero mutation.
        """
        runner = mock.Mock(side_effect=AssertionError("child executed"))
        rc, payload, _ = self._run(["--stage", "entry"], remote="c" * 40,
                                   head="d" * 40, advance=True, runner=runner)
        self.assertEqual(lea.EXIT_MISMATCH, rc)
        self.assertEqual(lea.PACKET_HEAD_MISMATCH, payload["code"])
        self.assertEqual("diverged", payload["packet_state"])
        self.assertFalse(payload["mutation_authority"])
        self.assertEqual({}, payload["child"])
        runner.assert_not_called()

    def test_remote_only_advance_is_not_consumed_after_a_local_commit(self):
        """Remote-only advance while a local commit is ahead of it: fail closed."""
        runner = mock.Mock(side_effect=AssertionError("child executed"))
        rc, payload, _ = self._run(
            ["--stage", "pre-push", "--fence-token", "t-x",
             "--run", "git", "status", "--short"],
            remote="c" * 40, head="d" * 40, advance=True, runner=runner)
        self.assertEqual(lea.EXIT_MISMATCH, rc)
        self.assertEqual(lea.PACKET_HEAD_MISMATCH, payload["code"])
        self.assertEqual("diverged", payload["packet_state"])
        runner.assert_not_called()

    def test_local_only_mismatch_against_the_starting_head_is_fail_closed(self):
        """Aligned remote + a local HEAD off the packet head is not consumed."""
        rc, payload, _ = self._run(["--stage", "entry"], remote=HEAD,
                                   head="d" * 40, advance=True)
        self.assertEqual(lea.EXIT_MISMATCH, rc)
        self.assertEqual(lea.PACKET_HEAD_MISMATCH, payload["code"])

    def test_consumed_requires_local_head_on_the_advanced_commit(self):
        """The canonical consumed case keeps working (local == remote, FF)."""
        runner = mock.Mock(side_effect=AssertionError("child executed"))
        rc, payload, _ = self._run(["--stage", "entry"], remote="c" * 40,
                                   head="c" * 40, advance=True, runner=runner)
        self.assertEqual(lea.EXIT_PACKET_CONSUMED, rc)
        self.assertEqual(lea.PACKET_CONSUMED, payload["code"])
        self.assertEqual("consumed", payload["packet_state"])
        self.assertFalse(payload["mutation_authority"])
        runner.assert_not_called()

    def test_consumed_requires_a_fast_forward_ancestor(self):
        """local == remote but NOT a fast-forward descendant => fail closed."""
        rc, payload, _ = self._run(["--stage", "entry"], remote="c" * 40,
                                   head="c" * 40, advance=False)
        self.assertEqual(lea.EXIT_MISMATCH, rc)
        self.assertEqual(lea.PACKET_HEAD_MISMATCH, payload["code"])
        self.assertEqual("diverged", payload["packet_state"])

    def test_unreadable_remote_head_is_not_a_terminal_state(self):
        rc, payload, _ = self._run(["--stage", "entry"], remote=None)
        self.assertEqual(lea.EXIT_MISMATCH, rc)
        self.assertEqual(lea.PACKET_HEAD_MISMATCH, payload["code"])
        self.assertEqual("diverged", payload["packet_state"])


class CommandClassificationTest(unittest.TestCase):
    """D5: helper/dynamic forms and forbidden mutations are denied pre-child."""

    def setUp(self):
        self.packet = packet(allow_commit=False, allow_push=False)

    def test_forbidden_forms_are_denied(self):
        denied = [
            ["python", "-c", "print(1)"],
            ["python", "generated_helper.py"],
            ["python", "-m", "http.server"],
            ["./run.sh"],
            ["helper.ps1"],
            ["powershell", "-EncodedCommand", "AAAA"],
            ["cmd", "/c", "echo hi"],
            ["bash", "-c", "echo hi"],
            ["python", "-", "<<EOF"],
            ["git", "merge", "main"],
            ["git", "rebase", "origin/main"],
            ["git", "reset", "--hard", "HEAD~1"],
            ["git", "stash"],
            ["git", "worktree", "add", "../wt"],
            ["git", "clone", "https://example/repo"],
            ["git", "checkout", "main"],
            ["git", "push", "--force", "origin", "HEAD"],
            ["git", "push", "origin", "HEAD:refs/heads/other-branch"],
            ["git", "commit", "-m", "x"],
            ["gh", "pr", "merge", "2760"],
            ["gh", "issue", "close", "2688"],
            ["gh", "issue", "comment", "9999", "--body", "x"],
        ]
        for argv in denied:
            with self.subTest(argv=argv):
                command_class, reason = lea.classify_command(argv, self.packet)
                self.assertEqual("FORBIDDEN_MUTATION", command_class, reason)

    def test_allowed_forms_are_classified(self):
        allowed = {
            ("git", "status", "--short"): lea.CLASS_VCS_READ,
            ("git", "fetch", "origin"): lea.CLASS_VCS_READ,
            ("git", "diff", "--stat"): lea.CLASS_VCS_READ,
            ("gh", "pr", "view", "2760"): lea.CLASS_VCS_READ,
            ("python", "-m", "pytest", "-q"): lea.CLASS_BUILD_TEST,
            ("ctest", "--output-on-failure"): lea.CLASS_BUILD_TEST,
            ("rg", "pattern"): lea.CLASS_READ,
        }
        for argv, expected in allowed.items():
            with self.subTest(argv=argv):
                self.assertEqual(
                    expected, lea.classify_command(argv, self.packet)[0])

    def test_unknown_executable_is_default_denied(self):
        # R2 P0 (`5710996285`) finding A: an unknown binary is not inherently
        # read-only (node -e / perl -e / ruby -e and copy/delete utilities can
        # mutate the workspace), so classification must default-deny.
        for argv in (("node", "-e", "1"), ("perl", "-e", "1"),
                     ("ruby", "-e", "1"), ("cp", "a", "b"),
                     ("robocopy", "a", "b"), ("del", "x.txt"),
                     ("find", ".", "-delete"),
                     ("find", ".", "-exec", "rm", "{}", ";")):
            with self.subTest(argv=argv):
                self.assertEqual(
                    "FORBIDDEN_MUTATION",
                    lea.classify_command(argv, self.packet)[0])

    def test_enumerated_read_only_commands_stay_read(self):
        for argv in (("rg", "pattern"), ("cat", "README.md"),
                     ("find", ".", "-name", "*.py")):
            with self.subTest(argv=argv):
                self.assertEqual(
                    lea.CLASS_READ, lea.classify_command(argv, self.packet)[0])

    def test_raw_gh_mutation_is_never_classified_as_read(self):
        # F1 (`5710996285`): raw `gh` mutation is Owner authority, never a read.
        for argv in (
            ("gh", "api", "-X", "POST", "repos/skawu/huayan/issues"),
            ("gh", "api", "--method", "PATCH", "repos/skawu/huayan/pulls/1"),
            ("gh", "api", "-X", "DELETE",
             "repos/skawu/huayan/git/refs/heads/x"),
            ("gh", "api", "-f", "title=evil", "repos/skawu/huayan/issues"),
            ("gh", "api", "-X", "PUT", "repos/skawu/huayan/contents/a"),
            ("gh", "repo", "delete", "skawu/huayan"),
            ("gh", "workflow", "run", "ci.yml"),
            ("gh", "release", "create", "v1"),
            ("gh", "project", "item-add", "1", "--url", "x"),
            ("gh", "secret", "set", "TOKEN"),
            ("gh", "pr", "merge", "2771"),
            ("gh", "issue", "close", "2770"),
        ):
            with self.subTest(argv=argv):
                self.assertEqual(
                    "FORBIDDEN_MUTATION",
                    lea.classify_command(argv, self.packet)[0])

    def test_gh_read_only_forms_stay_read(self):
        for argv in (("gh", "pr", "view", "2771"),
                     ("gh", "issue", "view", "2770"),
                     ("gh", "pr", "diff", "2771"),
                     ("gh", "api", "repos/skawu/huayan/pulls/2771"),
                     ("gh", "api", "-X", "GET", "repos/skawu/huayan/pulls")):
            with self.subTest(argv=argv):
                self.assertEqual(
                    lea.CLASS_VCS_READ,
                    lea.classify_command(argv, self.packet)[0])

    def test_packet_authorized_vcs_write_forms(self):
        self.assertEqual(
            lea.CLASS_VCS_WRITE,
            lea.classify_command(
                ["git", "commit", "-m", "x"],
                packet(allow_commit=True))[0])
        self.assertEqual(
            lea.CLASS_VCS_WRITE,
            lea.classify_command(
                ["git", "push", "origin", "HEAD:refs/heads/governance/test-branch"],
                packet(allow_push=True))[0])
        # unauthorized push / commit stays denied
        self.assertEqual(
            "FORBIDDEN_MUTATION",
            lea.classify_command(
                ["git", "push", "origin",
                 "HEAD:refs/heads/governance/test-branch"],
                packet(allow_push=False))[0])
        self.assertEqual(
            "FORBIDDEN_MUTATION",
            lea.classify_command(["git", "commit", "-m", "x"],
                                 packet(allow_commit=False))[0])

    def test_evidence_return_is_limited_to_the_packet_carrier(self):
        self.assertEqual(
            lea.CLASS_VCS_WRITE,
            lea.classify_command(
                ["gh", "pr", "comment", "2760", "--body-file", "evidence.md"],
                packet(pr=2760))[0])
        self.assertEqual(
            "FORBIDDEN_MUTATION",
            lea.classify_command(
                ["gh", "pr", "comment", "9999", "--body-file", "evidence.md"],
                packet(pr=2760))[0])

    def test_maintained_python_tool_requires_tracked_file(self):
        with tempfile.TemporaryDirectory() as tmp:
            repo = Path(tmp)
            with mock.patch.object(lea, "tracked_file",
                                   side_effect=lambda r, p: p.endswith(
                                       "tools/ai-governance/native_v2.py")):
                # F1 (`5710996285`): a tracked tool is necessary but not
                # sufficient - the packet must authorize tool AND file surface.
                self.assertEqual(
                    lea.CLASS_EDIT,
                    lea.classify_command(
                        ["python",
                         "tools/ai-governance/native_v2.py", "--help"],
                        packet(allowed_maintained_tools=("native_v2.py",),
                               allowed_files=("tools/ai-governance/",)),
                        repo=repo)[0])
                self.assertEqual(
                    "FORBIDDEN_MUTATION",
                    lea.classify_command(
                        ["python",
                         "tools/ai-governance/native_v2.py", "--help"],
                        self.packet, repo=repo)[0])
                self.assertEqual(
                    "FORBIDDEN_MUTATION",
                    lea.classify_command(["python", "tmp/scratch.py"],
                                         self.packet, repo=repo)[0])

    def test_edit_target_outside_allowed_files_is_denied(self):
        with tempfile.TemporaryDirectory() as tmp:
            repo = Path(tmp)
            with mock.patch.object(lea, "tracked_file", return_value=True):
                self.assertEqual(
                    "FORBIDDEN_MUTATION",
                    lea.classify_command(
                        ["python", "tools/ai-governance/other.py"],
                        packet(allowed_maintained_tools=("native_v2.py",),
                               allowed_files=("tools/ai-governance/allowed.py",)),
                        repo=repo)[0])
                self.assertEqual(
                    "FORBIDDEN_MUTATION",
                    lea.classify_command(
                        ["python", "tools/ai-governance/native_v2.py"],
                        packet(allowed_files=("tools/ai-governance/",)),
                        repo=repo)[0])
                self.assertEqual(
                    lea.CLASS_EDIT,
                    lea.classify_command(
                        ["python", "tools/ai-governance/native_v2.py"],
                        packet(allowed_maintained_tools=("native_v2.py",),
                               allowed_files=("tools/ai-governance/",)),
                        repo=repo)[0])


class MutationBindingTest(unittest.TestCase):
    """R2 P0 `5710996285` finding B: mutation-capable children are stage/fence bound."""

    def test_mutation_class_at_entry_is_refused(self):
        for command_class in (lea.CLASS_EDIT, lea.CLASS_VCS_WRITE):
            with self.subTest(command_class=command_class):
                with self.assertRaises(lea.AdapterStop) as ctx:
                    lea._require_mutation_binding(
                        command_class, "entry", "t-writer", lea.Path("."))
                self.assertEqual(lea.COMMAND_DENIED, ctx.exception.code)

    def test_mutation_class_without_writer_fence_token_is_refused(self):
        for command_class in (lea.CLASS_EDIT, lea.CLASS_VCS_WRITE):
            with self.subTest(command_class=command_class):
                with self.assertRaises(lea.AdapterStop) as ctx:
                    lea._require_mutation_binding(
                        command_class, "pre-write", None, lea.Path("."))
                self.assertEqual(lea.COMMAND_DENIED, ctx.exception.code)

    def test_read_and_build_test_classes_are_not_fence_gated(self):
        # Build/test may write build/temp outputs but must not need tracked-source
        # mutation authority; read-only inspection never needs a fence.
        for command_class in (lea.CLASS_READ, lea.CLASS_BUILD_TEST,
                              lea.CLASS_VCS_READ):
            with self.subTest(command_class=command_class):
                lea._require_mutation_binding(
                    command_class, "entry", None, lea.Path("."))


class OrdinaryCallPathTest(unittest.TestCase):
    """D7/D8: the ordinary entry reaches neither queue, Claim nor continuation."""

    def test_adapter_module_owns_no_queue_claim_or_lifecycle_authority(self):
        source = (ROOT / "local_execution_adapter.py").read_text("utf-8")
        for forbidden in ("select_next_package", "publish_claim_v2",
                          "build_claim_v2", "resolve_pre_claim",
                          "resolve_post_claim", "run_native_v2_session",
                          "run_continuation", "owner_v2", "publish_agent_result"):
            with self.subTest(symbol=forbidden):
                self.assertNotIn(forbidden, source)

    def test_ordinary_bootstrap_enters_adapter_only(self):
        with mock.patch.object(lea, "run_local_execution_adapter",
                               return_value=lea.EXIT_NO_PACKET) as adapter, \
                mock.patch.object(brm, "run_native_v2_session",
                                  side_effect=AssertionError("session entered")) \
                as session:
            rc = brm.main([])
        self.assertEqual(lea.EXIT_NO_PACKET, rc)
        adapter.assert_called_once()
        session.assert_not_called()

    def test_generic_trigger_enters_adapter_only(self):
        # #2770 packet-004: a bound executor identity makes the cross-version
        # bootstrap the front door; the stale in-worktree Adapter is never
        # entered directly and the autonomous session stays unreachable.
        with mock.patch.object(bootstrap, "run_accepted_local_execution_adapter",
                               return_value=lea.EXIT_NO_PACKET) as boot, \
                mock.patch.object(lea, "run_local_execution_adapter",
                                  side_effect=AssertionError(
                                      "stale in-worktree Adapter entered")) \
                as adapter, \
                mock.patch.object(brm, "run_native_v2_session",
                                  side_effect=AssertionError("session entered")) \
                as session:
            buffer = io.StringIO()
            with redirect_stdout(buffer):
                rc = self_discovery.main(
                    ["--request", "作为项目高级开发工程师，执行当前工作"])
        self.assertEqual(lea.EXIT_NO_PACKET, rc)
        boot.assert_called_once_with([])
        adapter.assert_not_called()
        session.assert_not_called()

    def test_adapter_receives_only_adapter_flags_from_a_generic_request(self):
        with mock.patch.object(bootstrap, "run_accepted_local_execution_adapter",
                               return_value=lea.EXIT_NO_PACKET) as boot, \
                mock.patch.object(lea, "run_local_execution_adapter",
                                  side_effect=AssertionError(
                                      "stale in-worktree Adapter entered")):
            with redirect_stdout(io.StringIO()):
                self_discovery.main(
                    ["--request", "执行当前工作", "--issue-pointer", "33",
                     "--stage", "entry"])
        boot.assert_called_once_with(["--stage", "entry"])

    def test_generic_trigger_forwards_executor_assignment_only(self):
        with mock.patch.object(bootstrap, "run_accepted_local_execution_adapter",
                               return_value=lea.EXIT_NO_PACKET) as boot, \
                mock.patch.object(lea, "run_local_execution_adapter",
                                  side_effect=AssertionError(
                                      "stale in-worktree Adapter entered")):
            with redirect_stdout(io.StringIO()):
                self_discovery.main([
                    "--request", "执行当前工作",
                    "--writer-id", WRITER_ID,
                    "--workspace-id", WORKSPACE_ID,
                ])
        boot.assert_called_once_with([
            "--writer-id", WRITER_ID,
            "--workspace-id", WORKSPACE_ID,
        ])

    def test_legacy_autonomous_path_requires_explicit_opt_in(self):
        with mock.patch.object(bootstrap, "run_accepted_local_execution_adapter",
                               return_value=lea.EXIT_NO_PACKET) as boot, \
                mock.patch.object(lea, "run_local_execution_adapter",
                                  side_effect=AssertionError(
                                      "stale in-worktree Adapter entered")) \
                as adapter, \
                mock.patch.object(brm, "_legacy_bootstrap_main",
                                  return_value=0) as legacy, \
                mock.patch("native_v2_production_session.run_native_v2_session",
                           return_value=0) as session:
            with redirect_stdout(io.StringIO()):
                self_discovery.main(["--legacy-audit", "--ready"])
                self.assertEqual(0, self_discovery.main(
                    ["--legacy-audit", "--issue-pointer", "2574"]))
                self_discovery.main(["--legacy-audit"])
        boot.assert_called_once()
        adapter.assert_not_called()
        session.assert_called_once()
        legacy.assert_called_once()

    def test_no_local_identity_is_reported_as_unprovisioned(self):
        # #2770 packet-007: a fresh invocation with neither explicit
        # writer/workspace nor a provisioned local identity must report the
        # distinct EXECUTOR_IDENTITY_UNPROVISIONED outcome and never NO_PACKET.
        saved = {var: os.environ.pop(var, None) for var in (
            lea.PACKET_ENV_VAR, lea.WRITER_ID_ENV_VAR,
            lea.WORKSPACE_ID_ENV_VAR, lea.LEASE_ID_ENV_VAR)}
        self.addCleanup(
            lambda: [os.environ.__setitem__(k, v) for k, v in saved.items() if v])
        with tempfile.TemporaryDirectory() as tmp:
            repo = Path(tmp)
            subprocess.run(["git", "init", "-q", str(repo)], check=True)
            buffer = io.StringIO()
            with redirect_stdout(buffer):
                rc = lea.main(["--repo", str(repo)])
        payload = evidence_from(buffer.getvalue())
        self.assertEqual(lea.EXIT_EXECUTOR_IDENTITY_UNPROVISIONED, rc)
        self.assertEqual(lea.EXECUTOR_IDENTITY_UNPROVISIONED, payload["code"])
        self.assertFalse(payload["mutation_authority"])
        self.assertFalse(payload["lifecycle_authority"])
        self.assertEqual(0, payload["temporary_helpers_created"])

    def test_no_packet_evidence_declares_zero_authority(self):
        saved = {var: os.environ.pop(var, None) for var in (
            lea.PACKET_ENV_VAR, lea.WRITER_ID_ENV_VAR,
            lea.WORKSPACE_ID_ENV_VAR, lea.LEASE_ID_ENV_VAR)}
        self.addCleanup(
            lambda: [os.environ.__setitem__(k, v) for k, v in saved.items() if v])
        with tempfile.TemporaryDirectory() as tmp:
            subprocess.run(["git", "init", "-q", str(tmp)], check=True)
            buffer = io.StringIO()
            with redirect_stdout(buffer):
                rc = lea.main(["--repo", tmp])
        payload = evidence_from(buffer.getvalue())
        # #2770 packet-007: the zero-authority outcome is now reported as the
        # distinct unprovisioned identity code instead of NO_PACKET.
        self.assertEqual(lea.EXIT_EXECUTOR_IDENTITY_UNPROVISIONED, rc)
        self.assertFalse(payload["mutation_authority"])
        self.assertFalse(payload["lifecycle_authority"])
        self.assertEqual(0, payload["temporary_helpers_created"])
        self.assertEqual(lea.EXECUTOR_IDENTITY_UNPROVISIONED, payload["code"])


class ExecutorAssignmentReadbackTest(unittest.TestCase):
    """#2770 packet-003: the ONE adapter fresh-reads its own assignment.

    Explicit ``--packet-file`` stays supported; with no packet source but a
    bound executor identity the adapter resolves the canonical CURRENT
    assignment from the OPEN carrier PR bodies and fails closed otherwise.
    """

    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.repo = Path(self.tmp.name)
        subprocess_run = mock.patch.object(lea, "origin_url",
                                           return_value="https://github.com/skawu/huayan.git")
        self.addCleanup(subprocess_run.stop)
        subprocess_run.start()

    def assignment_body(self, **over):
        over.setdefault("repository", "skawu/huayan")
        over.setdefault("pr", 2771)
        over.setdefault("assignment_generation", 3)
        return body_for(packet(**over))

    def rows_reader(self, rows):
        def read(command, context):
            return rows
        return read

    def resolve(self, **over):
        return lea.resolve_packet(
            over.pop("packet_file", None),
            repo=over.pop("repo", self.repo),
            writer_id=over.pop("writer_id", WRITER_ID),
            workspace_id=over.pop("workspace_id", WORKSPACE_ID),
            lease_id=over.pop("lease_id", LEASE_ID),
            assignment_generation=over.pop("assignment_generation", None),
            assignment_reader=over.pop("assignment_reader", None),
        )

    def test_stable_identity_discovers_a_successor_lease(self):
        # #2770 packet-005: the successor packet rotates lease AND generation; a
        # fresh trigger carrying only the stable writer+workspace must resolve it
        # without any local lease/session cache.
        body = self.assignment_body(lease_id="7" * 32, assignment_generation=9)
        resolved, source = self.resolve(
            lease_id=None,
            assignment_reader=self.rows_reader([{"number": 2771, "body": body}]))
        self.assertEqual("7" * 32, resolved["lease_id"])
        self.assertEqual(9, resolved["assignment_generation"])
        self.assertEqual("pr:2771#assignment-generation-9", source)

    def test_supplied_generation_must_match_the_canonical_assignment(self):
        body = self.assignment_body(assignment_generation=9)
        with self.assertRaises(lea.AdapterStop) as ctx:
            self.resolve(
                lease_id=None, assignment_generation=4,
                assignment_reader=self.rows_reader(
                    [{"number": 2771, "body": body}]))
        self.assertEqual("ASSIGNMENT_GENERATION_STALE", ctx.exception.code)

    def test_single_assignment_is_fresh_read_and_used(self):
        body = self.assignment_body()
        resolved, source = self.resolve(
            assignment_reader=self.rows_reader([{"number": 2771, "body": body}]))
        self.assertEqual("R3-OWNER-LOCAL-ADAPTER-TEST", resolved["packet_id"])
        self.assertEqual(3, resolved["assignment_generation"])
        self.assertEqual("pr:2771#assignment-generation-3", source)

    def test_absent_assignment_is_not_an_empty_pool(self):
        with self.assertRaises(lea.AdapterStop) as ctx:
            self.resolve(assignment_reader=self.rows_reader([]))
        self.assertEqual(lea.NO_LOCAL_EXECUTION_PACKET, ctx.exception.code)
        self.assertEqual(lea.EXIT_NO_PACKET, ctx.exception.exit_code)

    def test_multiple_assignments_fail_closed_with_distinct_exit(self):
        rows = [
            {"number": 2771, "body": self.assignment_body()},
            {"number": 2772, "body": self.assignment_body(pr=2772)},
        ]
        with self.assertRaises(lea.AdapterStop) as ctx:
            self.resolve(assignment_reader=self.rows_reader(rows))
        self.assertEqual("ASSIGNMENT_AMBIGUOUS", ctx.exception.code)
        self.assertEqual(lea.EXIT_ASSIGNMENT_AMBIGUOUS, ctx.exception.exit_code)

    def test_unreadable_readback_fails_closed_with_distinct_exit(self):
        def broken(command, context):
            raise RuntimeError("gh unavailable")

        with self.assertRaises(lea.AdapterStop) as ctx:
            self.resolve(assignment_reader=broken)
        self.assertEqual("ASSIGNMENT_READBACK_UNAVAILABLE", ctx.exception.code)
        self.assertEqual(lea.EXIT_ASSIGNMENT_READBACK_UNAVAILABLE,
                         ctx.exception.exit_code)

    def test_wrong_lease_fails_closed(self):
        body = self.assignment_body(lease_id="9" * 32)
        with self.assertRaises(lea.AdapterStop) as ctx:
            self.resolve(
                assignment_reader=self.rows_reader([{"number": 2771, "body": body}]))
        self.assertEqual("ASSIGNMENT_MISMATCH", ctx.exception.code)

    def test_explicit_packet_file_still_resolves(self):
        path = self.repo / "packet.md"
        path.write_text(body_for(packet()), encoding="utf-8")
        resolved, source = self.resolve(packet_file=str(path),
                                        assignment_reader=self.rows_reader([]))
        self.assertEqual("R3-OWNER-LOCAL-ADAPTER-TEST", resolved["packet_id"])
        self.assertEqual(str(path), source)

    def test_explicit_packet_file_rejects_a_stale_supplied_generation(self):
        path = self.repo / "packet.md"
        path.write_text(body_for(packet(assignment_generation=9)),
                        encoding="utf-8")
        with self.assertRaises(lea.AdapterStop) as ctx:
            self.resolve(packet_file=str(path), lease_id=None,
                         assignment_generation=4,
                         assignment_reader=self.rows_reader([]))
        self.assertEqual("ASSIGNMENT_GENERATION_STALE", ctx.exception.code)

    def test_missing_origin_and_no_packet_file_fails_closed(self):
        with mock.patch.object(lea, "origin_url", return_value=""):
            with self.assertRaises(lea.AdapterStop) as ctx:
                self.resolve(assignment_reader=self.rows_reader([]))
        self.assertEqual("ASSIGNMENT_READBACK_UNAVAILABLE", ctx.exception.code)


class LocalExecutorIdentityProvisioningTest(unittest.TestCase):
    """#2770 packet-007: workspace-bound local executor identity.

    The receipt is local Git-metadata capability only: it carries the stable
    ``writer_id + workspace_id`` plus mechanically checkable physical-workspace
    binding facts, never lease/generation, and a copied artifact must not be
    accepted anywhere else.
    """

    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.repo = Path(self.tmp.name) / "ws"
        self.repo.mkdir()
        subprocess.run(["git", "init", "-q", str(self.repo)], check=True)
        subprocess.run(["git", "-C", str(self.repo), "remote", "add", "origin",
                        "https://github.com/skawu/huayan.git"], check=True)

    def _rows(self):
        body = body_for(packet(
            repository="skawu/huayan", pr=2771, assignment_generation=7,
            lease_id="8c7f1e29b4d6503aa891c2f76e4b5d13",
            writer_id=WRITER_ID, workspace_id=WORKSPACE_ID))
        return [{"number": 2771, "body": body}]

    def _reader(self, rows):
        def read(command, context):
            return rows
        return read

    def _never_reads(self):
        def boom(command, context):
            raise AssertionError("assignment readback must not run")
        return boom

    def test_unprovisioned_identity_fails_closed_before_any_readback(self):
        with self.assertRaises(lea.AdapterStop) as ctx:
            lea.resolve_packet(None, repo=self.repo,
                               assignment_reader=self._never_reads())
        self.assertEqual("EXECUTOR_IDENTITY_UNPROVISIONED", ctx.exception.code)
        self.assertEqual(lea.EXIT_EXECUTOR_IDENTITY_UNPROVISIONED,
                         ctx.exception.exit_code)
        self.assertFalse(lea.fence_path(self.repo).exists())

    def test_cli_provisioning_binds_identity_and_a_fresh_read_recovers_it(self):
        buffer = io.StringIO()
        with redirect_stdout(buffer):
            rc = lea.main(["--repo", str(self.repo),
                           "--provision-executor-identity",
                           "--writer-id", WRITER_ID,
                           "--workspace-id", WORKSPACE_ID])
        payload = evidence_from(buffer.getvalue())
        self.assertEqual(0, rc, buffer.getvalue())
        self.assertEqual("EXECUTOR_IDENTITY_PROVISIONED", payload["code"])
        self.assertEqual(WRITER_ID, payload["executor_identity"]["writer_id"])
        # local capability only: still-untracked workspace, no epoch persisted
        status = subprocess.run(
            ["git", "-C", str(self.repo), "status", "--porcelain"],
            capture_output=True, text=True, encoding="utf-8").stdout
        self.assertEqual("", status.strip())
        from agent_governance import workspace_entry as we
        record = json.loads(
            Path(we.identity_path(self.repo)).read_text(encoding="utf-8"))
        self.assertNotIn("lease_id", record)
        self.assertNotIn("assignment_generation", record)
        # a fresh resolution recovers identity and takes the epoch from the packet
        resolved, source = lea.resolve_packet(
            None, repo=self.repo, assignment_reader=self._reader(self._rows()))
        self.assertEqual(WRITER_ID, resolved["writer_id"])
        self.assertEqual(7, resolved["assignment_generation"])
        self.assertEqual("8c7f1e29b4d6503aa891c2f76e4b5d13", resolved["lease_id"])
        self.assertEqual("pr:2771#assignment-generation-7", source)

    def test_copied_receipt_is_rejected_in_another_physical_workspace(self):
        from agent_governance import workspace_entry as we

        we.provision_executor_identity(self.repo, writer_id=WRITER_ID,
                                       workspace_id=WORKSPACE_ID)
        other = Path(self.tmp.name) / "ws-copy"
        other.mkdir()
        subprocess.run(["git", "init", "-q", str(other)], check=True)
        subprocess.run(["git", "-C", str(other), "remote", "add", "origin",
                        "https://github.com/skawu/huayan.git"], check=True)
        shutil.copyfile(we.identity_path(self.repo), we.identity_path(other))
        with self.assertRaises(lea.AdapterStop) as ctx:
            lea.resolve_packet(None, repo=other,
                               assignment_reader=self._never_reads())
        self.assertEqual("EXECUTOR_IDENTITY_MISMATCH", ctx.exception.code)
        self.assertEqual(lea.EXIT_EXECUTOR_IDENTITY_MISMATCH,
                         ctx.exception.exit_code)

    def test_receipt_never_widens_a_partial_explicit_identity(self):
        from agent_governance import workspace_entry as we

        we.provision_executor_identity(self.repo, writer_id=WRITER_ID,
                                       workspace_id=WORKSPACE_ID)
        with self.assertRaises(lea.AdapterStop) as ctx:
            lea.resolve_packet(None, repo=self.repo, writer_id=WRITER_ID,
                               assignment_reader=self._never_reads())
        self.assertEqual(lea.NO_LOCAL_EXECUTION_PACKET, ctx.exception.code)

    def test_provisioning_refuses_while_the_writer_fence_is_held(self):
        lea.acquire_fence(self.repo, None)
        buffer = io.StringIO()
        with redirect_stdout(buffer):
            rc = lea.main(["--repo", str(self.repo),
                           "--provision-executor-identity",
                           "--writer-id", WRITER_ID,
                           "--workspace-id", WORKSPACE_ID])
        payload = evidence_from(buffer.getvalue())
        self.assertEqual(lea.EXIT_FENCE_HELD, rc)
        self.assertEqual(lea.WORKSPACE_FENCE_HELD, payload["code"])
        from agent_governance import workspace_entry as we
        self.assertFalse(Path(we.identity_path(self.repo)).exists())

    def test_reprovisioning_requires_an_explicit_replace(self):
        args = ["--repo", str(self.repo), "--provision-executor-identity",
                "--writer-id", WRITER_ID, "--workspace-id", WORKSPACE_ID]
        with redirect_stdout(io.StringIO()):
            self.assertEqual(0, lea.main(list(args)))
            buffer = io.StringIO()
            with redirect_stdout(buffer):
                rc = lea.main(list(args))
        self.assertEqual(lea.EXIT_EXECUTOR_IDENTITY_INVALID, rc)
        self.assertEqual(lea.EXECUTOR_IDENTITY_INVALID,
                         evidence_from(buffer.getvalue())["code"])
        with redirect_stdout(io.StringIO()):
            self.assertEqual(0, lea.main([*args, "--replace-executor-identity"]))


if __name__ == "__main__":
    unittest.main()
