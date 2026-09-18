from __future__ import annotations

import datetime as dt
import sys
import unittest
import unittest.mock
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import check_claim_arbitration as cca  # noqa: E402
import self_discovery_core as sdc  # noqa: E402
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


def admission(ok=True, code="SA-PASS"):
    return wc.StructuralAdmissionResult(ok, code, "")


def resolver_input(**over):
    base = dict(
        control=control(), control_code=wc.WC2_OK, control_diagnosis="",
        admission=admission(), dependency_facts_readable=True,
        dependencies_met=True, claim_facts_readable=True, claims=(),
        result_facts_readable=True, results=(), pr_facts_readable=True,
        open_prs=(), branch_facts_readable=True, canonical_branch_exists=False,
        canonical_branch="governance/1-WG-T", ancestry_facts_readable=True,
        ancestry_proven=False, default_branch="main",
        agent_id="agent-A", executor_profile="HR-DEV-01",
        stage=wc.STAGE_PRE_CLAIM, now=dt.datetime(2026, 9, 1, tzinfo=dt.timezone.utc))
    base.update(over)
    return wc.ResolverInput(**base)


def claim(**over):
    base = dict(
        schema_version=2, claim_id="claim-1", issue=1, package_id="PKG-T",
        dispatch_id="a" * 32, agent_id="agent-A",
        claimed_at="2026-09-01T00:00:00+00:00",
        lease_until="2026-09-02T00:00:00+00:00", round=1,
        start_sha="b" * 40)
    base.update(over)
    return base


NOW = dt.datetime(2026, 9, 1, 12, tzinfo=dt.timezone.utc)


class ClaimV2SchemaTest(unittest.TestCase):
    def test_validate_exact_fields(self):
        inner = cca.validate_claim_v2(claim())
        self.assertEqual(2, inner["schema_version"])
        self.assertEqual("a" * 32, inner["dispatch_id"])

    def test_unknown_or_missing_field_fails(self):
        bad = claim(ghost=1)
        with self.assertRaises(cca.ClaimError):
            cca.validate_claim_v2(bad)
        incomplete = {k: v for k, v in claim().items() if k != "start_sha"}
        with self.assertRaises(cca.ClaimError):
            cca.validate_claim_v2(incomplete)

    def test_bad_identity_fields_fail(self):
        for over in ({"dispatch_id": "zz"}, {"start_sha": "zz"},
                     {"schema_version": 1}, {"issue": 0}, {"round": -1}):
            with self.subTest(over=over):
                with self.assertRaises(cca.ClaimError):
                    cca.validate_claim_v2(claim(**over))

    def test_arbitrate_v2_deterministic_and_scoped(self):
        winner = cca.arbitrate_v2([claim(claim_id="b"), claim(claim_id="a")], NOW)
        self.assertEqual("a", winner["claim_id"])
        with self.assertRaises(cca.ClaimError):
            cca.arbitrate_v2([claim(), claim(issue=2)], NOW)
        self.assertIsNone(cca.arbitrate_v2([], NOW))
        # expired claims never win
        self.assertIsNone(cca.arbitrate_v2(
            [claim(lease_until="2026-08-01T00:00:00+00:00")], NOW))

    def test_comment_roundtrip(self):
        import json
        body = (f"{cca.CLAIM_V2_MARKER}\n```json\n"
                + json.dumps({cca.CLAIM_V2_PAYLOAD_KEY: claim()})
                + "\n```")
        data = cca.parse_claim_v2_comment(body)
        self.assertEqual(claim()["claim_id"], data["claim_id"])
        self.assertIsNone(cca.parse_claim_v2_comment("no marker"))
        with self.assertRaises(cca.ClaimError):
            cca.parse_claim_v2_comment(cca.CLAIM_V2_MARKER + "\n```json\n{}\n```")


class NativeQueueTest(unittest.TestCase):
    def _item(self, issue=1, **over):
        ctl_over = {k[4:]: v for k, v in over.items() if k.startswith("ctl_")}
        item_over = {k: v for k, v in over.items() if not k.startswith("ctl_")}
        item = dict(issue=issue, open=True, control=control(**ctl_over),
                    control_code=wc.WC2_OK, admission=admission(),
                    dependencies_met=True)
        item.update(item_over)
        return item

    def test_priority_ordering_deterministic(self):
        items = [self._item(3, ctl_priority="P1", ctl_queue_order=5),
                 self._item(1, ctl_priority="P0", ctl_queue_order=9),
                 self._item(2, ctl_priority="P1", ctl_queue_order=1)]
        eligible, excluded = wc.native_queue(items, "HR-DEV-01")
        self.assertEqual([1, 2, 3], [it["issue"] for it in eligible])
        self.assertEqual([], excluded)

    def test_eligibility_gate_fails_closed(self):
        cases = [
            (self._item(4, open=False), "ISSUE-NOT-OPEN"),
            (self._item(5, control_code=wc.WC2_MISSING, control=None),
             "NO-WORK-CONTROL"),
            (self._item(6, control_code=wc.WC2_DUPLICATE, control=None),
             "WC-INVALID:WC2-DUPLICATE"),
            (self._item(7, ctl_state=wc.STATE_BLOCKED), "STATE:blocked"),
            (self._item(8, ctl_executor_profile="HR-03"), "EXECUTOR-MISMATCH"),
            (self._item(9, ctl_route=""), "ROUTE-MISSING"),
            (self._item(10, ctl_owner_gate="pending"), "OWNER-GATE-NOT-EXECUTABLE"),
            (self._item(11, dependencies_met=False), "DEPENDENCIES-UNMET"),
            (self._item(12, admission=admission(False, "SA-PARENT-DRIFT")),
             "ADMISSION:SA-PARENT-DRIFT"),
        ]
        for item, code in cases:
            with self.subTest(code=code):
                eligible, excluded = wc.native_queue([item], "HR-DEV-01")
                self.assertEqual([], eligible)
                self.assertEqual(code, excluded[0]["code"])


class ResolverTest(unittest.TestCase):
    def test_fresh_execute(self):
        d = wc.resolve(resolver_input())
        self.assertEqual(wc.EXECUTE, d.kind)
        self.assertEqual("fresh", d.mode)

    def test_same_resolver_pre_and_post_claim(self):
        pre = wc.resolve(resolver_input())
        post_input = resolver_input(stage=wc.STAGE_POST_CLAIM,
                                    claims=(claim(),))
        post = wc.resolve(post_input)
        self.assertEqual(pre.kind, post.kind)
        self.assertEqual(pre.mode, post.mode)

    def test_post_claim_requires_own_current_claim(self):
        with self.subTest(case="missing"):
            d = wc.resolve(resolver_input(stage=wc.STAGE_POST_CLAIM))
            self.assertEqual(wc.BLOCK, d.kind)
            self.assertEqual("B-CLAIM-MISSING", d.code)
        with self.subTest(case="foreign"):
            d = wc.resolve(resolver_input(stage=wc.STAGE_POST_CLAIM,
                                          claims=(claim(agent_id="agent-B"),)))
            self.assertEqual("B-CLAIM-FOREIGN", d.code)
        with self.subTest(case="stale round"):
            d = wc.resolve(resolver_input(stage=wc.STAGE_POST_CLAIM,
                                          claims=(claim(round=2),)))
            self.assertEqual("B-CLAIM-STALE-ROUND", d.code)

    def test_must_fail_matrix(self):
        cases = [
            (resolver_input(control_code=wc.WC2_MALFORMED, control=None),
             "B-WC-WC2-MALFORMED"),
            (resolver_input(control=control(state=wc.STATE_CANCELLED)),
             "B-FROZEN"),
            (resolver_input(control=control(state=wc.STATE_NEEDS_DECISION)),
             "S-STATE:needs-decision"),
            (resolver_input(admission=admission(False, "SA-ITEM-NOT-EXACTLY-ONCE")),
             "B-ADMISSION:SA-ITEM-NOT-EXACTLY-ONCE"),
            (resolver_input(dependency_facts_readable=False), "B-DEP-UNREADABLE"),
            (resolver_input(dependencies_met=False), "S-DEPS-UNMET"),
            (resolver_input(result_facts_readable=False), "B-RESULT-UNREADABLE"),
            (resolver_input(claim_facts_readable=False), "B-CLAIM-UNREADABLE"),
            (resolver_input(pr_facts_readable=False), "B-PR-UNREADABLE"),
            (resolver_input(branch_facts_readable=False), "B-BRANCH-UNREADABLE"),
            (resolver_input(claims=(claim(agent_id="agent-B"),)),
             "B-CLAIM-FOREIGN"),
            (resolver_input(open_prs=(
                {"number": 9, "base": "main", "head": "x", "head_sha": "c" * 40},
                {"number": 10, "base": "main", "head": "x", "head_sha": "d" * 40})),
             "B-PR-DUPLICATE"),
            (resolver_input(open_prs=(
                {"number": 9, "base": "develop", "head": "x", "head_sha": "c" * 40},)),
             "B-PR-WRONG-BASE"),
            (resolver_input(control=control(mode=wc.MODE_CORRECTION,
                                            correction={"pr": 9,
                                                        "reviewed_head": "c" * 40,
                                                        "instruction_ref": "x"}),
                            canonical_branch_exists=True,
                            ancestry_proven=True,
                            open_prs=({"number": 8, "base": "main", "head": "x",
                                       "head_sha": "c" * 40},)),
             "B-CORRECTION-STALE"),
        ]
        for inp, code in cases:
            with self.subTest(code=code):
                d = wc.resolve(inp)
                self.assertEqual(code, d.code)

    def test_wait_review_and_owner_action(self):
        d = wc.resolve(resolver_input(results=(
            {"dispatch_id": "a" * 32, "status": "waiting-review"},)))
        self.assertEqual(wc.WAIT, d.kind)
        self.assertEqual(wc.WAIT_REVIEW, d.phase)
        d = wc.resolve(resolver_input(results=(
            {"dispatch_id": "a" * 32, "status": "blocked"},)))
        self.assertEqual(wc.WAIT, d.kind)
        self.assertEqual(wc.WAIT_OWNER_ACTION, d.phase)

    def test_result_conflict_blocks(self):
        d = wc.resolve(resolver_input(results=(
            {"dispatch_id": "a" * 32, "status": "blocked"},
            {"dispatch_id": "a" * 32, "status": "waiting-review"})))
        self.assertEqual("B-RESULT-CONFLICT", d.code)

    def test_resume_requires_proven_ancestry(self):
        ctl = control(mode=wc.MODE_RESUME, revision=2, round=2)
        d = wc.resolve(resolver_input(control=ctl, canonical_branch_exists=True,
                                      ancestry_proven=False))
        self.assertEqual("B-ANCESTRY", d.code)
        d = wc.resolve(resolver_input(control=ctl, canonical_branch_exists=True,
                                      ancestry_proven=True))
        self.assertEqual(wc.EXECUTE, d.kind)
        d = wc.resolve(resolver_input(control=ctl, canonical_branch_exists=False))
        self.assertEqual("B-BRANCH-MISSING", d.code)

    def test_fresh_existing_branch_requires_ancestry_proof(self):
        d = wc.resolve(resolver_input(canonical_branch_exists=True,
                                      ancestry_proven=False))
        self.assertEqual("B-ANCESTRY", d.code)
        d = wc.resolve(resolver_input(canonical_branch_exists=True,
                                      ancestry_proven=True))
        self.assertEqual(wc.EXECUTE, d.kind)

    def test_pre_claim_foreign_active_claim_blocks(self):
        d = wc.resolve(resolver_input(claims=(claim(agent_id="agent-B",
                                                   claim_id="z"),)))
        self.assertEqual("B-CLAIM-FOREIGN", d.code)
        # own active claim does not block a pre-claim re-entry
        d = wc.resolve(resolver_input(claims=(claim(),)))
        self.assertEqual(wc.EXECUTE, d.kind)

    def test_static_proof_no_legacy_fallback(self):
        for name in ("native_v2", "agent_governance.work_control_v2"):
            src = Path(ROOT / (name.replace(".", "/") + ".py")).read_text(
                encoding="utf-8")
            self.assertNotIn("select_next_package", src, name)
            self.assertNotIn("machine_state", src.replace(
                "machine-state", ""), name)

    # ---- #2629: executor capability filter in the ONE resolver ---------- #
    def test_matching_profile_reaches_execute(self):
        d = wc.resolve(resolver_input())  # HR-DEV-01 == HR-DEV-01
        self.assertEqual(wc.EXECUTE, d.kind)
        self.assertEqual("fresh", d.mode)

    def test_mismatched_profile_skips_not_execute(self):
        d = wc.resolve(resolver_input(executor_profile="HR-03"))
        self.assertEqual(wc.SKIP, d.kind)
        self.assertEqual("S-EXECUTOR-MISMATCH", d.code)

    def test_mismatched_profile_post_claim_still_cannot_execute(self):
        d = wc.resolve(resolver_input(
            stage=wc.STAGE_POST_CLAIM, claims=(claim(),),
            executor_profile="HR-03"))
        self.assertEqual(wc.SKIP, d.kind)
        self.assertEqual("S-EXECUTOR-MISMATCH", d.code)
        self.assertNotEqual(wc.EXECUTE, d.kind)

    def test_empty_session_profile_fails_closed(self):
        d = wc.resolve(resolver_input(executor_profile=""))
        self.assertEqual(wc.SKIP, d.kind)
        self.assertEqual("S-EXECUTOR-MISMATCH", d.code)

    def test_capability_compares_profile_not_agent_id(self):
        # same executor_profile but different agent_id must still EXECUTE
        d = wc.resolve(resolver_input(agent_id="local-senior-dev"))
        self.assertEqual(wc.EXECUTE, d.kind)
        # different profile but same agent_id must SKIP
        d2 = wc.resolve(resolver_input(agent_id="local-senior-dev",
                                       executor_profile="HR-03"))
        self.assertEqual("S-EXECUTOR-MISMATCH", d2.code)


class ExecutorCapabilitySinglePredicateTest(unittest.TestCase):
    """#2629: resolver and native_queue share ONE capability predicate."""

    def test_single_predicate_is_the_only_comparison(self):
        from agent_governance import work_control_v2 as mod
        src = Path(mod.__file__).read_text(encoding="utf-8")
        # the ONLY profile comparison in both paths must be executor_matches()
        body_without_comment = "\n".join(
            ln for ln in src.splitlines()
            if not ln.lstrip().startswith("#"))
        self.assertNotIn(
            "control.executor_profile != executor_profile",
            body_without_comment,
            "native_queue must not keep a second inline profile comparison")
        self.assertIn("executor_matches(", body_without_comment)

    def test_native_queue_mismatch_delegates_to_predicate(self):
        items = [
            {"issue": 1, "open": True, "control": control(
                executor_profile="HR-DEV-01"),
             "control_code": wc.WC2_OK, "admission": admission(),
             "dependencies_met": True},
            {"issue": 2, "open": True, "control": control(
                executor_profile="HR-03"),
             "control_code": wc.WC2_OK, "admission": admission(),
             "dependencies_met": True},
            {"issue": 3, "open": True, "control": control(
                executor_profile="HR-DEV-01"),
             "control_code": wc.WC2_OK, "admission": admission(),
             "dependencies_met": True},
        ]
        eligible, excluded = wc.native_queue(items, "HR-DEV-01")
        self.assertEqual([1, 3], [it["issue"] for it in eligible])
        self.assertEqual([{"issue": 2, "code": "EXECUTOR-MISMATCH"}], excluded)
        # an empty session profile fails everything closed (no silent pass)
        eligible2, excluded2 = wc.native_queue(items, "")
        self.assertEqual([], eligible2)
        self.assertEqual(3, len(excluded2))
        self.assertTrue(all(e["code"] == "EXECUTOR-MISMATCH"
                            for e in excluded2))


class ReadOnlyExtractionTest(unittest.TestCase):
    def test_self_discovery_v2_helpers_read_only(self):
        import json
        body = wc.render_work_control(control())
        ctl, code, diag = sdc.extract_work_control_v2(body)
        self.assertEqual(wc.WC2_OK, code, diag)
        self.assertEqual("WG-T", ctl.work_goal_id)

        claim_body = (f"{cca.CLAIM_V2_MARKER}\n```json\n"
                      + json.dumps({cca.CLAIM_V2_PAYLOAD_KEY: claim()})
                      + "\n```")
        readable, claims = sdc.extract_claim_v2_facts([{"body": claim_body}])
        self.assertTrue(readable)
        self.assertEqual(1, len(claims))

        # #2686: Result v2 has ONE canonical definition, so the read-only
        # projection consumes a schema-exact record (the previous fixture was a
        # minimal dict that only the deleted lenient parser accepted).
        import native_v2_result as nvr
        result_body = nvr.render_result(nvr.build_result(
            issue=2686, work_goal_id="WG-T", package_id="PKG-T",
            dispatch_id="a" * 32, status=nvr.STATUS_WAITING_REVIEW, round=1,
            agent_id="agent-read-only-test",
            evidence={"machine_code": "B-READ-ONLY-TEST"},
            required_evidence=(),
            active_pr=42, head_sha="b" * 40))
        readable, results = sdc.extract_result_v2_facts([{"body": result_body}])
        self.assertTrue(readable)
        self.assertEqual(1, len(results))
        self.assertEqual("a" * 32, results[0]["dispatch_id"])

        readable, results = sdc.extract_result_v2_facts(
            [{"body": sdc.RESULT_V2_MARKER + " broken"}])
        self.assertFalse(readable)


class _Recorder:
    """Record every gh argv and replay canned payloads in order."""

    def __init__(self, payloads):
        self.payloads = list(payloads)
        self.calls = []

    def __call__(self, cmd, context):
        self.calls.append((list(cmd), context))
        if not self.payloads:
            raise AssertionError("unexpected gh call: %r" % (cmd,))
        return self.payloads.pop(0)


def _argv_has_get(cmd):
    return "--method" in cmd and cmd[cmd.index("--method") + 1] == "GET"


class _WriteRecorder:
    """Capture write argv; echo the published body back only after the write.

    ``read_comments`` must look empty before the write (otherwise the
    publishers short-circuit as exact duplicates) and must contain the exact
    published body afterwards (otherwise the post-write readback fails).
    """

    def __init__(self, comment_id=11, issue_body=None):
        self.calls = []
        self.bodies = []
        self.comment_id = comment_id
        #: Body returned for non-write (Issue) reads, so the publication
        #: boundary's fresh-generation verification has canonical facts.
        self.issue_body = issue_body

    def __call__(self, cmd, context):
        self.calls.append((list(cmd), context))
        is_write = any(isinstance(arg, str) and arg.startswith("body=")
                       for arg in cmd)
        for arg in cmd:
            if isinstance(arg, str) and arg.startswith("body="):
                self.bodies.append(arg[len("body="):])
        if not is_write and self.issue_body is not None:
            return {"id": self.comment_id, "number": 1, "state": "open",
                    "body": self.issue_body}
        return {"id": self.comment_id}

    def read_comments(self, issue):
        if not self.bodies:
            return []
        return [{"body": self.bodies[-1]}]


class ReadTransportMethodTest(unittest.TestCase):
    """#2626: read-only REST transport must pin GET explicitly.

    ``gh api`` infers POST when field args are present and no method is
    pinned; the comments endpoint then answers HTTP 422 and the open-PR
    search answers HTTP 404. These tests assert the argv shape, which the
    previous unit mocks (returning canned JSON without executing ``gh``)
    could never catch.
    """

    def test_fetch_comments_pins_get_and_paginates(self):
        import native_v2 as nv

        rec = _Recorder([[{"id": 1}] * 100, [{"id": 2}]])
        comments = nv.fetch_comments(2545, rec)

        self.assertEqual(101, len(comments))
        self.assertEqual(2, len(rec.calls))
        for cmd, _ in rec.calls:
            self.assertTrue(
                _argv_has_get(cmd),
                "read-only comments request must pin GET, got %r" % (cmd,))
            self.assertIn("-f", cmd)
        self.assertIn("page=1", rec.calls[0][0])
        self.assertIn("page=2", rec.calls[1][0])
        self.assertIn("per_page=100", rec.calls[0][0])
        # endpoint identity is unchanged by the hotfix
        self.assertIn("repos/skawu/huayan/issues/2545/comments",
                      rec.calls[0][0])

    def test_fetch_open_prs_pins_get(self):
        import native_v2 as nv

        rec = _Recorder([{"items": []}])
        readable, prs = nv.fetch_open_prs(2545, rec)

        self.assertTrue(readable)
        self.assertEqual([], prs)
        self.assertEqual(1, len(rec.calls))
        cmd = rec.calls[0][0]
        self.assertTrue(
            _argv_has_get(cmd),
            "read-only search request must pin GET, got %r" % (cmd,))
        self.assertIn("search/issues", cmd)
        self.assertIn("-f", cmd)

    def test_fetch_comments_non_list_payload_fails_closed(self):
        import native_v2 as nv

        rec = _Recorder([{"message": "Not Found"}])
        with self.assertRaises(nv.NativeV2Error):
            nv.fetch_comments(2545, rec)

    def test_fetch_open_prs_unreadable_fails_closed(self):
        import native_v2 as nv

        def boom(cmd, context):
            raise nv.NativeV2Error("gh failed [%s]: HTTP 404" % context)

        readable, prs = nv.fetch_open_prs(2545, boom)
        self.assertFalse(readable)
        self.assertEqual([], prs)

    def test_result_claim_disposition_acceptance_writes_stay_writes(self):
        """Regression: the hotfix must not rewrite production write paths."""
        import acceptance_decision as acc
        import native_v2_continuation as cont
        import native_v2_result as nvr
        import owner_disposition as disp

        dispatch = "a" * 32
        result = nvr.build_result(
            issue=1, work_goal_id="WG-T", package_id="PKG-T",
            dispatch_id=dispatch, status=nvr.STATUS_WAITING_REVIEW, round=1,
            agent_id="agent-A", evidence={"k": "v"}, required_evidence=(),
            active_pr=7, head_sha="c" * 40)
        rendered = nvr.render_result(result)

        # Result v2 write.  The live Issue must carry the SAME generation the
        # Result binds to, because publication re-verifies against fresh facts.
        from agent_governance import work_control_v2 as _wc
        live_ctl = _wc.WorkControlV2(
            revision=1, work_goal_id="WG-T", issue=1, package_id="PKG-T",
            state=_wc.STATE_READY, dispatch_id=dispatch, round=1, max_rounds=3,
            mode=_wc.MODE_FRESH, priority="P1", queue_order=1,
            executor_profile="HR-DEV-01", route="generic",
            dependencies={"issues": []}, base_policy="protected-main",
            owner_gate="not-required", planned_exit="waiting-review",
            correction=None)
        rec = _WriteRecorder(11, issue_body=_wc.render_work_control(live_ctl))
        nvr.publish_result(1, result, repo="skawu/huayan", gh_json=rec,
                           read_comments=rec.read_comments,
                           read_issue=lambda i: {"state": "open",
                                                 "body": _wc.render_work_control(live_ctl)},
                           expected_revision=live_ctl.revision)
        self.assertTrue(rec.calls, "Result publish must issue a write")
        self.assertTrue(any(not _argv_has_get(c) for c, _ in rec.calls),
                        "Result write must not be downgraded to GET")

        # Claim v2 write
        rec = _WriteRecorder(12)
        cont.publish_claim_v2(1, claim(), repo="skawu/huayan", gh_json=rec,
                              read_comments=rec.read_comments)
        self.assertTrue(rec.calls, "Claim publish must issue a write")
        self.assertTrue(any(not _argv_has_get(c) for c, _ in rec.calls),
                        "Claim write must not be downgraded to GET")

        # Owner Disposition write
        rec = _WriteRecorder(13)
        disp.publish_disposition(
            1, disp.build_disposition(
                issue=1, result_id=result["result_id"], dispatch_id=dispatch,
                head_sha="c" * 40, owner_role="HR-05",
                action="review", next_stage="review", note="n"),
            repo="skawu/huayan", gh_json=rec, read_comments=rec.read_comments)
        self.assertTrue(rec.calls, "Disposition publish must issue a write")
        self.assertTrue(any(not _argv_has_get(c) for c, _ in rec.calls),
                        "Disposition write must not be downgraded to GET")

        # Acceptance Decision write
        rec = _WriteRecorder(14)
        acc.publish_decision(
            1,
            acc.build_decision(issue=1, result_id=result["result_id"],
                               dispatch_id=dispatch, active_pr=7,
                               head_sha="c" * 40, acceptance_role="HR-05",
                               verdict="PASS", note="n"),
            repo="skawu/huayan", configured_acceptance_role="HR-05",
            current_result=result, gh_json=rec,
            read_comments=rec.read_comments)
        self.assertTrue(rec.calls, "Acceptance publish must issue a write")
        self.assertTrue(any(not _argv_has_get(c) for c, _ in rec.calls),
                        "Acceptance write must not be downgraded to GET")

        # the rendered Result payload is untouched by the transport fix
        self.assertEqual(rendered, nvr.render_result(result))


class TestTransportBoundedRetry(unittest.TestCase):
    """AER-08 (#2667) R1 + #2687 R2: the bounded retry/stall policy is OWNED by
    the ONE Store boundary; ``native_v2._gh_json`` is a thin adapter over it.

    Deterministic fake transport only; zero live GitHub network.
    """

    def _runner(self, outcomes):
        calls = []

        def runner(argv, **kwargs):
            calls.append(list(argv))
            outcome = outcomes[min(len(calls) - 1, len(outcomes) - 1)]
            return outcome(argv, **kwargs)

        return runner, calls

    def _result(self, rc=0, stdout="{}", stderr="", stalled=False,
                stall_seconds=0.0):
        return type("R", (), {"rc": rc, "stdout": stdout, "stderr": stderr,
                              "timed_out": False, "elapsed": 0.0,
                              "heartbeat_count": 0, "classification": "PASS",
                              "output_tail": "",
                              "stalled": stalled,
                              "stall_seconds": stall_seconds})()

    def test_runtime_stall_fails_closed_without_retry(self):
        """#2687 R2: a runtime no-progress verdict is never masked by retry."""
        import native_v2 as nv
        from agent_governance import github_store as gs

        runner, calls = self._runner([
            lambda argv, **kw: self._result(0, '{"ok": 1}', stalled=True,
                                            stall_seconds=3.0),
        ])
        with unittest.mock.patch.object(gs.obs, "run_observable",
                                        side_effect=runner):
            with self.assertRaises(nv.NativeV2Error):
                nv._gh_json(["gh", "api", "x"], "ctx")
        self.assertEqual(len(calls), 1, "a silent stall is not retried")

    def test_transport_arms_the_runtime_no_progress_predicate(self):
        """The Store arms the primitive's runtime stop predicate (<3s budget)."""
        import native_v2 as nv
        from agent_governance import github_store as gs

        captured = []

        def runner(argv, **kwargs):
            captured.append(kwargs)
            return self._result(0, '{"ok": 1}')

        with unittest.mock.patch.object(gs.obs, "run_observable",
                                        side_effect=runner):
            nv._gh_json(["gh", "api", "x"], "ctx")
        self.assertEqual(1, len(captured))
        self.assertEqual(gs.TransportPolicy().stall_timeout_s,
                         captured[0].get("no_progress_limit"))

    def test_transient_failure_then_success_no_terminal(self):
        import native_v2 as nv
        from agent_governance import github_store as gs

        runner, calls = self._runner([
            lambda argv, **kw: self._result(1, "", "conn refused"),
            lambda argv, **kw: self._result(0, '{"ok": 1}'),
        ])
        with unittest.mock.patch.object(gs.obs, "run_observable",
                                        side_effect=runner):
            out = nv._gh_json(["gh", "api", "x"], "ctx")
        self.assertEqual(out, {"ok": 1})
        self.assertEqual(len(calls), 2, "one retry after transient transport")

    def test_retry_exhaustion_raises_fail_closed(self):
        import native_v2 as nv
        from agent_governance import github_store as gs

        runner, calls = self._runner([
            lambda argv, **kw: self._result(1, "", "conn refused"),
        ])
        with unittest.mock.patch.object(gs.obs, "run_observable",
                                        side_effect=runner):
            with self.assertRaises(nv.NativeV2Error):
                nv._gh_json(["gh", "api", "x"], "ctx")
        self.assertEqual(len(calls), nv._TRANSPORT_RETRY_ATTEMPTS,
                         "exhausted budget -> exactly attempts gh calls")

    def test_json_decode_error_not_transport_masked(self):
        import native_v2 as nv
        from agent_governance import github_store as gs

        runner, calls = self._runner([
            lambda argv, **kw: self._result(0, "not-json", ""),
        ])
        with unittest.mock.patch.object(gs.obs, "run_observable",
                                        side_effect=runner):
            with self.assertRaises(nv.NativeV2Error):
                nv._gh_json(["gh", "api", "x"], "ctx")
        self.assertEqual(len(calls), 1,
                         "semantic/authority failure must not be retried")

    def test_success_single_call(self):
        import native_v2 as nv
        from agent_governance import github_store as gs

        runner, calls = self._runner([
            lambda argv, **kw: self._result(0, "[1, 2]"),
        ])
        with unittest.mock.patch.object(gs.obs, "run_observable",
                                        side_effect=runner):
            out = nv._gh_json(["gh", "api", "x"], "ctx")
        self.assertEqual(out, [1, 2])
        self.assertEqual(len(calls), 1)


class _FakeTime:
    """No-op time shim so retry backoff never sleeps in hermetic tests."""

    @staticmethod
    def sleep(_seconds):
        return None


if __name__ == "__main__":
    unittest.main()
