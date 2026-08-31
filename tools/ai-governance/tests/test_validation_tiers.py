#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Focused Q17 tests: risk-proportional tiers, escalation, correction scope,
already-covered reuse, heartbeat/progress formatting, no fake ETA."""
from __future__ import annotations

import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import validation_runner as runner  # noqa: E402
import validation_tiers as vt  # noqa: E402


class TierVocabularyTest(unittest.TestCase):
    def test_exact_vocabulary(self):
        self.assertEqual(vt.EXECUTION_TIERS,
                         ("focused", "impacted-profile",
                          "full-profile", "production-acceptance"))

    def test_default_atomic_path_is_focused_then_impacted(self):
        self.assertEqual(vt.DEFAULT_ATOMIC_PATH,
                         ("focused", "impacted-profile"))
        self.assertEqual(vt.select_tiers(),
                         ("focused", "impacted-profile"))

    def test_unknown_tier_rejected(self):
        with self.assertRaises(vt.ValidationError):
            vt._validate_tiers(("focused", "everything"))


class EscalationTest(unittest.TestCase):
    def test_no_trigger_never_escalates(self):
        # "for safety" is not a trigger
        self.assertEqual(vt.select_tiers(), ("focused", "impacted-profile"))

    def test_each_explicit_trigger_escalates(self):
        for trigger in vt.FULL_ESCALATION_TRIGGERS:
            with self.subTest(trigger=trigger):
                tiers = vt.select_tiers(triggers=(trigger,))
                self.assertIn("full-profile", tiers)

    def test_hard_cutover_maps_to_two_triggers(self):
        tiers = vt.select_tiers_for_task(is_hard_cutover=True)
        self.assertEqual(tiers, ("focused", "impacted-profile", "full-profile"))

    def test_release_final_gate_escalates(self):
        tiers = vt.select_tiers_for_task(is_release_final_gate=True)
        self.assertIn("full-profile", tiers)

    def test_production_acceptance_is_explicit_only(self):
        tiers = vt.select_tiers_for_task(production_acceptance=True)
        self.assertIn("production-acceptance", tiers)
        self.assertNotIn("production-acceptance", vt.select_tiers())

    def test_dod_requires_full_escalates(self):
        self.assertIn("full-profile",
                      vt.select_tiers(dod_requires_full=True))

    def test_evidence_gap_escalates(self):
        self.assertIn("full-profile", vt.select_tiers(evidence_gap=True))

    def test_unknown_trigger_fails_closed(self):
        with self.assertRaises(vt.ValidationError):
            vt.select_tiers(triggers=("just-in-case",))


class CorrectionScopeTest(unittest.TestCase):
    def test_correction_defaults_to_affected_plus_dependencies(self):
        scope = vt.correction_scope(affected_checks=("check_a",),
                                    dependency_checks=("check_b",))
        self.assertEqual(scope, ("check_a", "check_b"))
        self.assertNotIn("full-profile", scope)

    def test_correction_full_only_via_trigger(self):
        scope = vt.correction_scope(affected_checks=("a",),
                                    triggers=("hard-cutover",))
        self.assertIn("full-profile", scope)

    def test_correction_evidence_gap_escalates(self):
        scope = vt.correction_scope(affected_checks=("a",), evidence_gap=True)
        self.assertIn("full-profile", scope)

    def test_dedup_between_affected_and_dependencies(self):
        scope = vt.correction_scope(affected_checks=("a",),
                                    dependency_checks=("a", "b"))
        self.assertEqual(scope, ("a", "b"))


class AlreadyCoveredTest(unittest.TestCase):
    def test_all_five_proofs_pass(self):
        ok, reason = vt.already_covered_eligible(
            same_exact_head=True, same_environment=True,
            trustworthy_pass=True, no_relevant_input_change=True,
            evidence_pointer="#2552#issuecomment-123")
        self.assertTrue(ok)
        self.assertEqual(reason, "already-covered")

    def test_each_missing_proof_fails_with_canonical_id(self):
        kwargs = dict(same_exact_head=True, same_environment=True,
                      trustworthy_pass=True, no_relevant_input_change=True,
                      evidence_pointer="p")
        kebab = {
            "same_exact_head": "same-exact-head",
            "same_environment": "same-environment",
            "trustworthy_pass": "trustworthy-pass",
            "no_relevant_input_change": "no-relevant-input-change",
            "evidence_pointer": "traceable-evidence-pointer",
        }
        for missing, proof_id in kebab.items():
            broken = dict(kwargs)
            broken[missing] = False if isinstance(kwargs[missing], bool) else None
            with self.subTest(missing=missing):
                ok, reason = vt.already_covered_eligible(**broken)
                self.assertFalse(ok)
                self.assertIn(proof_id, reason)


class LineFormatTest(unittest.TestCase):
    def test_start_line_format(self):
        self.assertEqual(vt.start_line(2, 5, "check_x"),
                         "[VALIDATION 2/5] START check_x")

    def test_result_line_format(self):
        self.assertEqual(vt.result_line(3, 5, "check_x", "PASS", 12.4),
                         "[VALIDATION 3/5] PASS check_x elapsed=12s")

    def test_result_line_rejects_fake_outcomes(self):
        for bad in ("OK", "SUCCESS", "ETA"):
            with self.subTest(bad=bad):
                with self.assertRaises(vt.ValidationError):
                    vt.result_line(1, 1, "c", bad, 1.0)

    def test_heartbeat_line_has_no_eta_and_is_liveness_only(self):
        line = vt.heartbeat_line(1, 3, "check", 45.6)
        self.assertIn("HEARTBEAT", line)
        self.assertIn("process=running", line)
        self.assertNotIn("ETA", line)
        self.assertNotIn("PASS", line)

    def test_heartbeat_default_is_30(self):
        self.assertEqual(vt.heartbeat_interval_seconds_default(), 30)


class RunnerTest(unittest.TestCase):
    """Black-box runner: real child processes, observable contract."""

    def _run(self, cmd, **kw):
        import io
        buf = io.StringIO()
        report = runner.run_check(cmd, out=buf, **kw)
        return report, buf.getvalue()

    def test_pass_command_streams_and_formats(self):
        report, out = self._run([sys.executable, "-c", "print('hello-stdout')"],
                                check_id="pass_check", index=2, total=7)
        self.assertEqual(report["outcome"], "PASS")
        self.assertIn("[VALIDATION 2/7] START pass_check", out)
        self.assertIn("hello-stdout", out)
        self.assertIn("[VALIDATION 2/7] PASS pass_check elapsed=", out)

    def test_fail_command_reports_fail(self):
        report, out = self._run([sys.executable, "-c", "raise SystemExit(3)"],
                                check_id="fail_check")
        self.assertEqual(report["outcome"], "FAIL")
        self.assertIn("exit code 3", out)
        self.assertIn("[VALIDATION 1/1] FAIL fail_check", out)

    def test_stderr_is_streamed(self):
        _, out = self._run(
            [sys.executable, "-c",
             "import sys; print('err-line', file=sys.stderr)"],
            check_id="stderr_check")
        self.assertIn("err-line", out)

    def test_heartbeat_emitted_on_silent_child(self):
        report, out = self._run(
            [sys.executable, "-c",
             "import time; time.sleep(2.2); print('done')"],
            check_id="silent_check", heartbeat_seconds=1)
        self.assertEqual(report["outcome"], "PASS")
        self.assertIn("HEARTBEAT", out)
        self.assertIn("process=running", out)

    def test_heartbeat_capped_at_30(self):
        with self.assertRaises(ValueError):
            self._run([sys.executable, "-c", "pass"], check_id="capped",
                      heartbeat_seconds=31)

    def test_no_fake_eta_anywhere(self):
        _, out = self._run(
            [sys.executable, "-c",
             "import time; time.sleep(1.6); print('late')"],
            check_id="eta_check", heartbeat_seconds=1)
        self.assertNotIn("ETA", out)

    def test_hard_timeout_only_when_defined(self):
        report, out = self._run(
            [sys.executable, "-c", "import time; time.sleep(8)"],
            check_id="timeout_check", heartbeat_seconds=1, timeout=1.5)
        self.assertEqual(report["outcome"], "BLOCK")
        self.assertIn("hard timeout", out)

    def test_no_timeout_by_default(self):
        report, _ = self._run(
            [sys.executable, "-c", "import time; time.sleep(1.2); print('ok')"],
            check_id="no_timeout_check")
        self.assertEqual(report["outcome"], "PASS")
        self.assertFalse(report["timed_out"])

    def test_run_plan_numbers_checks_and_summarizes(self):
        import io
        buf = io.StringIO()
        plan = [{"id": "one", "cmd": [sys.executable, "-c", "pass"]},
                {"id": "two", "cmd": [sys.executable, "-c", "pass"]}]
        reports = runner.run_plan(plan, heartbeat_seconds=30, out=buf)
        ok, summary = runner.summarize(reports)
        out = buf.getvalue()
        self.assertTrue(ok)
        self.assertIn("[VALIDATION 1/2] START one", out)
        self.assertIn("[VALIDATION 2/2] START two", out)
        self.assertIn("all 2 checks PASS", summary)

    def test_run_plan_stops_reporting_pass_only_on_real_outcomes(self):
        import io
        buf = io.StringIO()
        plan = [{"id": "good", "cmd": [sys.executable, "-c", "pass"]},
                {"id": "bad", "cmd": [sys.executable, "-c",
                                      "raise SystemExit(1)"]}]
        reports = runner.run_plan(plan, out=buf)
        ok, summary = runner.summarize(reports)
        self.assertFalse(ok)
        self.assertIn("bad(FAIL)", summary)


if __name__ == "__main__":
    unittest.main()
