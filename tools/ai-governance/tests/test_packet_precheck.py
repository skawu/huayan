"""#2673: focused hermetic matrix for PACKET_EXECUTABLE_PRECHECK + exact PR facts.

Zero network: every GitHub read is patched; every refusal carries its stable
machine code and legal next action.
"""
import sys
import unittest
from pathlib import Path
from unittest import mock

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import native_v2  # noqa: E402
from agent_governance import packet_precheck as pp  # noqa: E402
from agent_governance import work_control_v2 as wc  # noqa: E402

HEAD = "b" * 40
DISPATCH = "d" * 32


def _control(**over):
    base = dict(
        revision=1, work_goal_id="WG", issue=960, package_id="PKG",
        state="ready", dispatch_id=DISPATCH, round=1, max_rounds=2,
        mode="fresh", priority="P0", queue_order=0,
        executor_profile="HR-DEV-01", route="governance.python",
        dependencies={"issues": [], "prs": []},
        base_policy="remote-main-at-claim", owner_gate="not-required",
        planned_exit="waiting-review")
    base.update(over)
    return wc.WorkControlV2(**base)


def _ok(**over):
    kw = dict(static_readable=True, static_ok=True, admission_ok=True,
              control=_control())
    kw.update(over)
    return pp.evaluate_packet_executable(**kw)


class TestPrecheckMatrix(unittest.TestCase):
    """Mandatory cases 1-10 + 14-15 (R1/R3/R4)."""

    def test_06_legal_ordinary_task_passes(self):
        v = _ok()
        self.assertTrue(v["packet_executable"])
        self.assertEqual(v["machine_code"], pp.CODE_OK)
        self.assertEqual(v["allowed_next_action"], pp.ACTION_EXECUTE)

    def test_01_static_mismatch_fails(self):
        v = _ok(static_ok=False, static_failed_field="work_goal_id")
        self.assertFalse(v["packet_executable"])
        self.assertEqual(v["machine_code"], pp.CODE_STATIC_MISMATCH)
        self.assertEqual(v["failed_field"], "work_goal_id")

    def test_01b_static_unreadable_fails(self):
        v = _ok(static_readable=False)
        self.assertEqual(v["machine_code"], pp.CODE_STATIC_MISMATCH)

    def test_02_owner_gate_non_executable_fails(self):
        v = _ok(control=_control(owner_gate="required"))
        self.assertEqual(v["machine_code"], pp.CODE_OWNER_GATE)
        self.assertEqual(v["failed_field"], "owner_gate")

    def test_03_executable_owner_gates_pass(self):
        for gate in ("not-required", "approved"):
            self.assertTrue(_ok(control=_control(owner_gate=gate))["packet_executable"])

    def test_07_admission_mismatch_fails(self):
        v = _ok(admission_ok=False)
        self.assertEqual(v["machine_code"], pp.CODE_ADMISSION)

    def test_04_non_executable_wc_state_fails(self):
        for state in ("blocked", "needs-decision", "waiting-review", "completed"):
            v = _ok(control=_control(state=state))
            self.assertEqual(v["machine_code"], pp.CODE_WC_STATE, state)
            self.assertEqual(v["allowed_next_action"], pp.ACTION_OWNER_RECOVERY)

    def test_05_result_immutable_conflict_via_failed_mechanical(self):
        res = [{"dispatch_id": DISPATCH, "status": "failed-mechanical",
                "evidence": {"claimed": False}}]
        v = _ok(results=res)
        self.assertEqual(v["machine_code"], pp.CODE_FAILED_MECHANICAL)

    def test_15_failed_mechanical_routes_owner_side(self):
        res = [{"dispatch_id": DISPATCH, "status": "failed-mechanical",
                "evidence": {"claimed": False}}]
        v = _ok(results=res)
        self.assertIn("owner", v["allowed_next_action"])
        self.assertNotIn("Claim", v["allowed_next_action"].split(":")[0] + "X")

    def test_14_correction_main_drift_fails_with_legal_route(self):
        control = _control(mode="correction",
                           correction={"pr": 2676, "reviewed_head": HEAD,
                                       "instruction_ref": "x"})
        v = _ok(control=control, main_ancestor_of_reviewed_head=False)
        self.assertEqual(v["machine_code"], pp.CODE_CORRECTION_DRIFT)
        self.assertEqual(v["allowed_next_action"], pp.ACTION_CORRECTION_DRIFT)
        self.assertIn("resume same-round", v["allowed_next_action"])

    def test_14b_correction_with_proven_ancestry_passes(self):
        control = _control(mode="correction",
                           correction={"pr": 2676, "reviewed_head": HEAD,
                                       "instruction_ref": "x"})
        v = _ok(control=control, main_ancestor_of_reviewed_head=True)
        self.assertEqual(v["machine_code"], pp.CODE_OK)

    def test_13_ancestry_unresolved_fails(self):
        v = _ok(open_prs=[{"number": 2676, "head_sha": HEAD, "canonical": True}],
                ancestry_proven=False)
        self.assertEqual(v["machine_code"], pp.CODE_ANCESTRY)

    def test_12_duplicate_exact_pr_makes_packet_non_executable(self):
        """Review 5603181888 blocker 2: >1 readable exact PR makes the packet
        NON-executable (CODE_PR_CONFLICT) — the precheck must not issue positive
        executable evidence for a packet the resolver deterministically blocks
        with B-PR-DUPLICATE (the resolver remains the semantic owner)."""
        v = _ok(open_prs=[{"number": 2676, "canonical": True},
                          {"number": 2677, "canonical": True}],
                ancestry_proven=False)
        self.assertFalse(v["packet_executable"])
        self.assertEqual(v["machine_code"], pp.CODE_PR_CONFLICT)
        self.assertIn("duplicate exact", v["failed_field"])

    def test_11_single_exact_pr_passes(self):
        v = _ok(open_prs=[{"number": 2676, "head_sha": HEAD, "canonical": True}],
                ancestry_proven=True)
        self.assertEqual(v["machine_code"], pp.CODE_OK)

    def test_10_pr_facts_unreadable_fails_closed(self):
        v = _ok(pr_facts_readable=False)
        self.assertEqual(v["machine_code"], pp.CODE_PR_CONFLICT)


class TestExactTaskPrDiscovery(unittest.TestCase):
    """R2: exact PR facts; no free-text contamination (cases 11-13)."""

    def _control(self):
        return _control(work_goal_id="TD03-LEGACY-PROJECT-V0-TO-CANONICAL-01",
                        issue=960)

    def test_uses_canonical_branch_not_body_search(self):
        captured = {}

        def gh(cmd, ctx):
            if "pulls/2676" in cmd[2]:
                return {"base": {"ref": "main"}, "head": {"ref": "br", "sha": HEAD},
                        "merged": False}
            raise AssertionError("unexpected call %r" % (cmd,))

        def fake_branch(o, r, b):
            captured["branch"] = b
            return [{"number": 2676, "head_sha": HEAD}]

        with mock.patch.object(native_v2.sdc, "fetch_open_prs_for_branch",
                               side_effect=fake_branch):
            readable, prs = native_v2.fetch_open_task_prs(self._control(), gh)
        self.assertTrue(readable)
        self.assertEqual([p["number"] for p in prs], [2676])
        self.assertEqual(captured["branch"],
                         "governance/960-TD03-LEGACY-PROJECT-V0-TO-CANONICAL-01")

    def test_unrelated_mention_pr_never_enters(self):
        # #2677 mentions 960 in its body but its head is NOT the canonical
        # branch, so branch-exact discovery never returns it.
        with mock.patch.object(native_v2.sdc, "fetch_open_prs_for_branch",
                               return_value=[]):
            readable, prs = native_v2.fetch_open_task_prs(
                self._control(), lambda c, x: (_ for _ in ()).throw(
                    AssertionError("no detail fetch expected")))
        self.assertTrue(readable)
        self.assertEqual(prs, [])

    def test_zero_exact_pr_is_zero(self):
        with mock.patch.object(native_v2.sdc, "fetch_open_prs_for_branch",
                               return_value=[]):
            readable, prs = native_v2.fetch_open_task_prs(
                self._control(), lambda c, x: {})
        self.assertTrue(readable)
        self.assertEqual(prs, [])

    def test_duplicate_exact_pr_returned_in_full(self):
        """Blocker 3: >1 readable exact PR is returned in full (readable=True)
        so ``work_control_v2.resolve()`` owns ``B-PR-DUPLICATE``; it is NOT
        collapsed into ``readable=False``."""
        with mock.patch.object(native_v2.sdc, "fetch_open_prs_for_branch",
                               return_value=[{"number": 2676, "head_sha": HEAD},
                                             {"number": 2677, "head_sha": HEAD}]):
            readable, prs = native_v2.fetch_open_task_prs(
                self._control(), lambda c, x: {"base": {"ref": "main"},
                                               "head": {"ref": "b", "sha": HEAD},
                                               "merged": False})
        self.assertTrue(readable)
        self.assertEqual({p["number"] for p in prs}, {2676, 2677})

    def test_transport_failure_fails_closed(self):
        def boom(*a, **k):
            raise RuntimeError("transport down")

        with mock.patch.object(native_v2.sdc, "fetch_open_prs_for_branch",
                               side_effect=boom):
            readable, prs = native_v2.fetch_open_task_prs(
                self._control(), lambda c, x: {})
        self.assertFalse(readable)
        self.assertEqual(prs, [])


class SessionPacketGateProofTest(unittest.TestCase):
    """Review 5603552145 session-level proofs THROUGH run_native_v2_session.

    Each case drives the real session loop with resolvers faked to grant EXECUTE
    and a controllable ``_packet_precheck`` seam verdict, then asserts the
    reported decision/machine-code and the ABSENCE of an EXECUTE/Claim/execution
    context (unless PACKET-OK).  The gate logic itself is unit-exercised by the
    matrix above; here we prove it is MECHANICALLY wired into the session path.
    """

    def _run(self, verdict, *, no_claim=True, claim_path=False):
        import io
        import native_v2 as nv2
        import native_v2_production_session as nvps
        from contextlib import redirect_stdout

        decision = wc.ResolverDecision(wc.EXECUTE, mode="fresh",
                                       code="X-FRESH", reason="r")
        candidate = {"issue": 2545, "control": _control(issue=2545),
                     "control_code": wc.WC2_OK, "diagnosis": ""}
        def fake_resolver(issue, *, agent_id, executor_profile, gh_json, **kw):
            return decision
        buffer = io.StringIO()
        argv = ["--issue", "2545", "--no-claim"] if no_claim else \
            ["--issue", "2545", "--agent-id", "codebuddy-maoxu-huayan-ws-main"]
        with mock.patch.object(nvps, "native_v2_queue_candidates",
                               return_value=[candidate]), \
                mock.patch.object(nv2, "resolve_pre_claim", fake_resolver), \
                mock.patch.object(nv2, "resolve_post_claim", fake_resolver), \
                mock.patch.object(nvps, "_packet_precheck",
                                  return_value=verdict), \
                mock.patch.object(nvps, "_stop_result_v2",
                                  return_value={"result_id": "stopped"}):
            with redirect_stdout(buffer):
                rc = nvps.run_native_v2_session(argv)
        return rc, buffer.getvalue()

    def test_01_precheck_fail_blocks_before_claim(self):
        verdict = {"packet_executable": False,
                   "machine_code": pp.CODE_RESULT_IMMUTABLE,
                   "failed_field": "result.status",
                   "allowed_next_action": pp.ACTION_OWNER_RECOVERY}
        rc, out = self._run(verdict)
        self.assertNotEqual(rc, 0)
        self.assertIn(pp.CODE_RESULT_IMMUTABLE, out)
        self.assertNotIn("EXECUTE", out)
        self.assertNotIn("ordinary Claim", out)

    def test_02_precheck_unreadable_is_fail_closed(self):
        rc, out = self._run(None)
        self.assertNotEqual(rc, 0)
        self.assertIn("PACKET-PRECHECK-UNREADABLE", out)
        self.assertNotIn("EXECUTE", out)

    def test_03_no_claim_is_not_a_bypass(self):
        verdict = {"packet_executable": False,
                   "machine_code": pp.CODE_STATIC_MISMATCH,
                   "failed_field": "package_id",
                   "allowed_next_action": pp.ACTION_OWNER_RECOVERY}
        rc, out = self._run(verdict, no_claim=True)
        self.assertNotEqual(rc, 0)
        self.assertNotIn("EXECUTE", out)
        self.assertNotIn('"decision"', out)  # never emits an EXECUTE decision

    def test_04_packet_ok_proceeds(self):
        verdict = {"packet_executable": True, "machine_code": pp.CODE_OK,
                   "failed_field": "", "allowed_next_action": pp.ACTION_EXECUTE}
        rc, out = self._run(verdict, no_claim=True)
        self.assertEqual(rc, 0)
        self.assertIn("EXECUTE", out)

    def test_05_duplicate_exact_pr_non_executable(self):
        verdict = {"packet_executable": False,
                   "machine_code": pp.CODE_PR_CONFLICT,
                   "failed_field": "open_prs(duplicate exact)",
                   "allowed_next_action": pp.ACTION_OWNER_RECOVERY}
        rc, out = self._run(verdict)
        self.assertNotEqual(rc, 0)
        self.assertIn(pp.CODE_PR_CONFLICT, out)
        self.assertNotIn("EXECUTE", out)

    def test_06_static_drift_blocks_before_claim(self):
        verdict = {"packet_executable": False,
                   "machine_code": pp.CODE_STATIC_MISMATCH,
                   "failed_field": "max_rounds",
                   "allowed_next_action": pp.ACTION_OWNER_RECOVERY}
        rc, out = self._run(verdict)
        self.assertNotEqual(rc, 0)
        self.assertIn(pp.CODE_STATIC_MISMATCH, out)
        self.assertIn("max_rounds", out)
        self.assertNotIn("EXECUTE", out)


if __name__ == "__main__":
    unittest.main()
