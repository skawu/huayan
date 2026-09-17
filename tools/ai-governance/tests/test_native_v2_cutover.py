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
import local_execution_adapter as lea  # noqa: E402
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


# #2673 (Owner 5601314569 continue + review 5603552145 fixture normalization):
# these session tests fake the resolver to grant EXECUTE, modelling a
# resolver-validated (post-precheck-PASS) state.  The PACKET_EXECUTABLE_PRECHECK
# seam is forced to PACKET-OK module-wide so no real static facts are fetched
# from the network.  This is the Owner-sanctioned "mock canonical static facts";
# the gate LOGIC itself (FAIL / unreadable / duplicate / static drift / no-claim
# non-bypass) is mechanically proven in tests.test_packet_precheck, and the
# mandatory production wiring is exercised there through run_native_v2_session.
_module_prerelease_nvps = None
_module_prerelease_orig = None


def setUpModule():
    global _module_prerelease_nvps, _module_prerelease_orig
    import native_v2_production_session as nvps
    _module_prerelease_nvps = nvps
    _module_prerelease_orig = nvps._packet_precheck
    _packet_ok = {"packet_executable": True, "machine_code": "PACKET-OK",
                  "failed_field": "", "allowed_next_action":
                  "developer: ordinary Claim"}
    nvps._packet_precheck = lambda *a, **k: dict(_packet_ok)


def tearDownModule():
    if _module_prerelease_nvps is not None:
        _module_prerelease_nvps._packet_precheck = _module_prerelease_orig


class SelfDiscoveryV2EntryTest(unittest.TestCase):
    """#2688 R3: the generic Developer trigger enters the bounded adapter only.

    The autonomous Native-v2 session is retained for explicit
    ``--legacy-audit`` compatibility / R4 retirement and is never reachable
    from the generic trigger (zero ordinary production call path).
    """

    def test_generic_request_routes_to_the_bounded_adapter(self):
        with mock.patch.object(lea, "run_local_execution_adapter",
                               return_value=lea.EXIT_NO_PACKET) as adapter, \
                mock.patch("native_v2_production_session.run_native_v2_session",
                           side_effect=AssertionError("autonomous session")) \
                as session:
            rc = self_discovery.main(["--request", "执行当前 ready 工作"])
        self.assertEqual(lea.EXIT_NO_PACKET, rc)
        adapter.assert_called_once()
        session.assert_not_called()

    def test_explicit_issue_pointer_is_not_an_ordinary_autonomous_entry(self):
        import native_v2_production_session as nvps

        with mock.patch.object(lea, "run_local_execution_adapter",
                               return_value=lea.EXIT_NO_PACKET) as adapter, \
                mock.patch.object(nvps, "run_native_v2_session",
                                  side_effect=AssertionError("autonomous session")) \
                as session:
            rc = self_discovery.main(["--issue-pointer", "2574"])
        self.assertEqual(lea.EXIT_NO_PACKET, rc)
        adapter.assert_called_once()
        session.assert_not_called()

    def test_legacy_autonomous_is_explicit_opt_in_only(self):
        import native_v2_production_session as nvps

        with mock.patch.object(lea, "run_local_execution_adapter",
                               return_value=lea.EXIT_NO_PACKET) as adapter, \
                mock.patch.object(nvps, "run_native_v2_session",
                                  return_value=0) as session, \
                mock.patch.object(brm, "_legacy_bootstrap_main",
                                  return_value=7) as legacy:
            # generic + legacy switch still never enters the autonomous session
            self.assertEqual(lea.EXIT_NO_PACKET,
                             self_discovery.main(["--legacy-audit", "--ready"]))
            adapter.assert_called_once()
            session.assert_not_called()
            # explicit legacy audit + explicit Issue pointer is the only
            # remaining autonomous (audit / R4 retirement) entry
            self.assertEqual(0, self_discovery.main(
                ["--legacy-audit", "--issue-pointer", "2574"]))
            self.assertEqual(1, session.call_count)
            self.assertIn("--issue", session.call_args[0][0])
            # explicit legacy audit without an Issue pointer keeps the v1 audit
            self.assertEqual(7, self_discovery.main(["--legacy-audit"]))
            legacy.assert_called_once()


class BootstrapNativePathTest(unittest.TestCase):
    def test_default_main_enters_the_bounded_adapter(self):
        with mock.patch.object(lea, "run_local_execution_adapter",
                               return_value=lea.EXIT_NO_PACKET) as adapter, \
                mock.patch.object(brm, "run_native_v2_session",
                                  side_effect=AssertionError("session entered")) \
                as session:
            self.assertEqual(lea.EXIT_NO_PACKET, brm.main([]))
        adapter.assert_called_once()
        session.assert_not_called()

    def test_main_with_legacy_audit_switch_uses_v1(self):
        with mock.patch.object(brm._impl, "_legacy_bootstrap_main",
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
        """#2687 R2: enumeration is page-bounded, never ``1 + N`` round-trips.

        The Issues LIST payload already carries ``body``, so candidates must be
        derived from the list response alone.  The fake therefore serves bodies
        ONLY on the list call and raises for any per-Issue GET: a regression to
        the N+1 pattern fails here.
        """
        listing = [
            {"number": 2, "state": "open",
             "body": wc.render_work_control(control(issue=2, priority="P0",
                                                    queue_order=9))},
            {"number": 1, "state": "open",
             "body": wc.render_work_control(control(issue=1, priority="P1",
                                                    queue_order=5))},
        ]
        calls = []

        def gh_json(cmd, context):
            calls.append(list(cmd))
            if any("issues?" in str(a) and "state=open" in str(a) for a in cmd):
                return listing
            raise AssertionError(
                f"per-Issue GET during enumeration is the N+1 pattern: {cmd}")

        candidates = brm.native_v2_queue_candidates(gh_json)
        self.assertEqual([2, 1], [c["issue"] for c in candidates])
        self.assertEqual(1, len(calls),
                         "queue enumeration must issue exactly one list call")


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
        # #2673: these profile-wiring tests fake the resolvers to model a
        # post-precheck-PASS state (canonical static/admission facts satisfied).
        # The PACKET_EXECUTABLE_PRECHECK gate itself is exercised by
        # tests.test_packet_precheck; here we inject a PASS verdict through the
        # seam so the real gate never needs the network.
        with mock.patch.object(nvps, "native_v2_queue_candidates",
                               return_value=[candidate]), \
                mock.patch.object(nv2, "resolve_pre_claim", fake_pre), \
                mock.patch.object(nv2, "resolve_post_claim", fake_post), \
                mock.patch.object(
                    nvps, "_packet_precheck",
                    return_value={"packet_executable": True,
                                  "machine_code": "PACKET-OK",
                                  "failed_field": "",
                                  "allowed_next_action": "developer: ordinary Claim"}):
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
             raw_comments=(), pre_by_issue=None):
        import check_claim_arbitration as cc
        import native_v2 as nv2
        import native_v2_continuation as cont
        import native_v2_result as nvr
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
            # #2644: allow a pure pre-resolver BLOCK/SKIP/WAIT on ONE issue
            # (e.g. the first candidate) while every OTHER candidate resolves
            # to EXECUTE — proves the top-level ``pre.kind != EXECUTE`` exit
            # continues to the next eligible candidate in generic mode.
            if pre_by_issue and issue in pre_by_issue:
                return pre_by_issue[issue]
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

        published = []

        def fake_publish(issue, result, repo=None, gh_json=None, **kw):
            published.append(result)
            return {"comment_id": 1, "result": result}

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
                mock.patch.object(cont, "publish_claim_v2", fake_append), \
                mock.patch.object(nvr, "publish_result", fake_publish):
            buffer = io.StringIO()
            with redirect_stdout(buffer):
                rc = nvps.run_native_v2_session(argv)
        return rc, json.loads(buffer.getvalue() or "{}"), {
            "built": built, "appended": appended,
            "pre": pre_calls, "post": post_calls,
            "published": published,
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
        import native_v2_result as nvr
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

        published = []

        def fake_publish(issue, result, repo=None, gh_json=None, **kw):
            published.append(result)
            return {"comment_id": 1, "result": result}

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
                mock.patch.object(cont, "publish_claim_v2", fake_append), \
                mock.patch.object(nvr, "publish_result", fake_publish):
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
        import native_v2_result as nvr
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

        published = []

        def fake_publish(issue, result, repo=None, gh_json=None, **kw):
            published.append(result)
            return {"comment_id": 1, "result": result}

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
                mock.patch.object(cont, "publish_claim_v2", fake_append), \
                mock.patch.object(nvr, "publish_result", fake_publish):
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


class MechanicalStopResultLoopTest(unittest.TestCase):
    """#2638: control-plane mechanical stops must close the Owner loop.

    Before this fix a Developer session that lost Claim arbitration printed a
    free-text block and stopped; the Owner generic trigger could not see any
    canonical Result v2 and re-dispatched the same action (#2545 incident).
    These cases are hermetic: every transport is faked, no live GitHub/Claim
    call is ever made.
    """

    DISPATCH = "a" * 32
    START_SHA = "b" * 40

    def _control(self):
        return control(issue=2638, executor_profile="HR-DEV-01",
                       work_goal_id="WG-2638", package_id="PKG-2638",
                       dispatch_id=self.DISPATCH, round=1)

    def _run_stop(self, *, session_cls, resolver_side_effect=None,
                  results_after=()):
        """Drive one explicit session that stops on a mechanical block."""
        import native_v2 as nv2
        import native_v2_production_session as nvps
        import native_v2_result as nvr

        c = self._control()
        published = []

        def fake_publish(issue, result, repo=None, gh_json=None, **kw):
            published.append(result)
            return {"comment_id": 1, "result": result}

        def fake_read_comments(issue, gh_json=None):
            return [{"body": nvr.render_result(r)} for r in results_after]

        with mock.patch.object(nvps, "native_v2_queue_candidates",
                               return_value=[{"issue": 2638, "control": c,
                                             "control_code": wc.WC2_OK,
                                             "diagnosis": ""}]),                 mock.patch.object(nv2, "resolve_pre_claim",
                                  return_value=wc.ResolverDecision(
                                      wc.EXECUTE, mode="fresh",
                                      code="X-FRESH", reason="r")),                 mock.patch.object(nvr, "publish_result", fake_publish),                 mock.patch.object(nvr, "fetch_comments", fake_read_comments), \
                mock.patch.object(nv2, "fetch_comments",
                                  fake_read_comments),                 mock.patch.object(nv2, "fetch_remote_main_sha",
                                  lambda t: self.START_SHA),                 mock.patch.object(nvps, "_live_control", lambda i, t: c):
            if resolver_side_effect is not None:
                import native_v2_continuation as cont

                def boom(*args, **kwargs):
                    raise cont.ContinuationError(
                        "post-write arbitration lost (foreign/earlier "
                        "current-dispatch claim won)")

                with mock.patch.object(cont, "publish_claim_v2", boom):
                    buffer = io.StringIO()
                    with redirect_stdout(buffer):
                        rc = nvps.run_native_v2_session(
                    ["--issue", "2638", "--agent-id", "agent-x"])
            else:
                buffer = io.StringIO()
                with redirect_stdout(buffer):
                    rc = nvps.run_native_v2_session(
                    ["--issue", "2638", "--agent-id", "agent-x"])
        return rc, json.loads(buffer.getvalue()), published

    def test_claim_arbitration_loss_publishes_failed_mechanical_result(self):
        """Acceptance 1: mechanical stop => exactly-one Result v2, no PR/docs."""
        import native_v2_result as nvr

        rc, payload, published = self._run_stop(
            session_cls=None, resolver_side_effect=True)

        self.assertEqual(1, rc)
        stopped = payload["stopped"]
        self.assertEqual("B-CLAIM-ORCHESTRATION", stopped["code"])
        self.assertEqual(1, len(published), "exactly-one Result must be written")
        result = published[0]
        self.assertEqual(nvr.STATUS_FAILED_MECHANICAL, result["status"])
        self.assertEqual(self.DISPATCH, result["dispatch_id"])
        # pre-PR terminal: no PR/head identity
        self.assertIsNone(result.get("active_pr"))
        self.assertFalse(result.get("head_sha"))
        ev = result["evidence"]
        self.assertEqual("B-CLAIM-ORCHESTRATION", ev["machine_code"])
        self.assertEqual(self.START_SHA, ev["start_sha"])
        self.assertFalse(
            ev["claimed"],
            "stub raised before any Claim write, so evidence stays honest")
        self.assertFalse(ev["docs"])
        self.assertFalse(ev["pr"])
        self.assertTrue(result["owner_action_required"])

    def test_owner_pending_intake_discovers_the_mechanical_result(self):
        """Acceptance 2: Owner intake sees it with no human forwarding."""
        import native_v2_result as nvr
        import owner_v2

        rc, payload, published = self._run_stop(
            session_cls=None, resolver_side_effect=True)
        result = published[0]
        rendered = nvr.render_result(result)

        comments = [{"body": rendered}]
        readable, results = owner_v2._extract_results(comments)
        self.assertTrue(readable, "Result facts must be machine-readable")
        self.assertEqual(1, len(results))
        self.assertEqual(nvr.STATUS_FAILED_MECHANICAL,
                         results[0].get("status"))
        self.assertEqual(self.DISPATCH, results[0].get("dispatch_id"))

    def test_owner_intake_finds_result_among_dense_comment_history(self):
        """Acceptance 5: anchoring by current dispatch, not by truncation."""
        import native_v2_result as nvr
        import owner_v2

        other = "f" * 32
        noise = [{"body": "unrelated discussion %d" % i} for i in range(200)]
        older = nvr.render_result(nvr.build_result(
            issue=2638, work_goal_id="WG-2638", package_id="PKG-2638",
            dispatch_id=other, status=nvr.STATUS_FAILED_MECHANICAL,
            round=1, agent_id="local-senior-dev",
            evidence={"machine_code": "B-OLD", "docs": False, "pr": False}))
        current = nvr.render_result(nvr.build_result(
            issue=2638, work_goal_id="WG-2638", package_id="PKG-2638",
            dispatch_id=self.DISPATCH, status=nvr.STATUS_FAILED_MECHANICAL,
            round=1, agent_id="local-senior-dev",
            evidence={"machine_code": "B-CLAIM-ORCHESTRATION",
                      "docs": False, "pr": False}))
        comments = noise + [{"body": older}, {"body": current}]

        readable, results = owner_v2._extract_results(comments)
        self.assertTrue(readable)
        mine = [r for r in results if r.get("dispatch_id") == self.DISPATCH]
        self.assertEqual(1, len(mine),
                         "current-dispatch Result found despite dense history")
        self.assertEqual("B-CLAIM-ORCHESTRATION", mine[0]["evidence"][
            "machine_code"])

    def test_result_publication_failure_is_reported_not_swallowed(self):
        """A failed Result write must surface, never vanish silently."""
        import native_v2_production_session as nvps
        import native_v2_result as nvr

        c = self._control()
        import native_v2 as nv2
        import native_v2_continuation as cont

        def boom_publish(*args, **kwargs):
            raise nvr.ResultV2Error("Result write did not return comment id")

        def boom_claim(*args, **kwargs):
            raise cont.ContinuationError(
                "post-write arbitration lost (foreign/earlier won)")

        with mock.patch.object(nvps, "native_v2_queue_candidates",
                               return_value=[{"issue": 2638, "control": c,
                                             "control_code": wc.WC2_OK,
                                             "diagnosis": ""}]),                 mock.patch.object(nv2, "resolve_pre_claim",
                                  return_value=wc.ResolverDecision(
                                      wc.EXECUTE, mode="fresh",
                                      code="X-FRESH", reason="r")), \
                mock.patch.object(cont, "publish_claim_v2", boom_claim), \
                mock.patch.object(nvr, "publish_result", boom_publish), \
                mock.patch.object(nv2, "fetch_comments",
                                  lambda i, g=None: []), \
                mock.patch.object(nv2, "fetch_remote_main_sha",
                                  lambda t: self.START_SHA), \
                mock.patch.object(nvps, "_live_control", lambda i, t: c):
            buffer = io.StringIO()
            with redirect_stdout(buffer):
                rc = nvps.run_native_v2_session(
                    ["--issue", "2638", "--agent-id", "agent-x"])
        payload = json.loads(buffer.getvalue())
        stopped = payload["stopped"]
        self.assertEqual("B-CLAIM-ORCHESTRATION", stopped["code"])
        self.assertFalse(stopped["result_v2"]["published"])
        self.assertIn("error", stopped["result_v2"])


class OwnerIntakeGateAndGenerationIsolationTest(unittest.TestCase):
    """#2638 acceptance 3 and 4: the intake gate text and dispatch isolation."""

    def _repo_file(self, *parts):
        return Path(ROOT.parent.parent, *parts)

    def test_owner_pending_intake_gate_is_frozen_in_root_contract(self):
        """Acceptance 3: the forced intake order is part of the frozen rules."""
        agents = self._repo_file("AGENTS.md").read_text(encoding="utf-8")
        self.assertIn("Owner Pending Intake 强制入口（#2638）", agents)
        self.assertIn("pending_intake_after=0", agents)
        self.assertIn("禁止对同一 dispatch/action 重复派发", agents)

        rules = self._repo_file(".agents", "rules",
                                "autonomous-execution.md").read_text(
            encoding="utf-8")
        self.assertIn("## J. Owner Pending Intake 强制入口（#2638）", rules)
        for clause in ("J1 顺序固定", "J2 单一入口", "J3 禁止截断推断",
                       "J4 blocking 禁重发", "J5 mechanical stop",
                       "J6 Authority 来源不变", "J7 恢复不改 Claim 语义",
                       "J8 旧 generation 不污染新 dispatch"):
            self.assertIn(clause, rules, clause)
        # the frozen Claim arbitration semantics must stay untouched
        self.assertIn("earliest active Claim wins", rules)

    def test_recovery_to_new_dispatch_does_not_consume_old_generation(self):
        """Acceptance 4: dispositions/results stay bound to their dispatch."""
        import owner_disposition
        import native_v2_result as nvr

        old_dispatch = "1" * 32
        new_dispatch = "2" * 32
        old_result_id = "r-old"
        old_head = "c" * 40

        result_old = nvr.build_result(
            issue=2638, work_goal_id="WG", package_id="PKG",
            dispatch_id=old_dispatch, status=nvr.STATUS_FAILED_MECHANICAL,
            round=1, agent_id="local-senior-dev",
            evidence={"machine_code": "B-CLAIM-ORCHESTRATION",
                      "docs": False, "pr": False})

        # a disposition recorded against the OLD generation
        disp = owner_disposition.build_disposition(
            issue=2638, result_id=old_result_id, dispatch_id=old_dispatch,
            head_sha=old_head, owner_role="HR-03", action="review",
            next_stage="review", note="n")

        # the NEW generation must not be consumed by the old disposition
        consumed = owner_disposition.consume_generation(
            {"result_id": result_old["result_id"],
             "dispatch_id": new_dispatch,
             "head_sha": old_head}, [disp])
        self.assertIsNone(consumed,
                          "old disposition must not consume a new dispatch")
        # and the old generation is still consumed by its own disposition
        self.assertIsNotNone(
            owner_disposition.consume_generation(
                {"result_id": old_result_id, "dispatch_id": old_dispatch,
                 "head_sha": old_head}, [disp]))


class GenericModeMechanicalStopTest(unittest.TestCase):
    """#2638 review 5085780832 fix 2: generic mode closes the Owner loop too.

    Before this fix only explicit ``--issue`` sessions published the
    mechanical-stop Result v2; a generic self-discovery run that hit a Claim
    arbitration loss or a post-Claim BLOCK skipped the task silently and the
    Owner Pending Intake could not discover the failure without a human
    relay.
    """

    DISPATCH = "a" * 32
    START_SHA = "b" * 40

    def _control(self):
        return control(issue=2638, executor_profile="HR-DEV-01",
                       work_goal_id="WG-2638", package_id="PKG-2638",
                       dispatch_id=self.DISPATCH, round=1)

    def _run_generic(self, *, claim_error=None, post_decision=None,
                     results_after=()):
        """Run a generic (no --issue) session with faked resolvers."""
        import native_v2 as nv2
        import native_v2_production_session as nvps
        import native_v2_result as nvr

        c = self._control()
        published_results = []
        published_claims = []
        # the live comment record: the post-write arbitration fixture appends
        # the written Claim here BEFORE raising, mirroring the production
        # behaviour (write first, arbitrate afterwards)
        comments_db = [{"body": nvr.render_result(r)} for r in results_after]

        def fake_publish_result(issue, result, repo=None, gh_json=None,
                                **kw):
            published_results.append(result)
            return {"comment_id": 1, "result": result}

        def fake_read_comments(issue, gh_json=None):
            return list(comments_db)

        def fake_publish_claim(issue, claim, repo=None, gh_json=None, **kw):
            published_claims.append(claim)
            if claim_error is not None:
                # post-write arbitration loss: the Claim comment IS on the
                # record before the error surfaces
                payload = json.dumps(
                    {"huayan_claim_v2": dict(claim)}, sort_keys=True)
                comments_db.append({
                    "id": 99,
                    "body": ("<!-- huayan-claim:v2 -->\n```json\n"
                             + payload + "\n```")})
                raise claim_error
            return {"claim": dict(claim), "comment_id": 99}

        def fake_pre(issue, *, agent_id, executor_profile, gh_json):
            return wc.ResolverDecision(wc.EXECUTE, mode="fresh",
                                       code="X-FRESH", reason="r")

        def fake_post(issue, *, agent_id, executor_profile, gh_json):
            return post_decision or wc.ResolverDecision(
                wc.EXECUTE, mode="fresh", code="X-FRESH", reason="r")

        with mock.patch.object(nvps, "native_v2_queue_candidates",
                               return_value=[{"issue": 2638, "control": c,
                                             "control_code": wc.WC2_OK,
                                             "diagnosis": ""}]), \
                mock.patch.object(nv2, "resolve_pre_claim", fake_pre), \
                mock.patch.object(nv2, "resolve_post_claim", fake_post), \
                mock.patch.object(nv2, "fetch_remote_main_sha",
                                  lambda t: self.START_SHA), \
                mock.patch.object(nv2, "fetch_comments",
                                  fake_read_comments), \
                mock.patch.object(nvr, "publish_result",
                                  fake_publish_result), \
                mock.patch.object(nvps, "_live_control", lambda i, t: c), \
                mock.patch("native_v2_continuation.publish_claim_v2",
                           fake_publish_claim):
            buffer = io.StringIO()
            with redirect_stdout(buffer):
                rc = nvps.run_native_v2_session(
                ["--agent-id", "agent-x"])  # GENERIC
        payload = json.loads(buffer.getvalue())
        return rc, payload, published_results

    def test_generic_claim_arbitration_loss_publishes_result(self):
        import native_v2_continuation as cont
        import native_v2_result as nvr

        err = cont.ContinuationError(
            "post-write arbitration lost (foreign/earlier current-dispatch "
            "claim won)")
        rc, payload, published = self._run_generic(claim_error=err)

        self.assertEqual(0, rc, "generic mode continues, never aborts")
        self.assertEqual(1, len(published),
                         "exactly-one mechanical-stop Result in generic mode")
        result = published[0]
        self.assertEqual(nvr.STATUS_FAILED_MECHANICAL, result["status"])
        self.assertEqual(self.DISPATCH, result["dispatch_id"])
        self.assertIsNone(result.get("active_pr"))
        self.assertFalse(result.get("head_sha"))
        ev = result["evidence"]
        self.assertEqual("B-CLAIM-ORCHESTRATION", ev["machine_code"])
        self.assertTrue(ev["claimed"])
        self.assertTrue(ev["claim_id"])
        self.assertEqual(ev["claim_comment_id"], "99")
        self.assertFalse(ev["docs"])
        self.assertFalse(ev["pr"])
        # the agent identity is the concrete claimant, not the profile
        self.assertEqual("agent-x", result["agent_id"])
        self.assertNotEqual("HR-DEV-01", result["agent_id"],
                            "review 5085780832 fix 1: agent_id and "
                            "executor_profile must stay separable")

    def test_generic_post_claim_block_publishes_result(self):
        import native_v2_result as nvr

        post = wc.ResolverDecision(wc.BLOCK, code="B-DEPS-UNMET",
                                   reason="deps not met")
        rc, payload, published = self._run_generic(post_decision=post)

        self.assertEqual(0, rc)
        self.assertEqual(1, len(published))
        result = published[0]
        self.assertEqual(nvr.STATUS_FAILED_MECHANICAL, result["status"])
        self.assertEqual("B-DEPS-UNMET",
                         result["evidence"]["machine_code"])
        self.assertEqual(self.DISPATCH, result["dispatch_id"])
        self.assertIsNone(result.get("active_pr"))
        self.assertFalse(result.get("head_sha"))
        self.assertFalse(result["evidence"]["docs"])
        self.assertFalse(result["evidence"]["pr"])

    def test_generic_happy_path_publishes_no_mechanical_result(self):
        skip = wc.ResolverDecision(wc.SKIP, code="S-STATE:test",
                                   reason="not ready in fixture")
        rc, payload, published = self._run_generic(
            post_decision=skip)
        self.assertEqual(0, rc)
        self.assertEqual(0, len(published),
                         "a plain SKIP must not emit mechanical "
                         "results")

    def test_session_agent_id_stays_distinct_from_profile(self):
        """Review fix 1 at the session level: two different axes."""
        import native_v2 as nv2
        import native_v2_production_session as nvps

        c = self._control()
        decision = wc.ResolverDecision(wc.EXECUTE, mode="fresh",
                                       code="X-FRESH", reason="r")
        with mock.patch.object(nvps, "native_v2_queue_candidates",
                               return_value=[{"issue": 2638,
                                             "control": c,
                                             "control_code": wc.WC2_OK,
                                             "diagnosis": ""}]), \
                mock.patch.object(nv2, "resolve_pre_claim",
                                  return_value=decision) as pre:
            buffer = io.StringIO()
            with redirect_stdout(buffer):
                rc = nvps.run_native_v2_session(
                    ["--profile", "HR-03", "--no-claim"])
        self.assertEqual(0, rc)
        self.assertEqual("HR-03",
                         pre.call_args.kwargs["executor_profile"])
        self.assertEqual("local-senior-dev",
                         pre.call_args.kwargs["agent_id"],
                         "agent identity and capability profile are "
                         "different axes")


class PreClaimMechanicalResultVisibilityTest(ClaimInstanceIdentityTest):
    """#2644: pre-Claim mechanical STOP must publish exactly-one canonical
    Result v2 (failed-mechanical) before leaving the Issue, so Owner Pending
    Intake consumes the Developer stop without a human relay.

    UNREADABLE / CONFLICT / ORCHESTRATION publish in both explicit and generic
    mode (claimed=false, no Claim append).  FOREIGN publishes only in explicit
    mode (generic FOREIGN stays a frozen task-local SKIP that keeps scanning).
    Hermetic: every transport is faked.
    """

    def _run_vis(self, argv, *, claim_comments=(), candidates=None):
        rc, payload, caps = self._run(argv, claim_comments=claim_comments,
                                       candidates=candidates)
        return rc, payload, caps.get("published", []), caps

    def _broken_claim(self, agent_id="agent-x"):
        bad = dict(self._claim(agent_id=agent_id))
        del bad["start_sha"]
        return bad

    def test_explicit_unreadable_publishes_exactly_one_result(self):
        import native_v2_result as nvr

        rc, payload, published, _ = self._run_vis(
            ["--issue", "2545", "--agent-id", "agent-x"],
            claim_comments=[self._broken_claim()])
        self.assertEqual(1, rc)
        self.assertEqual("B-CLAIM-UNREADABLE", payload["stopped"]["code"])
        self.assertEqual(1, len(published), "exactly-one Result required")
        result = published[0]
        self.assertEqual(nvr.STATUS_FAILED_MECHANICAL, result["status"])
        self.assertIsNone(result.get("active_pr"))
        self.assertFalse(result.get("head_sha"))
        ev = result["evidence"]
        self.assertEqual("B-CLAIM-UNREADABLE", ev["machine_code"])
        self.assertEqual(self.START_SHA, ev["start_sha"])
        self.assertFalse(ev["claimed"])
        self.assertFalse(ev["docs"])
        self.assertFalse(ev["pr"])
        self.assertTrue(result["owner_action_required"])

    def test_explicit_conflict_publishes_exactly_one_result(self):
        import native_v2_result as nvr

        c1 = self._claim(agent_id="agent-x")
        c2 = self._claim(agent_id="agent-x")
        rc, payload, published, _ = self._run_vis(
            ["--issue", "2545", "--agent-id", "agent-x"],
            claim_comments=[c1, c2])
        self.assertEqual(1, rc)
        self.assertEqual("B-CLAIM-CONFLICT", payload["stopped"]["code"])
        self.assertEqual(1, len(published), "exactly-one Result required")
        result = published[0]
        self.assertEqual(nvr.STATUS_FAILED_MECHANICAL, result["status"])
        self.assertFalse(result["evidence"]["claimed"])

    def test_generic_unreadable_publishes_result_and_continues(self):
        import native_v2_result as nvr

        other = control(issue=2444, work_goal_id="WG-2444",
                        package_id="PKG-2444", dispatch_id="d" * 32, round=1)
        cands = [{"issue": 2545, "control": self._control(),
                  "control_code": wc.WC2_OK, "diagnosis": ""},
                 {"issue": 2444, "control": other,
                  "control_code": wc.WC2_OK, "diagnosis": ""}]
        rc, payload, published, caps = self._run_vis(
            ["--agent-id", "agent-x"],
            claim_comments=[self._broken_claim()], candidates=cands)
        self.assertEqual(0, rc)
        self.assertEqual(2444, payload["selected_issue"],
                         "generic keeps scanning the next candidate")
        blocked = [b for b in payload["task_local_blocks"]
                   if b.get("code") == "B-CLAIM-UNREADABLE"]
        self.assertEqual(1, len(blocked))
        self.assertEqual(1, len(published),
                         "blocked Issue gets exactly-one Result")
        self.assertEqual(nvr.STATUS_FAILED_MECHANICAL, published[0]["status"])
        self.assertEqual(1, len(caps["appended"]),
                         "the next eligible candidate is claimed normally")

    def test_explicit_foreign_publishes_canonical_fact(self):
        import native_v2_result as nvr

        foreign = self._claim(agent_id="other-instance")
        rc, payload, published, _ = self._run_vis(
            ["--issue", "2545", "--agent-id", "agent-x"],
            claim_comments=[foreign])
        self.assertEqual(1, rc)
        self.assertEqual("B-CLAIM-FOREIGN", payload["stopped"]["code"])
        self.assertEqual(1, len(published),
                         "explicit foreign termination must leave a canonical "
                         "consumable Result, not only stdout")
        self.assertEqual(nvr.STATUS_FAILED_MECHANICAL, published[0]["status"])
        self.assertFalse(published[0]["evidence"]["claimed"])

    def test_generic_foreign_stays_task_local_skip_no_result(self):
        foreign = self._claim(agent_id="other-instance")
        other = control(issue=2444, work_goal_id="WG-2444",
                        package_id="PKG-2444", dispatch_id="d" * 32, round=1)
        cands = [{"issue": 2545, "control": self._control(),
                  "control_code": wc.WC2_OK, "diagnosis": ""},
                 {"issue": 2444, "control": other,
                  "control_code": wc.WC2_OK, "diagnosis": ""}]
        rc, payload, published, caps = self._run_vis(
            ["--agent-id", "agent-x"],
            claim_comments=[foreign], candidates=cands)
        self.assertEqual(0, rc)
        self.assertEqual(2444, payload["selected_issue"],
                         "generic foreign stays task-local, scans next")
        blocked = [b for b in payload["task_local_blocks"]
                   if b.get("code") == "B-CLAIM-FOREIGN"]
        self.assertEqual(1, len(blocked))
        self.assertEqual([], published,
                         "generic FOREIGN emits no Result (frozen SKIP)")
        self.assertEqual(1, len(caps["appended"]),
                         "next candidate still claimed normally")


class PurePreResolverBlockResultTest(ClaimInstanceIdentityTest):
    """#2644 exact-head correction: a PURE pre-resolver ``resolve_pre_claim``
    BLOCK (returned BEFORE the append-side guard) must also leave exactly-one
    canonical Result v2, so the top-level ``pre.kind != EXECUTE`` exit is closed.

    These tests mock ``resolve_pre_claim`` itself to return BLOCK/WAIT/SKIP
    (via ``pre_by_issue`` / ``pre_decision``) and prove the mechanical Result is
    published before the append-side re-check is ever reached.  Frozen
    classification: B-CLAIM-FOREIGN in generic mode stays task-local (no
    Result, keep scanning); every other BLOCK publishes in both modes; plain
    SKIP/WAIT never publish a mechanical Result.
    """

    def _block(self, code, issue=2545, reason="r"):
        return wc.ResolverDecision(wc.BLOCK, code=code, reason=reason)

    def _other_issue(self):
        return {"issue": 2444, "control": control(
            issue=2444, work_goal_id="WG-2444", package_id="PKG-2444",
            dispatch_id="d" * 32, round=1),
            "control_code": wc.WC2_OK, "diagnosis": ""}

    def _run_vis(self, argv, *, claim_comments=(), candidates=None,
                 pre_decision=None, pre_by_issue=None):
        rc, payload, caps = self._run(
            argv, claim_comments=claim_comments, candidates=candidates,
            pre_decision=pre_decision, pre_by_issue=pre_by_issue)
        return rc, payload, caps.get("published", []), caps

    # ---- explicit pure pre-resolver BLOCK -> Result + STOP --------------- #
    def test_explicit_pure_unreadable_block_result_then_stop(self):
        import native_v2_result as nvr
        rc, payload, published, caps = self._run_vis(
            ["--issue", "2545", "--agent-id", "agent-x"],
            pre_decision=self._block("B-CLAIM-UNREADABLE"))
        self.assertEqual(1, rc)
        self.assertEqual("B-CLAIM-UNREADABLE", payload["stopped"]["code"])
        self.assertEqual(1, len(published), "exactly-one Result required")
        result = published[0]
        self.assertEqual(nvr.STATUS_FAILED_MECHANICAL, result["status"])
        self.assertFalse(result["evidence"]["claimed"])
        self.assertIsNone(result.get("active_pr"))
        self.assertFalse(result.get("head_sha"))
        self.assertFalse(result["evidence"]["docs"])
        self.assertFalse(result["evidence"]["pr"])
        self.assertEqual([], caps["appended"],
                         "explicit pre-resolver BLOCK appends no Claim")

    def test_explicit_pure_conflict_block_result_then_stop(self):
        import native_v2_result as nvr
        rc, payload, published, caps = self._run_vis(
            ["--issue", "2545", "--agent-id", "agent-x"],
            pre_decision=self._block("B-CLAIM-CONFLICT"))
        self.assertEqual(1, rc)
        self.assertEqual("B-CLAIM-CONFLICT", payload["stopped"]["code"])
        self.assertEqual(1, len(published))
        self.assertEqual(nvr.STATUS_FAILED_MECHANICAL, published[0]["status"])
        self.assertFalse(published[0]["evidence"]["claimed"])
        self.assertEqual([], caps["appended"])

    def test_explicit_pure_foreign_block_result_then_stop(self):
        import native_v2_result as nvr
        rc, payload, published, caps = self._run_vis(
            ["--issue", "2545", "--agent-id", "agent-x"],
            pre_decision=self._block("B-CLAIM-FOREIGN"))
        self.assertEqual(1, rc)
        self.assertEqual("B-CLAIM-FOREIGN", payload["stopped"]["code"])
        self.assertEqual(1, len(published),
                         "explicit foreign pre-resolver termination must leave "
                         "a canonical consumable Result")
        self.assertEqual(nvr.STATUS_FAILED_MECHANICAL, published[0]["status"])
        self.assertFalse(published[0]["evidence"]["claimed"])
        self.assertEqual([], caps["appended"])

    def test_explicit_pure_other_mechanical_block_result_then_stop(self):
        # a non-claim control-plane BLOCK (e.g. PR facts) must also close.
        import native_v2_result as nvr
        rc, payload, published, _ = self._run_vis(
            ["--issue", "2545", "--agent-id", "agent-x"],
            pre_decision=self._block("B-PR-WRONG-BASE"))
        self.assertEqual(1, rc)
        self.assertEqual("B-PR-WRONG-BASE", payload["stopped"]["code"])
        self.assertEqual(1, len(published))
        self.assertEqual(nvr.STATUS_FAILED_MECHANICAL, published[0]["status"])

    # ---- generic pure pre-resolver BLOCK -> Result + continue ------------ #
    def test_generic_pure_unreadable_result_then_continue(self):
        import native_v2_result as nvr
        cands = [{"issue": 2545, "control": self._control(),
                  "control_code": wc.WC2_OK, "diagnosis": ""},
                 self._other_issue()]
        rc, payload, published, caps = self._run_vis(
            ["--agent-id", "agent-x"], candidates=cands,
            pre_by_issue={2545: self._block("B-CLAIM-UNREADABLE")})
        self.assertEqual(0, rc)
        self.assertEqual(2444, payload["selected_issue"],
                         "generic keeps scanning the next candidate")
        blocked = [b for b in payload["task_local_blocks"]
                   if b.get("code") == "B-CLAIM-UNREADABLE"]
        self.assertEqual(1, len(blocked))
        self.assertEqual(1, len(published),
                         "blocked Issue gets exactly-one Result")
        self.assertEqual(nvr.STATUS_FAILED_MECHANICAL, published[0]["status"])
        self.assertEqual(1, len(caps["appended"]),
                         "next eligible candidate is claimed normally")

    def test_generic_pure_conflict_result_then_continue(self):
        cands = [{"issue": 2545, "control": self._control(),
                  "control_code": wc.WC2_OK, "diagnosis": ""},
                 self._other_issue()]
        rc, payload, published, caps = self._run_vis(
            ["--agent-id", "agent-x"], candidates=cands,
            pre_by_issue={2545: self._block("B-CLAIM-CONFLICT")})
        self.assertEqual(0, rc)
        self.assertEqual(2444, payload["selected_issue"])
        self.assertEqual(1, len(published))
        self.assertEqual(1, len(caps["appended"]))

    def test_generic_pure_foreign_no_result_then_continue(self):
        cands = [{"issue": 2545, "control": self._control(),
                  "control_code": wc.WC2_OK, "diagnosis": ""},
                 self._other_issue()]
        rc, payload, published, caps = self._run_vis(
            ["--agent-id", "agent-x"], candidates=cands,
            pre_by_issue={2545: self._block("B-CLAIM-FOREIGN")})
        self.assertEqual(0, rc)
        self.assertEqual(2444, payload["selected_issue"])
        blocked = [b for b in payload["task_local_blocks"]
                   if b.get("code") == "B-CLAIM-FOREIGN"]
        self.assertEqual(1, len(blocked))
        self.assertEqual([], published,
                         "generic FOREIGN emits no Result (frozen occupied/skip)")
        self.assertEqual(1, len(caps["appended"]))

    # ---- plain SKIP / WAIT never publish a mechanical Result ------------- #
    def test_explicit_pure_skip_no_mechanical_result(self):
        rc, payload, published, caps = self._run_vis(
            ["--issue", "2545", "--agent-id", "agent-x"],
            pre_decision=wc.ResolverDecision(wc.SKIP, code="S-NO-WC",
                                             reason="no WC"))
        self.assertEqual(0, rc)
        self.assertEqual([], published,
                         "plain SKIP never publishes a mechanical Result")
        self.assertEqual([], caps["appended"])

    def test_explicit_pure_wait_no_mechanical_result(self):
        rc, payload, published, caps = self._run_vis(
            ["--issue", "2545", "--agent-id", "agent-x"],
            pre_decision=wc.ResolverDecision(wc.WAIT, code="W-REVIEW",
                                             reason="waiting review"))
        self.assertEqual(0, rc)
        self.assertEqual([], published,
                         "plain WAIT never publishes a mechanical Result")
        self.assertEqual([], caps["appended"])


if __name__ == "__main__":
    unittest.main()
