#!/usr/bin/env python3
"""Deterministic tests for the ONE observable process primitive (#2692).

Covers the frozen acceptance surface plus the review `5185171264` corrections:
F1 Python-child unbuffered behaviour, F2 true mid-flight observability,
F3 Windows/POSIX path+encoding fixtures, F4 serialized shared sink.
"""
from __future__ import annotations

import contextlib
import io
import json
import os
import pathlib
import re
import sys
import tempfile
import threading
import time
import unittest
from pathlib import Path

GOV = Path(__file__).resolve().parents[1]
if str(GOV) not in sys.path:
    sys.path.insert(0, str(GOV))

import validation_runner  # noqa: E402
from agent_governance import observable_process as op  # noqa: E402

PY = sys.executable
# The primitive's canonical END record always carries the ``stalled=`` field
# (``observable_process`` END template); the pattern tracks that exact contract so
# the live-console line integrity check cannot silently drift from the emitter.
CONTROL_RE = re.compile(
    r"^(START step=.*|HEARTBEAT/LIVENESS step=.* elapsed=[0-9.]+s alive=(True|False) "
    r"last_child_output_age=[0-9.]+s|END step=.* rc=-?[0-9]+ duration=[0-9.]+s "
    r"classification=(PASS|FAIL|TIMEOUT|STALLED|FIRST_OUTPUT_TIMEOUT) "
    r"stalled=(True|False))$")


def run(script: str, **kwargs):
    buf = io.StringIO()
    result = op.run_observable([PY, "-c", script], stream=buf, **kwargs)
    return result, buf.getvalue()


def wait_for(buf: io.StringIO, needle: str, deadline_s: float) -> bool:
    end = time.monotonic() + deadline_s
    while time.monotonic() < end:
        if needle in buf.getvalue():
            return True
        time.sleep(0.02)
    return False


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


class MidFlightObservabilityTest(unittest.TestCase):
    """F2: prove output is visible while the child is STILL alive."""

    def test_child_output_observed_mid_flight_before_end(self):
        buf = io.StringIO()
        holder = {}

        def worker():
            holder["result"] = op.run_observable(
                [PY, "-c",
                 "import sys,time\n"
                 "sys.stdout.write('mid-flight-marker\\n'); sys.stdout.flush()\n"
                 "time.sleep(2.0)\n"],
                step_id="midflight", stream=buf, heartbeat_interval=0.2)

        thread = threading.Thread(target=worker, daemon=True)
        thread.start()
        seen = wait_for(buf, "mid-flight-marker", 1.5)
        during = buf.getvalue()
        still_running = thread.is_alive()
        thread.join(timeout=10)
        after = buf.getvalue()

        self.assertTrue(seen, "child output was not visible mid-flight")
        self.assertTrue(still_running, "child already finished; not a mid-flight proof")
        self.assertNotIn("END step=midflight", during)
        self.assertIn("END step=midflight", after)
        self.assertEqual(0, holder["result"].rc)


class PythonUnbufferedTest(unittest.TestCase):
    """F1: bounded, cross-platform unbuffered Python child."""

    def test_python_child_streams_without_explicit_flush(self):
        buf = io.StringIO()
        holder = {}
        # Deterministic: drop any ambient PYTHONUNBUFFERED so injection is exercised.
        clean_env = {k: v for k, v in os.environ.items() if k != op.PYTHON_UNBUFFERED_ENV}

        def worker():
            holder["result"] = op.run_observable(
                [PY, "-c",
                 "import time\n"
                 "print('unbuffered-marker')\n"
                 "time.sleep(1.5)\n"],
                step_id="unbuf", stream=buf, heartbeat_interval=0.2, env=clean_env)

        thread = threading.Thread(target=worker, daemon=True)
        thread.start()
        seen = wait_for(buf, "unbuffered-marker", 1.2)
        alive = thread.is_alive()
        thread.join(timeout=10)
        self.assertTrue(seen, "Python child output stayed buffered (F1 not effective)")
        self.assertTrue(alive)
        self.assertTrue(holder["result"].unbuffered_injected)

    def test_injection_is_python_only_and_caller_env_untouched(self):
        self.assertTrue(op.is_python_interpreter(PY))
        self.assertFalse(op.is_python_interpreter("/bin/echo"))
        self.assertFalse(op.is_python_interpreter(""))

        caller_env = {"KEEP": "1"}
        child_env, injected = op.child_environment([PY, "-c", "pass"], caller_env)
        self.assertTrue(injected)
        self.assertEqual("1", child_env[op.PYTHON_UNBUFFERED_ENV])
        self.assertEqual({"KEEP": "1"}, caller_env)

        untouched, injected2 = op.child_environment(["/bin/echo", "hi"], caller_env)
        self.assertFalse(injected2)
        self.assertIs(untouched, caller_env)

    def test_caller_requested_unbuffered_is_respected(self):
        child_env, injected = op.child_environment([PY, "x.py"], {"PYTHONUNBUFFERED": "1"})
        self.assertFalse(injected)
        self.assertEqual("1", child_env["PYTHONUNBUFFERED"])

    def test_non_python_command_semantics_unchanged(self):
        if os.name == "nt":
            argv = ["cmd", "/c", "echo", "hello"]
        else:
            argv = ["/bin/echo", "hello"]
        buf = io.StringIO()
        result = op.run_observable(argv, step_id="shell", stream=buf, heartbeat_interval=0)
        self.assertFalse(result.unbuffered_injected)
        self.assertEqual(0, result.rc)
        self.assertIn("hello", result.stdout)


class PathEncodingFixtureTest(unittest.TestCase):
    """F3: executable Windows/POSIX cwd/path/encoding fixtures."""

    def test_cwd_with_spaces_and_non_ascii_round_trips(self):
        with tempfile.TemporaryDirectory() as root:
            workdir = pathlib.Path(root) / "tëmp dir 空格"
            workdir.mkdir()
            expected_cwd = os.path.realpath(str(workdir))
            buf = io.StringIO()
            result = op.run_observable(
                [PY, "-c", "import os,sys\nprint(os.getcwd())\nprint(sys.argv[1])\n",
                 str(workdir)],
                step_id="cwd", cwd=workdir, stream=buf, heartbeat_interval=0)
        lines = [l for l in result.stdout.splitlines() if l.strip()]
        self.assertEqual(0, result.rc)
        self.assertEqual(expected_cwd, os.path.realpath(lines[0]))
        self.assertEqual(str(workdir), lines[1].strip())

    def test_pathlib_cwd_and_alternate_separators_resolve_same_dir(self):
        with tempfile.TemporaryDirectory() as root:
            inner = pathlib.Path(root) / "sub" / "inner"
            inner.mkdir(parents=True)
            a, _ = run("import os;print(os.getcwd())", step_id="p1", cwd=inner,
                       heartbeat_interval=0)
            alt = str(inner).replace(os.sep, "/") if os.sep == "\\" else str(inner)
            b, _ = run("import os;print(os.getcwd())", step_id="p2", cwd=alt,
                       heartbeat_interval=0)
        self.assertEqual(os.path.realpath(a.stdout.strip()), os.path.realpath(b.stdout.strip()))
        self.assertEqual(os.path.realpath(str(inner)), os.path.realpath(a.stdout.strip()))

    def test_argv_unicode_and_space_path_round_trip(self):
        with tempfile.TemporaryDirectory() as root:
            target = pathlib.Path(root) / "项目 file with spaces.txt"
            target.write_text("x", encoding="utf-8")
            buf = io.StringIO()
            result = op.run_observable(
                [PY, "-c", "import sys\nprint(sys.argv[1])\n", str(target)],
                step_id="argv", cwd=root, stream=buf, heartbeat_interval=0,
                command_summary="unicode+space argv")
            self.assertEqual(0, result.rc)
            self.assertEqual(str(target), result.stdout.strip().splitlines()[-1])


class OutputVolumeTest(unittest.TestCase):
    def test_high_output_does_not_deadlock_and_tail_is_bounded(self):
        started = time.monotonic()
        result, _ = run(
            "import sys\nsys.stdout.write('x' * 4000000)\nsys.stdout.flush()\n"
            "sys.stderr.write('y' * 2000000)\nsys.stderr.flush()\n",
            step_id="volume", heartbeat_interval=0, tail_limit=4096)
        self.assertEqual(0, result.rc)
        self.assertLess(time.monotonic() - started, 60)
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


class HeartbeatTest(unittest.TestCase):
    def test_silence_emits_liveness_and_is_not_failure(self):
        result, logged = run("import time; time.sleep(1.0)",
                             step_id="silent", heartbeat_interval=0.15)
        self.assertGreaterEqual(result.heartbeat_count, 3)
        self.assertIn("HEARTBEAT/LIVENESS step=silent", logged)
        self.assertIn("last_child_output_age=", logged)
        self.assertIn("alive=", logged)
        self.assertEqual("PASS", result.classification)
        self.assertEqual(0, result.rc)
        self.assertFalse(result.timed_out)


class TimeoutTest(unittest.TestCase):
    def test_explicit_timeout_is_classified_and_ends(self):
        result, logged = run("import time; time.sleep(30)",
                             step_id="slow", timeout=0.5, heartbeat_interval=0.2)
        self.assertTrue(result.timed_out)
        self.assertEqual("TIMEOUT", result.classification)
        self.assertIn("classification=TIMEOUT", logged)
        self.assertIn("END step=slow", logged)


class FirstOutputPhaseTest(unittest.TestCase):
    """#2770 packet-006: bounded first-response liveness vs post-output stall."""

    def test_end_buffered_healthy_child_survives_the_provider_wait(self):
        # An atomic/end-buffered provider response emits nothing until it
        # completes.  A healthy cold wait longer than the post-output budget must
        # not be misclassified as a semantic stall once the caller opted into the
        # bounded first-output phase.
        result, logged = run(
            "import json,time; time.sleep(3.5); print(json.dumps({'ok': 1}))",
            step_id="cold", heartbeat_interval=0.25,
            first_output_limit=10.0, no_progress_limit=3.0)
        self.assertEqual(0, result.rc, logged)
        self.assertEqual(op.CLASSIFICATION_PASS, result.classification)
        self.assertFalse(result.stalled)
        self.assertFalse(result.first_output_timed_out)
        self.assertGreaterEqual(result.heartbeat_count, 1)
        self.assertIn("HEARTBEAT/LIVENESS step=cold", logged)

    def test_child_without_first_output_is_killed_at_the_bounded_deadline(self):
        result, logged = run(
            "import time; time.sleep(30)", step_id="mute",
            heartbeat_interval=0.2, first_output_limit=0.7,
            no_progress_limit=30.0)
        self.assertTrue(result.first_output_timed_out)
        self.assertFalse(result.stalled)
        self.assertEqual(op.CLASSIFICATION_FIRST_OUTPUT_TIMEOUT,
                         result.classification)
        self.assertGreaterEqual(result.first_output_seconds, 0.7)
        self.assertNotEqual(0, result.rc)
        self.assertIn("classification=FIRST_OUTPUT_TIMEOUT", logged)

    def test_post_output_silence_still_fails_closed_after_first_output(self):
        # Once real output began, the strict post-output budget is the detector.
        result, logged = run(
            "import sys,time\n"
            "sys.stdout.write('started\\n'); sys.stdout.flush()\n"
            "time.sleep(30)\n",
            step_id="half", heartbeat_interval=0.2, first_output_limit=10.0,
            no_progress_limit=1.0)
        self.assertTrue(result.stalled)
        self.assertFalse(result.first_output_timed_out)
        self.assertEqual(op.CLASSIFICATION_STALLED, result.classification)

    def test_heartbeats_are_liveness_only_and_never_first_output(self):
        # Synthetic liveness may never be counted as the child's first real
        # output, so a silent child is still killed by the bounded deadline.
        result, logged = run(
            "import time; time.sleep(30)", step_id="liveness",
            heartbeat_interval=0.1, first_output_limit=0.6,
            no_progress_limit=None)
        self.assertGreaterEqual(result.heartbeat_count, 1)
        self.assertTrue(result.first_output_timed_out)
        self.assertEqual(op.CLASSIFICATION_FIRST_OUTPUT_TIMEOUT,
                         result.classification)
        self.assertEqual("", result.stdout)


class ConcurrentSinkTest(unittest.TestCase):
    """F4: stdout/stderr child writers and heartbeat share one serialized sink."""

    def test_interleaved_streams_and_heartbeats_keep_control_lines_intact(self):
        buf = io.StringIO()
        result = op.run_observable(
            [PY, "-c",
             "import sys,threading,time\n"
             "def w(stream, tag):\n"
             "    for i in range(120):\n"
             "        stream.write(f'{tag}-{i}\\n'); stream.flush()\n"
             "t1=threading.Thread(target=w,args=(sys.stdout,'out'))\n"
             "t2=threading.Thread(target=w,args=(sys.stderr,'err'))\n"
             "t1.start(); t2.start(); t1.join(); t2.join()\n"
             "time.sleep(0.3)\n"],
            step_id="conc", stream=buf, heartbeat_interval=0.05)
        logged = buf.getvalue()
        control = [l for l in logged.splitlines()
                   if l.startswith(("START", "HEARTBEAT/LIVENESS", "END"))]
        self.assertTrue(control)
        for line in control:
            self.assertRegex(line, CONTROL_RE)
        self.assertEqual(120, len([l for l in result.stdout.splitlines() if l.startswith("out-")]))
        self.assertEqual(120, len([l for l in result.stderr.splitlines() if l.startswith("err-")]))
        self.assertGreaterEqual(result.heartbeat_count, 1)
        self.assertEqual(0, result.rc)

    def test_line_writer_serializes_concurrent_writers(self):
        sink = io.StringIO()
        writer = op._LineWriter(sink)
        barrier = threading.Barrier(6)

        def child_writer(tag):
            barrier.wait()
            for i in range(120):
                writer.write_child("%s-%d\n" % (tag, i))

        def control_writer():
            barrier.wait()
            for i in range(60):
                writer.write_line("HEARTBEAT/LIVENESS step=unit seq=%d" % i)

        threads = [threading.Thread(target=child_writer, args=("c%d" % k,)) for k in range(5)]
        threads.append(threading.Thread(target=control_writer))
        for t in threads:
            t.start()
        for t in threads:
            t.join(timeout=20)
        lines = [l for l in sink.getvalue().splitlines() if l.strip()]
        body = re.compile(r"^(c[0-4]-\d+|HEARTBEAT/LIVENESS step=unit seq=\d+)$")
        bad = [l for l in lines if not body.match(l)]
        self.assertEqual([], bad[:5])
        self.assertEqual(5 * 120 + 60, len(lines))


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
