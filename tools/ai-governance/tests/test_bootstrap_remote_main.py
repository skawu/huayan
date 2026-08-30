"""Focused tests for the stable V2.x remote-main bootstrap."""
from __future__ import annotations

import json
import subprocess
import sys
from pathlib import Path
import unittest
from unittest import mock

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import bootstrap_remote_main as brm


def actuator(**overrides):
    value = {
        "schema_version": 1,
        "kind": "owner-admission-actuator",
        "state": "authorized",
        "action": "prepare-ready-v2",
        "issue": 100,
        "work_goal_id": "WG-100",
        "priority": "P1",
        "queue_order": 50,
        "project_number": 2,
    }
    value.update(overrides)
    return value


def comment(payload):
    return {
        "body": (
            brm.ACTUATOR_MARKER
            + "\n```json\n"
            + json.dumps(payload)
            + "\n```"
        )
    }


def execution_body(work_goal_id="WG-100", state="defined", ready_epoch=None):
    execution = {
        "huayan_execution": {
            "schema_version": 1,
            "kind": "execution-package",
            "package_id": "PKG-100",
            "work_goal_id": work_goal_id,
            "state": state,
        }
    }
    body = (
        brm.EXECUTION_MARKER
        + "\n```json\n"
        + json.dumps(execution)
        + "\n```\n"
    )
    if ready_epoch is not None:
        receipt = {
            "schema_version": 1,
            "kind": "ready-publication",
            "issue": 100,
            "work_goal_id": work_goal_id,
            "ready_epoch": ready_epoch,
        }
        body += (
            brm.READY_MARKER
            + "\n```json\n"
            + json.dumps(receipt)
            + "\n```\n"
        )
    return body


def active_carrier():
    return {
        "state": "open",
        "body": "Kind: production-control-carrier\nState: active\n",
    }


class ActuatorLifecycleTest(unittest.TestCase):

    def test_known_lifecycle_states_are_valid(self):
        for state in ("authorized", "deferred", "consumed", "cancelled", "superseded"):
            with self.subTest(state=state):
                record = brm._validate_actuator(actuator(state=state))
                self.assertEqual(record["state"], state)

    def test_unknown_lifecycle_state_fails_closed(self):
        with self.assertRaisesRegex(brm.BootstrapError, "state invalid"):
            brm._validate_actuator(actuator(state="paused"))

    def test_closed_control_carrier_fails_closed(self):
        with mock.patch.object(brm, "_gh_json", return_value={
            "state": "closed",
            "body": "Kind: production-control-carrier\nState: active\n",
        }):
            with self.assertRaisesRegex(brm.BootstrapError, "is not OPEN"):
                brm._validate_control_carrier(Path("."))

    def test_untyped_control_carrier_fails_closed(self):
        with mock.patch.object(brm, "_gh_json", return_value={
            "state": "open", "body": "State: active\n"
        }):
            with self.assertRaisesRegex(brm.BootstrapError, "not active/typed"):
                brm._validate_control_carrier(Path("."))

    def test_discovery_skips_inactive_and_returns_authorized(self):
        comments = [
            comment(actuator(issue=101, work_goal_id="WG-101", state="deferred")),
            comment(actuator(issue=102, work_goal_id="WG-102", state="authorized")),
        ]

        def fake_gh(_root, endpoint):
            if endpoint.endswith(f"/issues/{brm.CONTROL_ISSUE}"):
                return active_carrier()
            issue = int(endpoint.rsplit("/", 1)[-1])
            return {"state": "open", "body": f"Work Goal ID: WG-{issue}"}

        with mock.patch.object(brm, "_paged_issue_comments", return_value=comments), \
                mock.patch.object(brm, "_gh_json", side_effect=fake_gh):
            records = brm.discover_owner_actuators(Path("."))

        self.assertEqual([r["issue"] for r in records], [102])

    def test_duplicate_authorized_actuator_fails_closed(self):
        comments = [comment(actuator()), comment(actuator())]

        def fake_gh(_root, endpoint):
            if endpoint.endswith(f"/issues/{brm.CONTROL_ISSUE}"):
                return active_carrier()
            return {"state": "open", "body": "Work Goal ID: WG-100"}

        with mock.patch.object(brm, "_paged_issue_comments", return_value=comments), \
                mock.patch.object(brm, "_gh_json", side_effect=fake_gh):
            with self.assertRaisesRegex(brm.BootstrapError, "duplicate authorized"):
                brm.discover_owner_actuators(Path("."))


class ActuatorConsumptionTest(unittest.TestCase):

    def test_ready_prep_block_is_task_local(self):
        payload = {
            "ok": False,
            "code": "READY-PREP-BLOCK",
            "issue": 100,
            "reason": "missing Project option",
        }
        proc = subprocess.CompletedProcess(
            args=["python"], returncode=1,
            stdout=json.dumps(payload), stderr="")
        with mock.patch.object(
                brm, "_gh_json",
                return_value={"state": "open", "body": execution_body()}), \
                mock.patch.object(brm, "_run", return_value=proc):
            with self.assertRaises(brm.ActuatorTaskBlocked) as ctx:
                brm._consume_one_actuator(Path("."), actuator())
        self.assertEqual(ctx.exception.issue, 100)
        self.assertIn("missing Project option", ctx.exception.reason)

    def test_stale_work_goal_blocks_before_ready_mutation(self):
        with mock.patch.object(
                brm, "_gh_json",
                return_value={
                    "state": "open",
                    "body": execution_body(work_goal_id="WG-NEW"),
                }), \
                mock.patch.object(brm, "_run") as run:
            with self.assertRaises(brm.ActuatorTaskBlocked) as ctx:
                brm._consume_one_actuator(Path("."), actuator())
        self.assertIn("stale", ctx.exception.reason)
        run.assert_not_called()

    def test_malformed_target_contract_is_task_local_before_mutation(self):
        with mock.patch.object(
                brm, "_gh_json",
                return_value={
                    "state": "open",
                    "body": brm.EXECUTION_MARKER + "\n```json\n{broken\n```",
                }), \
                mock.patch.object(brm, "_run") as run:
            with self.assertRaises(brm.ActuatorTaskBlocked) as ctx:
                brm._consume_one_actuator(Path("."), actuator())
        self.assertIn("target execution contract invalid", ctx.exception.reason)
        run.assert_not_called()

    def test_ready0_requires_same_work_goal_and_receipt_after_mutation(self):
        ready_epoch = "epoch-100"
        proc = subprocess.CompletedProcess(
            args=["python"], returncode=0,
            stdout=json.dumps({
                "ok": True,
                "code": "READY0",
                "issue": 100,
                "ready_epoch": ready_epoch,
            }), stderr="")
        snapshots = [
            {"state": "open", "body": execution_body()},
            {"state": "open", "body": execution_body(
                state="ready", ready_epoch=ready_epoch)},
        ]
        with mock.patch.object(brm, "_gh_json", side_effect=snapshots), \
                mock.patch.object(brm, "_run", return_value=proc):
            result = brm._consume_one_actuator(Path("."), actuator())
        self.assertEqual(result["code"], "READY0")

    def test_control_plane_continues_to_next_actuator_after_local_block(self):
        first = actuator(issue=100, work_goal_id="WG-100", priority="P0")
        second = actuator(issue=101, work_goal_id="WG-101", priority="P1")
        with mock.patch.object(
                brm, "_probe_ready",
                side_effect=[
                    (False, "clean-exit: no eligible ready Package\n"),
                    (True, "selected package: SECOND\n"),
                ]), \
                mock.patch.object(
                    brm, "discover_owner_actuators", return_value=[first, second]), \
                mock.patch.object(
                    brm, "_consume_one_actuator",
                    side_effect=[
                        brm.ActuatorTaskBlocked(100, "task local"),
                        {"ok": True, "code": "READY0"},
                    ]) as consume:
            rc = brm.run_remote_control_plane(Path("."), None, no_claim=True)
        self.assertEqual(rc, 0)
        self.assertEqual(consume.call_count, 2)

    def test_all_local_blocks_clean_exit_without_global_failure(self):
        only = actuator(issue=100, work_goal_id="WG-100")
        with mock.patch.object(
                brm, "_probe_ready",
                return_value=(False, "clean-exit: no eligible ready Package\n")), \
                mock.patch.object(brm, "discover_owner_actuators", return_value=[only]), \
                mock.patch.object(
                    brm, "_consume_one_actuator",
                    side_effect=brm.ActuatorTaskBlocked(100, "task local")):
            rc = brm.run_remote_control_plane(Path("."), None, no_claim=True)
        self.assertEqual(rc, 0)


if __name__ == "__main__":
    unittest.main()
