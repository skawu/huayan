from __future__ import annotations

import io
import json
import sys
import unittest
from contextlib import redirect_stdout
from pathlib import Path
from unittest import mock

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import bootstrap_remote_main as brm  # noqa: E402
import check_native_v2_cutover as checker  # noqa: E402
import native_v2_migrate as mig  # noqa: E402
import self_discovery  # noqa: E402
from agent_governance import work_control_v2 as wc  # noqa: E402


def control(**over):
    base = dict(
        revision=1, work_goal_id="WG-T", issue=1, package_id="PKG-T",
        state=wc.STATE_READY, dispatch_id="a" * 32, round=1, max_rounds=3,
        mode=wc.MODE_FRESH, priority="P1", queue_order=1,
        executor_profile="HR-DEV-01", route="generic",
        dependencies={"issues": []}, base_policy="protected-main",
        owner_gate="not-required", planned_exit="waiting-review",
        correction=None)
    base.update(over)
    return wc.WorkControlV2(**base)


class SelfDiscoveryV2EntryTest(unittest.TestCase):
    def test_generic_request_routes_to_native_v2_session(self):
        with mock.patch.object(brm, "run_native_v2_session",
                               return_value=0) as session:
            rc = self_discovery.main(["--request", "执行当前 ready 工作"])
        self.assertEqual(0, rc)
        session.assert_called_once()

    def test_explicit_issue_pointer_also_native_v2(self):
        with mock.patch.object(brm, "run_native_v2_session",
                               return_value=0) as session:
            rc = self_discovery.main(["--issue-pointer", "2574"])
        self.assertEqual(0, rc)
        forward = session.call_args[0][0]
        self.assertIn("--issue", forward)

    def test_legacy_only_behind_explicit_audit_switch(self):
        with mock.patch.object(brm, "_legacy_bootstrap_main",
                               return_value=7) as legacy:
            rc = self_discovery.main(["--legacy-audit"])
        self.assertEqual(7, rc)
        legacy.assert_called_once()
        # generic + legacy-audit stays Native-v2 (zero fallback)
        with mock.patch.object(brm, "run_native_v2_session",
                               return_value=0) as session:
            self_discovery.main(["--legacy-audit", "--ready"])
        session.assert_called_once()


class BootstrapNativePathTest(unittest.TestCase):
    def test_default_main_is_native_session(self):
        with mock.patch.object(brm, "run_native_v2_session",
                               return_value=0) as session:
            self.assertEqual(0, brm.main([]))
        session.assert_called_once()

    def test_main_with_legacy_audit_switch_uses_v1(self):
        with mock.patch.object(brm, "_legacy_bootstrap_main",
                               return_value=0) as legacy:
            brm.main(["--legacy-audit"])
        legacy.assert_called_once()

    def test_session_queue_empty_zero_v1_fallback(self):
        with mock.patch.object(brm, "native_v2_queue_candidates",
                               return_value=[]):
            buffer = io.StringIO()
            with redirect_stdout(buffer):
                rc = brm.run_native_v2_session([])
        self.assertEqual(0, rc)
        payload = json.loads(buffer.getvalue())
        self.assertTrue(payload["queue_empty"])
        self.assertFalse(payload["v1_fallback"])

    def test_session_selects_first_executable_generation(self):
        import native_v2 as nv2
        decision = wc.ResolverDecision(wc.EXECUTE, mode="fresh",
                                       code="X-FRESH", reason="r")
        candidate = {"issue": 2574, "control": control(issue=2574),
                     "control_code": wc.WC2_OK, "diagnosis": ""}
        with mock.patch.object(brm, "native_v2_queue_candidates",
                               return_value=[candidate]), \
                mock.patch.object(nv2, "resolve_pre_claim",
                                  return_value=decision):
            buffer = io.StringIO()
            with redirect_stdout(buffer):
                rc = brm.run_native_v2_session([])
        self.assertEqual(0, rc)
        payload = json.loads(buffer.getvalue())
        self.assertFalse(payload["queue_empty"])
        self.assertEqual(2574, payload["selected_issue"])
        self.assertEqual("EXECUTE", payload["decision"]["kind"])

    def test_queue_candidates_sorted_deterministically(self):
        listing = [{"number": 2}, {"number": 1}]
        bodies = {
            1: wc.render_work_control(control(issue=1, priority="P1",
                                              queue_order=5)),
            2: wc.render_work_control(control(issue=2, priority="P0",
                                              queue_order=9)),
        }

        def gh_json(cmd, context):
            if "issues?" in cmd[2] and "state=open" in cmd[2]:
                return listing
            number = int(cmd[2].rsplit("/", 1)[-1])
            return {"number": number, "state": "open",
                    "body": bodies.get(number, "")}

        candidates = brm.native_v2_queue_candidates(gh_json)
        self.assertEqual([2, 1], [c["issue"] for c in candidates])


class MigrationBoundaryTest(unittest.TestCase):
    def test_one_way_migration_exact_identity(self):
        legacy = "Work Goal ID: `V31-RB-01-OWNER-WC-FSM`\nPackage: PKG-X\n"
        ctl = mig.build_work_control_v2(issue=9, work_goal_id="WG-M",
                                        package_id="PKG-X")
        new_body = mig.migration_block(legacy, ctl)
        self.assertIn("WG-M", new_body)
        fact = mig.verify_no_dual_authority(new_body)
        self.assertEqual("PKG-X", fact["package_id"])
        # dual authority is refused at every door
        with self.assertRaises(mig.MigrationError):
            mig.migration_block(new_body, ctl)
        body_with_v1 = new_body + "\n<!-- huayan-execution:v1 -->\n"
        with self.assertRaisesRegex(mig.MigrationError, "v1 authority"):
            mig.verify_no_dual_authority(body_with_v1)

    def test_migration_readback_exact(self):
        ctl = mig.build_work_control_v2(issue=9, work_goal_id="WG-M",
                                        package_id="PKG-X")
        parsed, code, diag = wc.parse_work_control(
            wc.render_work_control(ctl))
        self.assertEqual(wc.WC2_OK, code, diag)
        self.assertEqual(ctl, parsed)


class CutoverCheckerTest(unittest.TestCase):
    def test_all_checks_pass(self):
        buffer = io.StringIO()
        with redirect_stdout(buffer):
            rc = checker.main([])
        report = json.loads(buffer.getvalue())
        self.assertEqual(0, rc)
        self.assertTrue(report["ok"])
        self.assertEqual(
            {"self_discovery_v2_entry", "bootstrap_native_path",
             "exactly_one_wc_authority", "zero_v1_fallback",
             "production_entry_wiring", "traceability_32_mapped"},
            {c["id"] for c in report["checks"]})

    def test_traceability_counts(self):
        passed, detail = checker.check_traceability()
        self.assertTrue(passed)
        self.assertIn("mapped=32", detail)
        self.assertIn("unmapped=0", detail)


if __name__ == "__main__":
    unittest.main()
