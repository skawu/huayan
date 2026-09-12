#!/usr/bin/env python3
"""Deterministic tests for the ONE observable process primitive (#2692)."""
from __future__ import annotations

import contextlib
import io
import json
import os
import sys
import tempfile
import time
import unittest
from pathlib import Path

GOV = Path(__file__).resolve().parents[1]
if str(GOV) not in sys.path:
    sys.path.insert(0, str(GOV))

import validation_runner  # noqa: E402
from agent_governance import observable_process as op  # noqa: E402

PY = sys.executable


def run(script: str, **kwargs):
    buf = io.StringIO()
    result = op.run_observable([PY, "-c", script], stream=buf, **kwargs)
    return result, buf.getvalue()


class StartEndStreamingTest(unittest.TestCase):
    def test_start_stream_end_and_live_order(self):
        result, logged = run(
            "import sys,time\n"
            "sys.stdout.write('first-output\\n'); sys.stdout.flush()\n"
            "time.sleep(0.4)\n"
            "sys.stdout.write('second-output\\n'); sys.stdout.flush()\n",
            step_id="live", heartbeat_interval=0.2)
        self.assertTrue(logged.startswith("START step=live"))
        self.assertIn("END step=live", logged)
        self.assertEqual(0, result.rc)
        self.assertEqual("PASS", result.classification)
        # live: child output is observable BEFORE the process END line
        self.assertLess(logged.index("first-output"), logged.index("END step=live"))
        self.assertIn("second-output", result.stdout)

    def test_utf8_and_invalid_bytes_do_not_raise(self):
        result, _ = run(
            "import sys\n"
            "sys.stdout.buffer.write(b'valid \\xc3\\xa9\\n'); sys.stdout.buffer.flush()\n"
            "sys.stdout.buffer.write(b'invalid \\xff\\xfe\\n'); sys.stdout.buffer.flush()\n",
            step_id="utf8", heartbeat_interval=0)
        self.assertEqual(0, result.rc)
        self.assertIn("valid", result.stdout)
        self.assertIn("invalid", result.stdout)


class HeartbeatTest(unittest.TestCase):
    def test_silence_emits_liveness_and_is_not_failure(self):
        result, logged = run("import time; time.sleep(1.0)",
                             step_id="silent", heartbeat_interval=0.15)
        self.assertGreaterEqual(result.heartbeat_count, 3)
        self.assertIn("HEARTBEAT/LIVENESS step=silent", logged)
        self.assertIn("last_child_output_age=", logged)
        self.assertIn("alive=", logged)
        # silence never becomes hang / failure
        self.assertEqual("PASS", result.classification)
        self.assertEqual(0, result.rc)
        self.assertFalse(result.timed_out)

    def test_heartbeat_reports_child_output_age(self):
        result, logged = run(
            "import sys,time\nsys.stdout.write('early\\n'); sys.stdout.flush()\ntime.sleep(0.6)\n",
            step_id="age", heartbeat_interval=0.15)
        self.assertGreaterEqual(result.heartbeat_count, 2)
        self.assertIn("early", result.stdout)
        self.assertIn("END step=age", logged)


class TimeoutTest(unittest.TestCase):
    def test_explicit_timeout_is_classified_and_ends(self):
        result, logged = run("import time; time.sleep(30)",
                             step_id="slow", timeout=0.5, heartbeat_interval=0.2)
        self.assertTrue(result.timed_out)
        self.assertEqual("TIMEOUT", result.classification)
        self.assertIn("classification=TIMEOUT", logged)
        self.assertIn("END step=slow", logged)


class OutputVolumeTest(unittest.TestCase):
    def test_high_output_does_not_deadlock_and_tail_is_bounded(self):
        started = time.monotonic()
        result, _ = run(
            "import sys\nsys.stdout.write('x' * 4000000)\nsys.stdout.flush()\n"
            "sys.stderr.write('y' * 2000000)\nsys.stderr.flush()\n",
            step_id="volume", heartbeat_interval=0, tail_limit=4096)
        self.assertEqual(0, result.rc)
        self.assertLess(time.monotonic() - started, 60)
        # evidence tail is bounded per stream (stdout + stderr => at most 2*limit + separator)
        self.assertLessEqual(len(result.output_tail), 2 * 4096 + 8)
        self.assertLessEqual(len(result.stdout), 4000000)
        self.assertLessEqual(len(result.stderr), 2000000)

    def test_failure_tail_preserved_for_evidence(self):
        result, _ = run(
            "import sys\n"
            "sys.stdout.write('out-tail-marker\\n'); sys.stdout.flush()\n"
            "sys.stderr.write('err-tail-marker\\n'); sys.stderr.flush()\n"
            "sys.exit(3)\n",
            step_id="fail", heartbeat_interval=0)
        self.assertEqual(3, result.rc)
        self.assertEqual("FAIL", result.classification)
        self.assertIn("out-tail-marker", result.output_tail)
        self.assertIn("err-tail-marker", result.output_tail)


class ValidationRunnerConsumptionTest(unittest.TestCase):
    def test_run_plan_uses_observable_primitive_with_heartbeat(self):
        plan = {"checks": [{"id": "silent-check",
                            "cmd": [PY, "-c", "import time; time.sleep(0.8)"]}]}
        buf = io.StringIO()
        with tempfile.TemporaryDirectory() as ws:
            report = validation_runner.run_plan(plan, ws, heartbeat_interval=0.15,
                                                stream=buf)
        logged = buf.getvalue()
        self.assertTrue(report["ok"], report)
        self.assertIn("START step=", logged)
        self.assertIn("HEARTBEAT/LIVENESS", logged)
        self.assertIn("END step=", logged)

    def test_injected_runner_contract_unchanged(self):
        calls = []

        def fake(cmd, cwd):
            calls.append((cmd, cwd))
            return 0, "ok", ""

        plan = {"checks": [{"id": "c1", "cmd": ["true"]}]}
        with tempfile.TemporaryDirectory() as ws:
            report = validation_runner.run_plan(plan, ws, fake)
        self.assertEqual(1, len(calls))
        self.assertTrue(report["ok"])

    def test_cli_heartbeat_flag_is_effective(self):
        plan = {"checks": [{"id": "cli-check",
                            "cmd": [PY, "-c", "import time; time.sleep(2.2)"]}]}
        with tempfile.TemporaryDirectory() as ws:
            plan_path = Path(ws) / "plan.json"
            plan_path.write_text(json.dumps(plan), encoding="utf-8")
            buf = io.StringIO()
            with contextlib.redirect_stdout(buf):
                rc = validation_runner.main(["--plan", str(plan_path),
                                             "--workspace", ws, "--heartbeat", "1"])
        logged = buf.getvalue()
        self.assertEqual(0, rc)
        self.assertIn("HEARTBEAT/LIVENESS", logged)
        self.assertIn("CHECK cli-check PASS", logged)


if __name__ == "__main__":
    unittest.main()
