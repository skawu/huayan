from __future__ import annotations

import io
import json
import os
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
        # self_discovery.main imports run_native_v2_session from
        # native_v2_production_session at call time; patch that binding.
        import native_v2_production_session as nvps

        with mock.patch.object(nvps, "run_native_v2_session",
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
        # #2639: a writable generic run needs a concrete instance identity,
        # and the session resolves queue candidates via its own module
        # binding, so the patch must target native_v2_production_session.
        import native_v2_production_session as nvps

        with mock.patch.dict(os.environ,
                             {"HUAYAN_AGENT_ID": "instance-2639"}), \
                mock.patch.object(nvps, "native_v2_queue_candidates",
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


class ProfileCliWiringTest(unittest.TestCase):
    """#2635: explicit ``--profile`` must actually drive the resolver.

    Regression guard: before this fix ``--profile`` was parsed but never
    consumed, so the session silently kept the ``HR-DEV-01`` function default
    and a mismatched profile could never produce ``S-EXECUTOR-MISMATCH``.

    Patching targets ``native_v2_production_session`` (the defining module),
    because ``run_native_v2_session`` resolves ``native_v2_queue_candidates``
    via its own module globals, not through the ``bootstrap_remote_main``
    re-export.
    """

    def _session(self, argv, *, profile=None, pre=None, post=None):
        """Run the real session with queue + resolvers faked.

        Returns ``(rc, stdout, pre_calls, post_calls)`` where the call records
        capture the exact kwargs each resolver stage received.
        """
        import native_v2 as nv2
        import native_v2_production_session as nvps

        decision = wc.ResolverDecision(wc.EXECUTE, mode="fresh",
                                       code="X-FRESH", reason="r")
        candidate = {"issue": 2545, "control": control(issue=2545),
                     "control_code": wc.WC2_OK, "diagnosis": ""}
        pre_calls, post_calls = [], []

        def fake_pre(issue, *, agent_id, executor_profile, gh_json):
            pre_calls.append({"agent_id": agent_id,
                              "executor_profile": executor_profile})
            return pre or decision

        def fake_post(issue, *, agent_id, executor_profile, gh_json):
            post_calls.append({"agent_id": agent_id,
                               "executor_profile": executor_profile})
            return post or decision

        kw = {}
        if profile is not None:
            kw["executor_profile"] = profile
        buffer = io.StringIO()
        with mock.patch.object(nvps, "native_v2_queue_candidates",
                               return_value=[candidate]), \
                mock.patch.object(nv2, "resolve_pre_claim", fake_pre), \
                mock.patch.object(nv2, "resolve_post_claim", fake_post):
            with redirect_stdout(buffer):
                rc = nvps.run_native_v2_session(argv, **kw)
        return rc, buffer.getvalue(), pre_calls, post_calls

    def test_explicit_profile_reaches_the_resolver(self):
        rc, out, pre_calls, _ = self._session(
            ["--profile", "HR-03", "--no-claim"])
        self.assertEqual(0, rc)
        self.assertEqual(1, len(pre_calls), "resolver must be invoked once")
        self.assertEqual("HR-03", pre_calls[0]["executor_profile"],
                         "explicit --profile must be the effective profile")
        payload = json.loads(out)
        self.assertFalse(payload["v1_fallback"])
        self.assertFalse(payload["claim_published"])

    def test_default_profile_stays_canonical(self):
        rc, out, pre_calls, _ = self._session(["--no-claim"])
        self.assertEqual(0, rc)
        self.assertEqual("HR-DEV-01", pre_calls[0]["executor_profile"],
                         "unset --profile must keep the canonical default")

    def test_explicit_profile_overrides_function_default(self):
        _, _, pre_calls, _ = self._session(
            ["--profile", "HR-03", "--no-claim"], profile="HR-DEV-01")
        self.assertEqual("HR-03", pre_calls[0]["executor_profile"],
                         "CLI --profile must win over the function default")

    def test_agent_id_never_used_as_capability_profile(self):
        _, _, pre_calls, _ = self._session(
            ["--agent-id", "some-agent", "--no-claim"])
        self.assertEqual("HR-DEV-01", pre_calls[0]["executor_profile"])
        self.assertEqual("some-agent", pre_calls[0]["agent_id"],
                         "agent_id stays the claimant identity, not a profile")

    def test_pre_and_post_claim_share_one_effective_profile(self):
        """Pre/Post Claim must consume the SAME effective profile.

        The Claim publication is mocked, so this case never touches live
        GitHub / Claim transport; only the fully mocked Claim path runs.
        """
        import native_v2_continuation as cont

        def _publish(issue, claim, repo=None, gh_json=None, **kw):
            return {"claim": dict(claim), "comment_id": 1}

        with mock.patch.object(cont, "publish_claim_v2", _publish), \
                mock.patch("native_v2.fetch_remote_main_sha",
                           lambda t: "a" * 40):
            self._run_claim_path(["--profile", "HR-03", "--agent-id",
                                  "instance-2639"])

    def _run_claim_path(self, argv):
        """Full Claim path (no --no-claim) so post-Claim resolver runs."""
        import native_v2 as nv2
        import native_v2_production_session as nvps

        decision = wc.ResolverDecision(wc.EXECUTE, mode="fresh",
                                       code="X-FRESH", reason="r")
        candidate = {"issue": 2545, "control": control(issue=2545),
                     "control_code": wc.WC2_OK, "diagnosis": ""}
        calls = []

        def fake(issue, *, agent_id, executor_profile, gh_json):
            calls.append(executor_profile)
            return decision

        with mock.patch.object(nvps, "native_v2_queue_candidates",
                               return_value=[candidate]), \
                mock.patch.object(nv2, "resolve_pre_claim", fake), \
                mock.patch.object(nv2, "resolve_post_claim", fake), \
                mock.patch.object(nv2, "fetch_remote_main_sha",
                                  lambda t: "a" * 40), \
                mock.patch.object(nv2, "fetch_comments",
                                  lambda i, g=None: []), \
                mock.patch.object(nvps, "_live_control",
                                  lambda i, t: control(issue=2545)):
            with redirect_stdout(io.StringIO()):
                nvps.run_native_v2_session(argv)
        self.assertEqual(["HR-03", "HR-03"], calls,
                         "pre and post Claim must use the same effective "
                         "profile")


class ClaimInstanceIdentityTest(unittest.TestCase):
    """#2639: Claim identity is a concrete Agent-instance id (#2305 C2.1).

    The production session must validate an explicitly provided identity
    (``--agent-id`` or ``HUAYAN_AGENT_ID``), fail closed with ZERO
    Claim/branch/PR mutation when a writable run has no (or a role-only)
    identity, and never append a second Claim for an occupied dispatch:
    foreign => B-CLAIM-FOREIGN before append; same-instance => continuation
    through the existing post-Claim resolver.  Old-dispatch claims never
    participate.  All cases are hermetic: every transport is faked.
    """

    DISPATCH = "a" * 32
    START_SHA = "b" * 40

    def _control(self, **over):
        base = dict(issue=2545, work_goal_id="WG-2545",
                    package_id="PKG-2545", dispatch_id=self.DISPATCH,
                    round=1, executor_profile="HR-DEV-01")
        base.update(over)
        return control(**base)

    def _claim(self, *, agent_id, dispatch=None, start_sha=None):
        import native_v2_continuation as cont

        if dispatch is None:
            c = self._control()
        else:
            c = self._control(dispatch_id=dispatch)
        return cont.build_claim_v2(c, agent_id=agent_id,
                                   start_sha=start_sha or self.START_SHA)

    def _run(self, argv, *, env_agent=None, claim_comments=(),
             candidates=None, pre_decision=None, post_decision=None,
             raw_comments=()):
        import check_claim_arbitration as cc
        import native_v2 as nv2
        import native_v2_continuation as cont
        import native_v2_production_session as nvps

        c = self._control()
        built, appended, pre_calls, post_calls = [], [], [], []

        pre = pre_decision or wc.ResolverDecision(
            wc.EXECUTE, mode="fresh", code="X-FRESH", reason="r")
        post = post_decision or wc.ResolverDecision(
            wc.EXECUTE, mode="resume", code="X-FRESH", reason="r")

        def fake_pre(issue, *, agent_id, executor_profile, gh_json):
            pre_calls.append({"agent_id": agent_id,
                              "executor_profile": executor_profile})
            return pre

        def fake_post(issue, *, agent_id, executor_profile, gh_json):
            post_calls.append({"agent_id": agent_id,
                               "executor_profile": executor_profile})
            return post

        def fake_build(control_obj, *, agent_id, start_sha):
            built.append(agent_id)
            return {"claim_id": "new-claim-id", "agent_id": agent_id,
                    "dispatch_id": control_obj.dispatch_id,
                    "claimed_at": "2026-09-02T00:00:00+00:00",
                    "lease_until": "2026-09-03T00:00:00+00:00",
                    "start_sha": start_sha, "round": 1,
                    "package_id": control_obj.package_id,
                    "issue": control_obj.issue, "schema_version": 2}

        def fake_append(issue, claim, repo=None, gh_json=None, **kw):
            appended.append(claim)
            return {"claim": dict(claim), "comment_id": 7}

        def fake_comments(issue, gh_json=None):
            # the fixtures bind their claims to issue 2545 (the first
            # candidate); any other issue reads an empty record
            if issue != 2545:
                return []
            out = []
            for claim in claim_comments:
                body = (cc.CLAIM_V2_MARKER + "\n```json\n"
                        + json.dumps({cc.CLAIM_V2_PAYLOAD_KEY: claim})
                        + "\n```")
                out.append({"id": 500 + len(out), "body": body})
            for body in raw_comments:
                out.append({"id": 900 + len(out), "body": body})
            return out

        cands = candidates if candidates is not None else [
            {"issue": 2545, "control": c, "control_code": wc.WC2_OK,
             "diagnosis": ""}]

        with mock.patch.dict(os.environ,
                             {"HUAYAN_AGENT_ID": env_agent or ""}), \
                mock.patch.object(nvps, "native_v2_queue_candidates",
                                  return_value=cands), \
                mock.patch.object(nv2, "resolve_pre_claim", fake_pre), \
                mock.patch.object(nv2, "resolve_post_claim", fake_post), \
                mock.patch.object(nv2, "fetch_comments", fake_comments), \
                mock.patch.object(nv2, "fetch_remote_main_sha",
                                  lambda t: self.START_SHA), \
                mock.patch.object(nvps, "_live_control",
                                  lambda i, t: c), \
                mock.patch.object(cont, "build_claim_v2", fake_build), \
                mock.patch.object(cont, "publish_claim_v2", fake_append):
            buffer = io.StringIO()
            with redirect_stdout(buffer):
                rc = nvps.run_native_v2_session(argv)
        return rc, json.loads(buffer.getvalue() or "{}"), {
            "built": built, "appended": appended,
            "pre": pre_calls, "post": post_calls,
        }

    # ---- item 1: explicit concrete --agent-id wins ---------------------- #
    def test_explicit_concrete_agent_id_reaches_resolver_and_claim(self):
        rc, payload, caps = self._run(
            ["--issue", "2545", "--agent-id", "agent-x"])
        self.assertEqual(0, rc)
        self.assertTrue(payload["ok"])
        self.assertEqual("agent-x", caps["pre"][0]["agent_id"])
        self.assertEqual("agent-x", caps["post"][0]["agent_id"])
        self.assertEqual(["agent-x"], caps["built"])
        self.assertEqual(1, len(caps["appended"]))
        self.assertEqual("new-claim-id", payload["claim_id"])
        self.assertFalse(payload["v1_fallback"])

    # ---- item 2: env identity used when CLI absent ---------------------- #
    def test_env_identity_used_when_cli_absent(self):
        rc, payload, caps = self._run(["--issue", "2545"],
                                      env_agent="agent-from-env")
        self.assertEqual(0, rc)
        self.assertEqual("agent-from-env", caps["pre"][0]["agent_id"])
        self.assertEqual("agent-from-env", caps["post"][0]["agent_id"])
        self.assertEqual(["agent-from-env"], caps["built"])

    # ---- item 3: writable without identity => fail-closed, zero mutation #
    def test_writable_without_identity_fails_closed(self):
        rc, payload, caps = self._run(["--issue", "2545"])
        self.assertEqual(1, rc)
        self.assertFalse(payload["ok"])
        self.assertEqual("B-CLAIM-IDENTITY",
                         payload["session_block"]["code"])
        self.assertEqual([], caps["built"])
        self.assertEqual([], caps["appended"])
        self.assertEqual([], caps["pre"])
        self.assertFalse(payload["v1_fallback"])

    # ---- item 4: role-only identity (CLI or env) => fail-closed --------- #
    def test_role_only_cli_identity_fails_closed(self):
        rc, payload, caps = self._run(
            ["--issue", "2545", "--agent-id", "local-senior-dev"])
        self.assertEqual(1, rc)
        self.assertEqual("B-CLAIM-IDENTITY",
                         payload["session_block"]["code"])
        self.assertEqual([], caps["built"])
        self.assertEqual([], caps["appended"])

    def test_role_only_env_identity_fails_closed(self):
        rc, payload, caps = self._run(["--issue", "2545"],
                                      env_agent="local-assistant")
        self.assertEqual(1, rc)
        self.assertEqual("B-CLAIM-IDENTITY",
                         payload["session_block"]["code"])
        self.assertEqual([], caps["appended"])

    # ---- item 5: capability profile and identity are independent -------- #
    def test_profile_and_identity_are_independent_axes(self):
        rc, payload, caps = self._run(
            ["--issue", "2545", "--profile", "HR-03",
             "--agent-id", "agent-x"])
        self.assertEqual(0, rc)
        self.assertEqual("HR-03", caps["pre"][0]["executor_profile"])
        self.assertEqual("agent-x", caps["pre"][0]["agent_id"])
        self.assertEqual(["agent-x"], caps["built"])

    # ---- item 6: foreign occupancy blocks BEFORE append ----------------- #
    def test_foreign_current_dispatch_claim_blocks_before_append(self):
        foreign = self._claim(agent_id="other-instance")
        rc, payload, caps = self._run(
            ["--issue", "2545", "--agent-id", "agent-x"],
            claim_comments=[foreign])
        self.assertEqual(1, rc)
        self.assertFalse(payload["ok"])
        self.assertEqual("B-CLAIM-FOREIGN", payload["stopped"]["code"])
        self.assertEqual([], caps["built"])
        self.assertEqual([], caps["appended"],
                         "foreign occupancy must block BEFORE the append")

    # ---- item 7: generic queue keeps scanning past a foreign task ------- #
    def test_generic_queue_skips_foreign_claimed_task(self):
        foreign = self._claim(agent_id="other-instance")
        other = control(issue=2444, work_goal_id="WG-2444",
                        package_id="PKG-2444", dispatch_id="d" * 32,
                        round=1)
        cands = [{"issue": 2545, "control": self._control(),
                  "control_code": wc.WC2_OK, "diagnosis": ""},
                 {"issue": 2444, "control": other,
                  "control_code": wc.WC2_OK, "diagnosis": ""}]
        rc, payload, caps = self._run(
            ["--agent-id", "agent-x"], claim_comments=[foreign],
            candidates=cands)
        self.assertEqual(0, rc)
        self.assertEqual(2444, payload["selected_issue"])
        self.assertEqual(1, len(caps["appended"]))
        self.assertEqual(["agent-x"], caps["built"])
        blocked = [b for b in payload["task_local_blocks"]
                   if b.get("code") == "B-CLAIM-FOREIGN"]
        self.assertEqual(1, len(blocked), "foreign task stays task-local")

    # ---- item 8: same instance never appends a second Claim ------------- #
    def test_same_instance_claim_continues_without_second_append(self):
        # The existing Claim's start_sha is deliberately DIFFERENT from the
        # fresh remote-main SHA that fetch_remote_main_sha() returns. The
        # execution context must bind to the existing Claim's start_sha, never
        # to a fresh remote main (#2639 frozen-design regression guard).
        own = self._claim(agent_id="agent-x", start_sha="c" * 40)
        post = wc.ResolverDecision(wc.EXECUTE, mode="resume",
                                   code="X-FRESH", reason="r")
        rc, payload, caps = self._run(
            ["--issue", "2545", "--agent-id", "agent-x"],
            claim_comments=[own], post_decision=post)
        self.assertEqual(0, rc)
        self.assertEqual([], caps["appended"],
                         "same-instance must never append a second Claim")
        self.assertEqual([], caps["built"])
        self.assertEqual("resume", payload["post_claim"]["mode"])
        self.assertEqual(own["claim_id"], payload["claim_id"])
        self.assertEqual("c" * 40,
                         payload["developer_execution_context"]["start_sha"],
                         "execution context must reuse the existing Claim "
                         "start_sha, not the fresh remote-main SHA")

    # ---- item 9: old-dispatch claims never participate ------------------ #
    def test_old_dispatch_claims_do_not_participate(self):
        old = self._claim(agent_id="other-instance", dispatch="e" * 32)
        rc, payload, caps = self._run(
            ["--issue", "2545", "--agent-id", "agent-x"],
            claim_comments=[old])
        self.assertEqual(0, rc)
        self.assertEqual(1, len(caps["appended"]),
                         "old-dispatch claims never block the current one")
        self.assertEqual(["agent-x"], caps["built"])

    # ---- item 10 (part): every surfaced payload keeps v1 fallback off --- #
    def test_identity_block_reports_no_v1_fallback(self):
        rc, payload, caps = self._run(["--issue", "2545"])
        self.assertEqual(1, rc)
        self.assertFalse(payload["v1_fallback"])

    # ---- item 11: a malformed existing Claim is unreadable, not a lock --- #
    def test_malformed_existing_claim_is_dropped_not_fabricated(self):
        # A malformed existing Claim (missing start_sha) is REJECTED by the
        # claim-facts extractor => readable=False (self_discovery_core.py:
        # 2109-2131: both parse and normalize failures set readable=False).
        # Per the #2639 second correction (review 5088786860) that is exactly
        # the present-but-unreadable Claim Authority case: the session must
        # fail closed with ZERO fresh-Claim append (a partial identity is
        # never trusted, and a fresh Claim must never be appended on top of
        # an unprovable occupancy), never "drop and fabricate".
        own = self._claim(agent_id="agent-x")
        bad = dict(own)
        del bad["start_sha"]
        rc, payload, caps = self._run(
            ["--issue", "2545", "--agent-id", "agent-x"],
            claim_comments=[bad])
        self.assertEqual(1, rc)
        self.assertFalse(payload["ok"])
        self.assertEqual("B-CLAIM-UNREADABLE",
                         payload["stopped"]["code"])
        self.assertEqual([], caps["appended"],
                         "no fresh Claim on top of unreadable Authority")
        self.assertEqual([], caps["built"])


class ClaimUnreadableGuardTest(unittest.TestCase):
    """#2639 second correction (review 5088786860): present-but-unreadable
    Claim Authority must fail closed BEFORE any fresh-Claim append.

    Malformed comments the extractor simply ignores stay non-locking (frozen
    C2.2); only extractor-reported unreadability blocks.  Explicit mode STOPs;
    generic mode keeps scanning the next candidate.  Hermetic.
    """

    BROKEN_JSON = ("<!-- huayan-claim:v2 -->\n```json\n"
                   "{not valid json}\n```")

    def _control(self):
        return control(issue=2545, work_goal_id="WG-2545",
                       package_id="PKG-2545", dispatch_id="a" * 32, round=1,
                       executor_profile="HR-DEV-01")

    def test_explicit_unreadable_claim_authority_stops_before_append(self):
        import native_v2 as nv2
        import native_v2_continuation as cont
        import native_v2_production_session as nvps

        c = self._control()
        built, appended = [], []

        def fake_comments(issue, gh_json=None):
            return [{"id": 900, "body": self.BROKEN_JSON}]

        def fake_build(control_obj, *, agent_id, start_sha):
            built.append(agent_id)
            return {"claim_id": "x", "agent_id": agent_id}

        def fake_append(issue, claim, repo=None, gh_json=None, **kw):
            appended.append(claim)
            return {"claim": dict(claim), "comment_id": 7}

        with mock.patch.object(nvps, "native_v2_queue_candidates",
                               return_value=[{"issue": 2545, "control": c,
                                             "control_code": wc.WC2_OK,
                                             "diagnosis": ""}]), \
                mock.patch.object(nv2, "resolve_pre_claim",
                                  return_value=wc.ResolverDecision(
                                      wc.EXECUTE, mode="fresh",
                                      code="X-FRESH", reason="r")), \
                mock.patch.object(nv2, "fetch_comments", fake_comments), \
                mock.patch.object(nv2, "fetch_remote_main_sha",
                                  lambda t: "b" * 40), \
                mock.patch.object(nvps, "_live_control",
                                  lambda i, t: c), \
                mock.patch.object(cont, "build_claim_v2", fake_build), \
                mock.patch.object(cont, "publish_claim_v2", fake_append):
            buffer = io.StringIO()
            with redirect_stdout(buffer):
                rc = nvps.run_native_v2_session(
                    ["--issue", "2545", "--agent-id", "agent-x"])
        self.assertEqual(1, rc)
        payload = json.loads(buffer.getvalue())
        self.assertFalse(payload["ok"])
        stopped = payload["stopped"]
        self.assertEqual("B-CLAIM-UNREADABLE", stopped["code"])
        self.assertEqual([], built, "zero fresh-Claim construction")
        self.assertEqual([], appended, "zero append before a broken record")
        self.assertFalse(payload["v1_fallback"])

    def test_generic_unreadable_claim_authority_is_task_local(self):
        import native_v2 as nv2
        import native_v2_continuation as cont
        import native_v2_production_session as nvps

        c = self._control()
        other = control(issue=2444, work_goal_id="WG-2444",
                        package_id="PKG-2444", dispatch_id="d" * 32, round=1)
        built, appended = [], []

        def fake_comments(issue, gh_json=None):
            if issue == 2545:
                return [{"id": 900, "body": self.BROKEN_JSON}]
            return []

        def fake_build(control_obj, *, agent_id, start_sha):
            built.append(agent_id)
            return {"claim_id": "x", "agent_id": agent_id}

        def fake_append(issue, claim, repo=None, gh_json=None, **kw):
            appended.append(claim)
            return {"claim": dict(claim), "comment_id": 7}

        cands = [{"issue": 2545, "control": c, "control_code": wc.WC2_OK,
                  "diagnosis": ""},
                 {"issue": 2444, "control": other,
                  "control_code": wc.WC2_OK, "diagnosis": ""}]
        with mock.patch.object(nvps, "native_v2_queue_candidates",
                               return_value=cands), \
                mock.patch.object(nv2, "resolve_pre_claim",
                                  return_value=wc.ResolverDecision(
                                      wc.EXECUTE, mode="fresh",
                                      code="X-FRESH", reason="r")), \
                mock.patch.object(nv2, "resolve_post_claim",
                                  return_value=wc.ResolverDecision(
                                      wc.EXECUTE, mode="resume",
                                      code="X-FRESH", reason="r")), \
                mock.patch.object(nv2, "fetch_comments", fake_comments), \
                mock.patch.object(nv2, "fetch_remote_main_sha",
                                  lambda t: "b" * 40), \
                mock.patch.object(nvps, "_live_control",
                                  lambda i, t: control(
                                      issue=2444, work_goal_id="WG-2444",
                                      package_id="PKG-2444",
                                      dispatch_id="d" * 32, round=1)), \
                mock.patch.object(cont, "build_claim_v2", fake_build), \
                mock.patch.object(cont, "publish_claim_v2", fake_append):
            buffer = io.StringIO()
            with redirect_stdout(buffer):
                rc = nvps.run_native_v2_session(["--agent-id", "agent-x"])
        self.assertEqual(0, rc)
        payload = json.loads(buffer.getvalue())
        self.assertEqual(2444, payload["selected_issue"],
                         "generic mode keeps scanning past the unreadable "
                         "task")
        blocked = [b for b in payload["task_local_blocks"]
                   if b.get("code") == "B-CLAIM-UNREADABLE"]
        self.assertEqual(1, len(blocked))
        self.assertEqual([2545], [b.get("issue") for b in blocked])
        self.assertEqual(["agent-x"], built)
        self.assertEqual(1, len(appended),
                         "the NEXT candidate is claimed normally")


if __name__ == "__main__":
    unittest.main()
