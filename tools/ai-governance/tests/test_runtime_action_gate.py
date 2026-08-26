#!/usr/bin/env python3
"""Tests for the Runtime Action Gate (Issue #2294, Work Goal AI-HARDEN-WORKSTATE-GATE-01).

Covers the frozen 10-case acceptance matrix from Issue #2294 §9 plus the unified
entry point fail-closed behavior. These are pure-function tests: no temp fixture,
no network, no bytecode (run with ``python -B``).
"""
from __future__ import annotations

import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from agent_governance.runtime_gate import (  # noqa: E402
    GATE100,
    GATE101,
    GATE102,
    GATE103,
    GATE111,
    GATE112,
    GATE121,
    GATE122,
    GATE123,
    GATE131,
    WorkState,
    ActionRequest,
    resolve_runtime_gate,
)


def _wg(**overrides) -> WorkState:
    base = dict(
        work_goal_id="WG-A",
        carrier_issue="1000",
        route_id="governance.agent-assets",
        executor_id="agent-1",
        status="active",
        rounds_used=0,
        max_rounds=5,
        convergence_required=False,
        active_branch="",
        active_pr="",
        scope_fingerprint="fp-a",
    )
    base.update(overrides)
    return WorkState(**base)


def _req(action: str, **overrides) -> ActionRequest:
    base = dict(
        action=action,
        target_issue="1000",
        target_work_goal="WG-A",
        target_pr="",
        target_branch="",
    )
    base.update(overrides)
    return ActionRequest(**base)


class DispatchRoundGateTest(unittest.TestCase):
    """10-case matrix items 1, 2, 3 + executable-state guard."""

    def test_case1_normal_atomic_round_lt_max_allow(self) -> None:
        # Case 1: normal atomic task / round < max -> ALLOW dispatch.
        receipt = resolve_runtime_gate(_wg(rounds_used=1, max_rounds=5), _req("dispatch-round"))
        self.assertTrue(receipt.allow)
        self.assertEqual(receipt.code, "ALLOW")

    def test_case2_round_eq_max_no_convergence_block(self) -> None:
        # Case 2: round = max, no convergence -> BLOCK (GATE101).
        receipt = resolve_runtime_gate(
            _wg(rounds_used=5, max_rounds=5, convergence_required=True), _req("dispatch-round")
        )
        self.assertFalse(receipt.allow)
        self.assertEqual(receipt.code, GATE101)

    def test_case3_successor_same_goal_reset_block(self) -> None:
        # Case 3: successor same work_goal attempts reset via different carrier -> BLOCK (GATE102).
        receipt = resolve_runtime_gate(
            _wg(rounds_used=1, max_rounds=5), _req("dispatch-round", target_issue="2000")
        )
        self.assertFalse(receipt.allow)
        self.assertEqual(receipt.code, GATE102)

    def test_dispatch_non_executable_status_block(self) -> None:
        # Guard: Work Goal not in executable state -> BLOCK (GATE103).
        receipt = resolve_runtime_gate(_wg(status="completed"), _req("dispatch-round"))
        self.assertFalse(receipt.allow)
        self.assertEqual(receipt.code, GATE103)


class SwitchWorkGateTest(unittest.TestCase):
    """10-case matrix items 4, 5 + malformed guard."""

    def test_case4_active_wg_switch_unrelated_block(self) -> None:
        # Case 4: active WG-A -> switch unrelated WG-B -> BLOCK (GATE111).
        receipt = resolve_runtime_gate(
            _wg(status="active"), _req("switch-work", target_work_goal="WG-B")
        )
        self.assertFalse(receipt.allow)
        self.assertEqual(receipt.code, GATE111)

    def test_case5_deferred_completed_switch_allow(self) -> None:
        # Case 5: WG-A deferred/completed -> switch WG-B -> ALLOW.
        for status in ("deferred", "completed", "partial", "blocked", "needs-decision", "superseded"):
            with self.subTest(status=status):
                receipt = resolve_runtime_gate(
                    _wg(status=status), _req("switch-work", target_work_goal="WG-B")
                )
                self.assertTrue(receipt.allow, status)

    def test_switch_same_goal_allow(self) -> None:
        # Switching to the current Work Goal is not a switch -> ALLOW.
        receipt = resolve_runtime_gate(_wg(), _req("switch-work", target_work_goal="WG-A"))
        self.assertTrue(receipt.allow)

    def test_switch_unknown_target_block(self) -> None:
        # Malformed/empty target -> BLOCK (GATE112).
        receipt = resolve_runtime_gate(_wg(), _req("switch-work", target_work_goal=""))
        self.assertFalse(receipt.allow)
        self.assertEqual(receipt.code, GATE112)


class BranchPrGateTest(unittest.TestCase):
    """10-case matrix items 6, 7, 8."""

    def test_case6_existing_branch_create_replacement_block(self) -> None:
        # Case 6: existing active branch -> create replacement branch -> BLOCK (GATE121).
        receipt = resolve_runtime_gate(
            _wg(active_branch="chore/wg-a"), _req("create-branch")
        )
        self.assertFalse(receipt.allow)
        self.assertEqual(receipt.code, GATE121)

    def test_case7_existing_open_pr_create_second_block(self) -> None:
        # Case 7: existing open PR -> create second PR -> BLOCK (GATE122).
        receipt = resolve_runtime_gate(_wg(active_pr="123"), _req("create-pr"))
        self.assertFalse(receipt.allow)
        self.assertEqual(receipt.code, GATE122)

    def test_case8_correction_on_existing_branch_pr_allow(self) -> None:
        # Case 8: correction on existing branch/PR -> ALLOW (reuse, no new branch/PR).
        allow_branch = resolve_runtime_gate(
            _wg(active_branch="chore/wg-a", active_pr="123"), _req("create-branch", target_branch="chore/wg-a")
        )
        # Correction reuses the existing branch; the create-branch gate sees the
        # existing branch as already present, but for a correction the allowed
        # path is to reuse -- so a plain re-create of the SAME branch is allowed.
        self.assertTrue(allow_branch.allow)
        allow_pr = resolve_runtime_gate(
            _wg(active_branch="chore/wg-a", active_pr="123"), _req("create-pr", target_pr="123")
        )
        self.assertTrue(allow_pr.allow)

    def test_create_branch_wrong_carrier_block(self) -> None:
        # Malformed target carrier -> BLOCK (GATE123).
        receipt = resolve_runtime_gate(
            _wg(), _req("create-branch", target_issue="9999")
        )
        self.assertFalse(receipt.allow)
        self.assertEqual(receipt.code, GATE123)


class ScopeMutationGateTest(unittest.TestCase):
    """10-case matrix items 9, 10."""

    def test_case9_unrelated_scope_mutation_block(self) -> None:
        # Case 9: unrelated scope mutation -> BLOCK (GATE131).
        receipt = resolve_runtime_gate(
            _wg(), _req("scope-mutation", target_work_goal="WG-B")
        )
        self.assertFalse(receipt.allow)
        self.assertEqual(receipt.code, GATE131)

    def test_case10_direct_dod_blocker_allow(self) -> None:
        # Case 10: direct DoD blocker minimal mutation -> ALLOW.
        receipt = resolve_runtime_gate(_wg(), _req("scope-mutation", target_work_goal="WG-A"))
        self.assertTrue(receipt.allow)


class UnifiedEntryFailClosedTest(unittest.TestCase):
    """Unified entry point fail-closed behavior (Issue #2294 §5)."""

    def test_unknown_action_block_gate100(self) -> None:
        receipt = resolve_runtime_gate(_wg(), _req("unknown-action"))
        self.assertFalse(receipt.allow)
        self.assertEqual(receipt.code, GATE100)

    def test_receipt_has_ordered_decisions(self) -> None:
        receipt = resolve_runtime_gate(_wg(rounds_used=5, max_rounds=5), _req("dispatch-round"))
        self.assertEqual(len(receipt.decisions), 1)
        self.assertFalse(receipt.decisions[0].ok)

    def test_allow_receipt_is_deterministic(self) -> None:
        r1 = resolve_runtime_gate(_wg(), _req("dispatch-round"))
        r2 = resolve_runtime_gate(_wg(), _req("dispatch-round"))
        self.assertEqual(r1.as_dict(), r2.as_dict())
        self.assertTrue(r1.allow)


if __name__ == "__main__":
    unittest.main(verbosity=2)
