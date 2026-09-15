#!/usr/bin/env python3
"""Contract tests for the current Human Owner <3s observability rule."""
from __future__ import annotations

import io
import math
import sys
import unittest
from pathlib import Path

GOV = Path(__file__).resolve().parents[1]
if str(GOV) not in sys.path:
    sys.path.insert(0, str(GOV))

import validation_runner  # noqa: E402
from agent_governance import observable_process as op  # noqa: E402


class ObservableProgressContractTest(unittest.TestCase):
    def test_default_heartbeat_is_positive_finite_and_below_three_seconds(self):
        self.assertTrue(math.isfinite(op.DEFAULT_HEARTBEAT_SECONDS))
        self.assertGreater(op.DEFAULT_HEARTBEAT_SECONDS, 0.0)
        self.assertLess(op.DEFAULT_HEARTBEAT_SECONDS, op.MAX_HEARTBEAT_SECONDS)
        self.assertEqual(3.0, op.MAX_HEARTBEAT_SECONDS)

    def test_three_second_or_slower_heartbeat_is_rejected_before_spawn(self):
        for interval in (3.0, 15.0):
            with self.subTest(interval=interval):
                with self.assertRaisesRegex(ValueError, "heartbeat_interval must be < 3 seconds"):
                    op.run_observable(
                        [sys.executable, "-c", "raise SystemExit('must-not-run')"],
                        step_id="reject-slow-heartbeat",
                        heartbeat_interval=interval,
                        stream=io.StringIO(),
                    )

    def test_non_finite_heartbeat_is_rejected_before_spawn(self):
        for interval in (float("nan"), float("inf"), float("-inf")):
            with self.subTest(interval=interval):
                with self.assertRaisesRegex(ValueError, "heartbeat_interval must be finite"):
                    op.run_observable(
                        [sys.executable, "-c", "raise SystemExit('must-not-run')"],
                        step_id="reject-non-finite-heartbeat",
                        heartbeat_interval=interval,
                        stream=io.StringIO(),
                    )

    def test_validation_runner_rejects_slow_cli_override_before_plan_read(self):
        for value in ("3", "15", "nan", "inf"):
            with self.subTest(value=value):
                with self.assertRaises(SystemExit) as caught:
                    validation_runner.main([
                        "--plan", "definitely-not-read.json",
                        "--workspace", ".",
                        "--heartbeat", value,
                    ])
                self.assertEqual(2, caught.exception.code)


if __name__ == "__main__":
    unittest.main()
