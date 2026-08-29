"""Focused tests: V3 canonical carriers (#2372 frozen) -- #2399.

Covers the frozen presence semantics (ABSENT / VALID / PRESENT_INVALID /
DUPLICATE), the complete required identity keys (missing key => PRESENT_INVALID,
NEVER VALID), the ACTIVE correction-authority complete-binding rule, and the
separation of legacy readers from V3 authority.
"""
from __future__ import annotations

import json
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from agent_governance import carriers as C  # noqa: E402


def _od_payload(**overrides):
    payload = {
        "schema_version": 1,
        "work_goal_id": "WG-1",
        "issue": 1,
        "package_id": "PKG-1",
        "state": "ready",
        "priority": "P0",
        "queue_order": 1,
        "executor_profile": "local-senior-dev",
        "route": "governance.agent-assets",
        "dependencies": {"issues": [], "prs": []},
        "base_policy": "remote-main-at-claim",
        "owner_gate": "approved",
        "max_rounds": 1,
        "current_round": 1,
        "dispatch_epoch": "epoch-1",
        "planned_exit": "completed",
    }
    payload.update(overrides)
    return payload


def _dr_payload(**overrides):
    payload = {
        "schema_version": 1,
        "work_goal_id": "WG-1",
        "issue": 1,
        "dispatch_epoch": "epoch-1",
        "agent_id": "agent-a",
        "claim_id": "claim-1",
        "lifecycle": "claimed",
        "last_progress_at": "2026-08-29T00:00:00+00:00",
        "active_branch": None,
        "active_pr": None,
        "head_sha": None,
        "dispatch_suppression": "none",
        "suppression_reason": None,
        "no_op_count": 0,
        "no_op_fingerprint": None,
        "result_state": "active",
    }
    payload.update(overrides)
    return payload


def _ca_payload(**overrides):
    payload = {
        "schema_version": 1,
        "work_goal_id": "WG-1",
        "issue": 1,
        "dispatch_epoch": "epoch-1",
        "correction_round": 2,
        "canonical_branch": "chore/agent-assets-1",
        "pr": 10,
        "reviewed_head": "a" * 40,
        "authority_state": "active",
        "published_from_review": "review-1",
        "supersedes_authority_id": None,
        "issued_at": "2026-08-29T00:00:00+00:00",
    }
    payload.update(overrides)
    return payload


def _body_with(marker: str, payload: dict) -> str:
    block = (marker + "\n```json\n"
             + json.dumps(payload, ensure_ascii=False, indent=2) + "\n```")
    return "prose\n\n" + block + "\n\ntrailer"


class OwnerDispatchClassificationTest(unittest.TestCase):
    def test_absent(self):
        cls = C.classify_carrier("no marker here",
                                 C.OWNER_DISPATCH_MARKER, "owner-dispatch")
        self.assertEqual(cls.state, "ABSENT")
        self.assertFalse(cls.hard_block)

    def test_valid_full_identity(self):
        cls = C.classify_carrier(
            _body_with(C.OWNER_DISPATCH_MARKER, _od_payload()),
            C.OWNER_DISPATCH_MARKER, "owner-dispatch")
        self.assertEqual(cls.state, "VALID")
        self.assertEqual(cls.payload["dispatch_epoch"], "epoch-1")
        self.assertTrue(cls.fingerprint)

    def test_missing_required_key_is_present_invalid_never_valid(self):
        # PR #2398 review blocker 3: an incomplete legacy payload must never
        # classify as VALID.
        for missing in ("issue", "dispatch_epoch", "current_round", "route",
                        "max_rounds", "planned_exit"):
            payload = _od_payload()
            payload.pop(missing)
            cls = C.classify_carrier(
                _body_with(C.OWNER_DISPATCH_MARKER, payload),
                C.OWNER_DISPATCH_MARKER, "owner-dispatch")
            self.assertEqual(cls.state, "PRESENT_INVALID", msg=missing)
            self.assertTrue(cls.hard_block)

    def test_schema_version_optional_is_frozen_violation(self):
        payload = _od_payload()
        payload.pop("schema_version")
        cls = C.classify_carrier(
            _body_with(C.OWNER_DISPATCH_MARKER, payload),
            C.OWNER_DISPATCH_MARKER, "owner-dispatch")
        self.assertEqual(cls.state, "PRESENT_INVALID")

    def test_invalid_state_enum(self):
        cls = C.classify_carrier(
            _body_with(C.OWNER_DISPATCH_MARKER, _od_payload(state="arbitrary")),
            C.OWNER_DISPATCH_MARKER, "owner-dispatch")
        self.assertEqual(cls.state, "PRESENT_INVALID")

    def test_duplicate_marker_hard_block(self):
        block = _body_with(C.OWNER_DISPATCH_MARKER, _od_payload())
        cls = C.classify_carrier(block + "\n" + block,
                                 C.OWNER_DISPATCH_MARKER, "owner-dispatch")
        self.assertEqual(cls.state, "DUPLICATE")
        self.assertTrue(cls.hard_block)

    def test_present_invalid_json_payload(self):
        body = C.OWNER_DISPATCH_MARKER + "\n```json\n{not json}\n```"
        cls = C.classify_carrier(body, C.OWNER_DISPATCH_MARKER, "owner-dispatch")
        self.assertEqual(cls.state, "PRESENT_INVALID")


class DeveloperRuntimeClassificationTest(unittest.TestCase):
    def test_valid(self):
        cls = C.classify_carrier(
            _body_with(C.DEVELOPER_RUNTIME_MARKER, _dr_payload()),
            C.DEVELOPER_RUNTIME_MARKER, "developer-runtime")
        self.assertEqual(cls.state, "VALID")

    def test_missing_key_present_invalid(self):
        payload = _dr_payload()
        payload.pop("agent_id")
        cls = C.classify_carrier(
            _body_with(C.DEVELOPER_RUNTIME_MARKER, payload),
            C.DEVELOPER_RUNTIME_MARKER, "developer-runtime")
        self.assertEqual(cls.state, "PRESENT_INVALID")

    def test_invalid_lifecycle(self):
        cls = C.classify_carrier(
            _body_with(C.DEVELOPER_RUNTIME_MARKER,
                       _dr_payload(lifecycle="done")),
            C.DEVELOPER_RUNTIME_MARKER, "developer-runtime")
        self.assertEqual(cls.state, "PRESENT_INVALID")

    def test_invalid_suppression(self):
        cls = C.classify_carrier(
            _body_with(C.DEVELOPER_RUNTIME_MARKER,
                       _dr_payload(dispatch_suppression="maybe")),
            C.DEVELOPER_RUNTIME_MARKER, "developer-runtime")
        self.assertEqual(cls.state, "PRESENT_INVALID")


class CorrectionAuthorityClassificationTest(unittest.TestCase):
    def test_valid_active(self):
        cls = C.classify_carrier(
            _body_with(C.CORRECTION_AUTHORITY_MARKER, _ca_payload()),
            C.CORRECTION_AUTHORITY_MARKER, "correction-authority")
        self.assertEqual(cls.state, "VALID")

    def test_active_with_null_binding_is_present_invalid(self):
        # PR #2398 review blocker 4: null/missing binding on an ACTIVE
        # authority can never be tolerated.
        for null_key in ("dispatch_epoch", "pr", "reviewed_head",
                         "canonical_branch", "correction_round"):
            payload = _ca_payload(**{null_key: None})
            cls = C.classify_carrier(
                _body_with(C.CORRECTION_AUTHORITY_MARKER, payload),
                C.CORRECTION_AUTHORITY_MARKER, "correction-authority")
            self.assertEqual(cls.state, "PRESENT_INVALID", msg=null_key)

    def test_superseded_may_carry_null_binding(self):
        payload = _ca_payload(authority_state="superseded", pr=None)
        cls = C.classify_carrier(
            _body_with(C.CORRECTION_AUTHORITY_MARKER, payload),
            C.CORRECTION_AUTHORITY_MARKER, "correction-authority")
        self.assertEqual(cls.state, "VALID")


class LegacyReaderSeparationTest(unittest.TestCase):
    def test_legacy_payload_is_not_a_v3_carrier(self):
        # A legacy huayan-execution:v1 marker does NOT classify as any V3
        # carrier and its payload never gains V3 authority.
        legacy = _body_with(C.LEGACY_EXECUTION_MARKER,
                            {"huayan_execution": {"state": "ready"}})
        for marker, kind in ((C.OWNER_DISPATCH_MARKER, "owner-dispatch"),
                             (C.DEVELOPER_RUNTIME_MARKER, "developer-runtime"),
                             (C.CORRECTION_AUTHORITY_MARKER,
                              "correction-authority")):
            cls = C.classify_carrier(legacy, marker, kind)
            self.assertEqual(cls.state, "ABSENT", msg=kind)

    def test_legacy_readers_return_plain_dicts(self):
        exec_body = _body_with(
            C.LEGACY_EXECUTION_MARKER,
            {"huayan_execution": {"state": "ready", "package_id": "P"}})
        exec_payload = C.read_legacy_execution_package(exec_body)
        self.assertEqual(exec_payload["state"], "ready")
        ready_body = _body_with(
            C.LEGACY_READY_PUBLICATION_MARKER,
            {"schema_version": 1, "kind": "ready-publication",
             "issue": 1, "ready_epoch": "epoch-9"})
        receipt = C.read_legacy_ready_publication(ready_body)
        self.assertEqual(receipt["ready_epoch"], "epoch-9")

    def test_upsert_roundtrip_and_fingerprint_stability(self):
        payload = _od_payload()
        body = _body_with(C.OWNER_DISPATCH_MARKER, payload)
        cls1 = C.classify_carrier(body, C.OWNER_DISPATCH_MARKER, "owner-dispatch")
        updated = dict(payload, state="blocked")
        body2 = C.upsert_carrier_block(body, C.OWNER_DISPATCH_MARKER,
                                       "owner-dispatch", updated)
        cls2 = C.classify_carrier(body2, C.OWNER_DISPATCH_MARKER,
                                  "owner-dispatch")
        self.assertEqual(cls2.state, "VALID")
        self.assertEqual(cls2.payload["state"], "blocked")
        self.assertNotEqual(cls1.fingerprint, cls2.fingerprint)
        # Roundtrip fingerprint stability for identical payloads.
        cls3 = C.classify_carrier(
            _body_with(C.OWNER_DISPATCH_MARKER, payload),
            C.OWNER_DISPATCH_MARKER, "owner-dispatch")
        self.assertEqual(cls1.fingerprint, cls3.fingerprint)


if __name__ == "__main__":
    unittest.main()
