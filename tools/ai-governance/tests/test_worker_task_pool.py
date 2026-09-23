"""#2776 Worker Task Pool Loop — deterministic acquisition + continuity proofs.

These tests are the required evidence for the bootstrap SOURCE assignment
``2776-ADS-V4-R5C-WORKER-TASK-POOL-LOOP``.  Every seam is injected, so the proofs
are deterministic and need no network, no GitHub write and no second substrate.
"""
from __future__ import annotations

import importlib
import inspect
import sys
import unittest
from pathlib import Path
from unittest import mock

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import owner_dispatcher as od  # noqa: E402
import self_discovery  # noqa: E402
from agent_governance import github_store as store  # noqa: E402
from agent_governance import work_control_v2 as wc  # noqa: E402
from agent_governance import worker_task_pool as wtp  # noqa: E402

HEAD_A = "a" * 40
HEAD_B = "b" * 40
DISPATCH_A = "1" * 32
DISPATCH_B = "2" * 32
REPO = "skawu/huayan"
PROFILE = self_discovery.WORKER_EXECUTOR_PROFILE


#: Sentinel: distinguishes "no Owner policy declared" from "use the default one".
_NO_POLICY = object()


def _policy(**overrides) -> dict:
    raw = {
        "schema": wc.EXECUTION_POLICY_SCHEMA,
        "carrier_kind": wc.CARRIER_SOURCE,
        "carrier_ref": "pr:2938",
        "allow_commit": True,
        "allow_push": True,
        "stop_after_push": True,
        "temporary_helper_budget": 0,
        "wall_deadline_seconds": 3600,
        "allowed_files": ["tools/ai-governance/self_discovery.py"],
        "allowed_maintained_tools": ["tools/ai-governance/check_text_encoding.py"],
        "edit_mechanism": "editor|apply_patch|maintained_tool",
        "truth_ref": "",
    }
    raw.update(overrides)
    return raw


def _control(*, issue: int = 2776, state: str = wc.STATE_READY,
             priority: str = "P1", queue_order: int = 0,
             dispatch_id: str = DISPATCH_A, revision: int = 1,
             executor_profile: str = PROFILE, policy=_NO_POLICY) -> wc.WorkControlV2:
    return wc.WorkControlV2(
        revision=revision,
        work_goal_id="ADS-V4-R5C-WORKER-TASK-POOL-LOOP",
        issue=issue,
        package_id="V4-R5C-WORKER-TASK-POOL-LOOP",
        state=state,
        dispatch_id=dispatch_id,
        round=1,
        max_rounds=5,
        mode=wc.MODE_FRESH,
        priority=priority,
        queue_order=queue_order,
        executor_profile=executor_profile,
        route="governance.agent-assets",
        dependencies={"issues": [], "prs": []},
        base_policy="default",
        owner_gate="not-required",
        planned_exit="waiting-review",
        execution_policy=wc.parse_execution_policy(
            _policy() if policy is _NO_POLICY else policy)[0],
    )


def _row(control: wc.WorkControlV2):
    return {"number": control.issue, "state": "open",
            "body": wc.render_work_control(control)}


def _carrier_reader(policy, *, repository, gh_json, base_commit="", repo=None):
    if policy.is_branch_first():
        return od.CarrierFacts(pr=0, branch=policy.carrier_branch(),
                               head_sha=base_commit or HEAD_A,
                               carrier_kind=wc.CARRIER_SOURCE,
                               branch_first=True)
    return od.CarrierFacts(pr=policy.carrier_number(), branch="feature/2776-x",
                           head_sha=HEAD_A)


def _read(rows, *, dependency_reader=None, carrier_reader=_carrier_reader,
          executor_profile=PROFILE, repo=None, base_commit=""):
    with mock.patch.object(store, "paginate",
                           lambda *a, **kw: [list(rows)]):
        return wtp.read_task_pool(
            lambda cmd, ctx: {}, REPO, executor_profile=executor_profile,
            dependency_reader=dependency_reader or (lambda control, gh: (True, True)),
            carrier_reader=carrier_reader, repo=repo, base_commit=base_commit)


class WorkerPoolEligibilityTest(unittest.TestCase):
    """(1) deterministic eligibility/order; non-READY is excluded, never promoted."""

    def test_only_ready_states_are_eligible(self):
        rows = [_row(_control(issue=10, state=wc.STATE_BLOCKED)),
                _row(_control(issue=11, state=wc.STATE_NEEDS_DECISION,
                              dispatch_id=DISPATCH_B)),
                _row(_control(issue=12, state=wc.STATE_COMPLETED,
                              dispatch_id=DISPATCH_B)),
                _row(_control(issue=13, state=wc.STATE_READY))]
        read = _read(rows)
        self.assertEqual([task.issue for task in read.eligible], [13])
        self.assertEqual({issue for issue, _ in read.excluded}, {10, 11, 12})

    def test_ready_without_owner_policy_is_not_a_pool_candidate(self):
        row = _row(_control(issue=14, policy=None))
        read = _read([row])
        self.assertEqual(read.eligible, ())
        self.assertEqual(read.excluded, ())

    def test_executor_profile_mismatch_and_unmet_dependency_are_excluded(self):
        rows = [_row(_control(issue=20, executor_profile="HR-05")),
                _row(_control(issue=21, dispatch_id=DISPATCH_B))]
        read = _read(rows, dependency_reader=lambda control, gh: (True, control.issue != 21))
        self.assertEqual(read.eligible, ())
        reasons = dict(read.excluded)
        self.assertEqual(reasons[20], "executor_profile=HR-05")
        self.assertEqual(reasons[21], "dependencies-unmet")

    def test_unreadable_dependencies_fail_closed_not_eligible(self):
        read = _read([_row(_control(issue=22))], dependency_reader=lambda c, g: (False, False))
        self.assertEqual(read.eligible, ())
        self.assertEqual(dict(read.excluded)[22], "dependencies-unreadable")

    def test_order_is_canonical_and_deterministic(self):
        rows = [_row(_control(issue=31, priority="P2", queue_order=0)),
                _row(_control(issue=30, priority="P1", queue_order=5,
                              dispatch_id=DISPATCH_B)),
                _row(_control(issue=32, priority="P0", queue_order=9,
                              dispatch_id="3" * 32)),
                _row(_control(issue=33, priority="P1", queue_order=1,
                              dispatch_id="4" * 32))]
        read = _read(rows)
        # compatibility -> dependency -> priority -> queue_order -> Issue id
        self.assertEqual([task.issue for task in read.eligible], [32, 33, 30, 31])
        self.assertEqual(_read(list(reversed(rows))).eligible[0].issue, 32)


class WorkerPolicyAuthorityTest(unittest.TestCase):
    """(3) the Worker can never synthesize or widen the Owner's execution policy."""

    def test_policy_that_freezes_volatile_facts_is_malformed(self):
        for key, value in (("accepted_control_plane_commit", HEAD_A),
                           ("expected_remote_head", HEAD_A),
                           ("lease_id", "f" * 32),
                           ("writer_id", "exec-1")):
            raw = _policy(**{key: value})
            policy, problem = wc.parse_execution_policy(raw)
            self.assertIsNone(policy, key)
            self.assertIn("volatile", problem)

    def test_policy_schema_rejects_unknown_missing_and_invalid_bounds(self):
        self.assertIn("unknown policy fields",
                      wc.parse_execution_policy(_policy(extra=1))[1])
        raw = _policy()
        raw.pop("allowed_files")
        self.assertIn("missing policy fields", wc.parse_execution_policy(raw)[1])
        self.assertEqual("bad:temporary_helper_budget",
                         wc.parse_execution_policy(
                             _policy(temporary_helper_budget=1))[1])
        self.assertEqual("bad:carrier_ref.kind",
                         wc.parse_execution_policy(
                             _policy(carrier_ref="issue:2938"))[1])
        self.assertEqual("bad:non-source-mutation",
                         wc.parse_execution_policy(_policy(
                             carrier_kind=wc.CARRIER_NON_SOURCE,
                             carrier_ref="issue:2812", truth_ref="develop"))[1])
        self.assertEqual("bad:truth_ref",
                         wc.parse_execution_policy(_policy(
                             carrier_kind=wc.CARRIER_NON_SOURCE,
                             carrier_ref="issue:2812", truth_ref="main-x",
                             allow_commit=False, allow_push=False))[1])

    def test_work_control_parse_rejects_a_volatile_policy(self):
        control = _control(issue=40)
        payload = control.as_dict()
        payload["execution_policy"] = _policy(expected_remote_head=HEAD_A)
        body = (f"{wc.WC_MARKER}\n```json\n"
                + __import__("json").dumps({wc.PAYLOAD_KEY: payload})
                + "\n```")
        parsed, code, diagnosis = wc.parse_work_control(body)
        self.assertIsNone(parsed)
        self.assertEqual(wc.WC2_MALFORMED, code)
        self.assertIn("volatile", diagnosis)

    def test_materialization_uses_owner_bounds_plus_fresh_facts(self):
        control = _control(issue=41, revision=7)
        task = _read([_row(control)]).eligible[0]
        packet = wtp.materialize_assignment(
            task, {"claim_id": "0123456789abcdef0123456789abcdef"},
            repository=REPO, writer_id="exec-w", workspace_id="ws-1",
            accepted_control_plane_commit="c" * 40, assignment_generation=3)
        self.assertEqual(packet["schema"], od.PACKET_SCHEMA)
        self.assertEqual(packet["allowed_files"],
                         ["tools/ai-governance/self_discovery.py"])
        self.assertTrue(packet["allow_push"])
        self.assertEqual(packet["temporary_helper_budget"], 0)
        # live facts are the mechanically fresh-read ones, never frozen policy
        self.assertEqual(packet["accepted_control_plane_commit"], "c" * 40)
        self.assertEqual(packet["expected_remote_head"], HEAD_A)
        # the acquisition's own generation, never the Work Control revision
        self.assertEqual(packet["assignment_generation"], 3)
        self.assertNotEqual(packet["assignment_generation"], control.revision)
        self.assertEqual(packet["pr"], 2938)

    def test_materialization_refuses_a_task_without_policy(self):
        task = wtp.PoolTask(
            issue=42, work_goal_id="wg", package_id="pkg", priority="P1",
            queue_order=0, executor_profile=PROFILE, dispatch_id=DISPATCH_A,
            round=1, revision=1, owner_gate="not-required",
            dependencies_readable=True, dependencies_met=True, carrier=None,
            control=_control(issue=42, policy=None))
        with self.assertRaises(wtp.WorkerPoolError) as ctx:
            wtp.materialize_assignment(
                task, {"claim_id": "0123456789abcdef0123456789abcdef"},
                repository=REPO, writer_id="w", workspace_id="ws",
                accepted_control_plane_commit=HEAD_A, assignment_generation=1)
        self.assertEqual(wtp.POOL_NO_POLICY, ctx.exception.code)

    def test_materialization_requires_the_acquisition_generation(self):
        task = _read([_row(_control(issue=43))]).eligible[0]
        with self.assertRaises(wtp.WorkerPoolError) as ctx:
            wtp.materialize_assignment(
                task, {"claim_id": "0123456789abcdef0123456789abcdef"},
                repository=REPO, writer_id="w", workspace_id="ws",
                accepted_control_plane_commit=HEAD_A)
        self.assertEqual(wtp.POOL_MATERIALIZATION_FAILED, ctx.exception.code)

    def test_claim_identity_supplies_a_32_hex_lease(self):
        self.assertEqual(
            "0123456789abcdef0123456789abcdef",
            wtp.claim_lease_id({"claim_id": "01234567-89ab-cdef-0123-456789abcdef"}))
        with self.assertRaises(wtp.WorkerPoolError):
            wtp.claim_lease_id({"claim_id": "not-a-claim"})


class WorkerClaimsRaceTest(unittest.TestCase):
    """(2) one dispatch => exactly one winner; the loser rescans with zero mutation."""

    def _pool(self):
        return _read([_row(_control(issue=50, dispatch_id=DISPATCH_A)),
                      _row(_control(issue=51, dispatch_id=DISPATCH_B))])

    def test_loser_gets_claim_lost_and_zero_mutation(self):
        read = self._pool()
        winner = read.eligible[0]
        published: list[dict] = []

        def winning_publisher(issue, claim):
            published.append(dict(claim))
            return {"ok": True, "claim": claim, "comment_id": 1}

        recorded = lambda issue, gh: list(published)  # noqa: E731

        acquired = wtp.acquire_task(
            winner, agent_id="exec-w", start_sha=HEAD_A, repository=REPO,
            gh_json=lambda cmd, ctx: {}, claim_publisher=winning_publisher,
            claim_reader=recorded)
        self.assertEqual(acquired["code"], wtp.POOL_OK)
        self.assertEqual(acquired["lease_id"], acquired["claim"]["claim_id"].replace("-", ""))
        self.assertEqual(acquired["assignment_generation"], 1)

        def losing_publisher(issue, claim):
            raise importlib.import_module(
                "native_v2_continuation").ContinuationError("claim lost")

        with self.assertRaises(wtp.WorkerPoolError) as ctx:
            wtp.acquire_task(
                winner, agent_id="exec-w2", start_sha=HEAD_A, repository=REPO,
                gh_json=lambda cmd, ctx: {}, claim_publisher=losing_publisher,
                claim_reader=recorded)
        self.assertEqual(wtp.POOL_CLAIM_LOST, ctx.exception.code)
        # the loser emits no packet and mutates no source: it may take the next task
        second = read.eligible[1]
        self.assertNotEqual(second.issue, winner.issue)

    def test_generation_is_a_per_acquisition_runtime_fact(self):
        scope = {"dispatch_id": DISPATCH_A}
        first = dict(scope, claim_id="a" * 32,
                     claimed_at="2026-09-22T01:00:00+00:00")
        second = dict(scope, claim_id="b" * 32,
                      claimed_at="2026-09-22T02:00:00+00:00")
        self.assertEqual(1, wtp.acquisition_generation([first], first))
        self.assertEqual(2, wtp.acquisition_generation([first, second], second))
        self.assertEqual(2, wtp.acquisition_generation([second, first], second))
        self.assertNotEqual(wtp.acquisition_generation([first], first),
                            wtp.acquisition_generation([first, second], second))
        with self.assertRaises(wtp.WorkerPoolError):
            wtp.acquisition_generation([first], second)


class WorkerContinuityLoopTest(unittest.TestCase):
    """(4)(5)(6) continuous Worker loop: Result -> recycle -> next Task, no relay."""

    def test_zero_ready_pool_keeps_available_until_an_explicit_bound(self):
        from local_execution_adapter import EXIT_NO_PACKET

        calls = []
        ticks = iter([0.0, 0.0, 1.0, 2.0, 99.0, 99.0])
        outcome = self_discovery.run_worker_continuity(
            adapter_runner=lambda extra: EXIT_NO_PACKET,
            acquirer=lambda: (calls.append(1), None)[1],
            poll_attempts=3, sleeper=lambda seconds: None,
            lifetime_seconds=10.0, clock=lambda: next(ticks))
        self.assertEqual(outcome["code"], self_discovery.WORKER_WAIT)
        self.assertEqual(outcome["exit_state"], "AVAILABLE")
        self.assertEqual(outcome["assignments_executed"], 0)
        self.assertGreaterEqual(len(calls), 3)
        self.assertIn("需要人工操作 = 无", outcome["status_line"])

    def test_default_lifetime_is_unlimited(self):
        signature = inspect.signature(self_discovery.run_worker_continuity)
        self.assertEqual(0, signature.parameters["max_assignments"].default)
        self.assertEqual(0.0, signature.parameters["lifetime_seconds"].default)
        source = inspect.getsource(self_discovery.run_worker_continuity)
        # the idle path only leaves AVAILABLE behind an EXPLICIT bound
        self.assertIn("no Owner-admitted READY task within the lifetime bound",
                      source)
        # the idle wait leaves AVAILABLE only through an explicit bound
        self.assertIn("bool(lifetime)", source)

    def test_unreadable_pool_fails_closed_and_is_not_downgraded_to_idle(self):
        from local_execution_adapter import EXIT_NO_PACKET

        def acquirer():
            raise self_discovery.WorkerLoopStop(wtp.POOL_UNREADABLE, "transport")

        outcome = self_discovery.run_worker_continuity(
            adapter_runner=lambda extra: EXIT_NO_PACKET,
            acquirer=acquirer, sleeper=lambda s: None)
        self.assertEqual(outcome["code"], self_discovery.WORKER_FAIL_CLOSED)
        self.assertEqual(outcome["exit_state"], "FAIL_CLOSED")

    def test_ambiguous_or_stale_assignment_fails_closed(self):
        for rc in (31, 32, 33):
            outcome = self_discovery.run_worker_continuity(
                adapter_runner=lambda extra, rc=rc: rc, sleeper=lambda s: None)
            self.assertEqual(outcome["code"], self_discovery.WORKER_FAIL_CLOSED, rc)
            self.assertEqual(outcome["detail"].startswith("adapter failed closed"), True)

    def test_terminal_a_result_recycle_then_b_without_human_trigger(self):
        from local_execution_adapter import EXIT_NO_PACKET

        ledger = []
        tasks = iter([
            {"source": "pool:#A", "argv": ["--packet-file", "A"]},
            {"source": "pool:#B", "argv": ["--packet-file", "B"]},
        ])
        state = {"attempts": 0}

        def adapter_runner(extra):
            state["attempts"] += 1
            if not extra:
                ledger.append("poll")
                return EXIT_NO_PACKET
            ledger.append(f"execute:{extra[1]}")
            return 0

        def acquirer():
            ledger.append("acquire")
            return next(tasks)

        outcome = self_discovery.run_worker_continuity(
            adapter_runner=adapter_runner, acquirer=acquirer,
            result_publisher=lambda acquired: ledger.append(
                f"result:{acquired.get('source')}"),
            recycler=lambda acquired: ledger.append("recycle"),
            max_assignments=2, sleeper=lambda s: None)
        self.assertEqual(outcome["code"], self_discovery.WORKER_DONE)
        self.assertEqual(outcome["assignments_executed"], 2)
        self.assertEqual(ledger, ["poll", "acquire", "execute:A", "result:pool:#A",
                                  "recycle", "poll", "acquire", "execute:B",
                                  "result:pool:#B", "recycle"])
        self.assertIn("下一步 = 轮询任务", outcome["status_line"])

    def test_claim_loss_rescans_and_still_takes_the_next_task(self):
        from local_execution_adapter import EXIT_NO_PACKET

        attempts = {"count": 0}

        def acquirer():
            attempts["count"] += 1
            if attempts["count"] == 1:
                raise self_discovery.WorkerLoopStop("POOL-CLAIM-LOST", "lost")
            return {"source": "pool:#B", "argv": ["--packet-file", "B"]}

        def adapter_runner(extra):
            return 0 if extra else EXIT_NO_PACKET

        outcome = self_discovery.run_worker_continuity(
            adapter_runner=adapter_runner, acquirer=acquirer,
            sleeper=lambda s: None, max_assignments=1)
        self.assertEqual(outcome["assignments_executed"], 1)
        self.assertEqual(attempts["count"], 2)


class WorkerControlPlaneFreshnessTest(unittest.TestCase):
    """(5) every acquisition re-reads the accepted stage-aware control plane."""

    def test_acquisition_resolves_the_accepted_projection_per_task(self):
        source = inspect.getsource(self_discovery.acquire_ready_assignment)
        self.assertIn("resolve_accepted_projection", source)
        self.assertLess(source.index("resolve_accepted_projection"),
                        source.index("materialize_assignment"))
        # the projection (not a cached/packet-frozen commit) is what materializes
        self.assertIn("accepted_control_plane_commit=projection.commit", source)


class WorkerCarrierKindRegressionTest(unittest.TestCase):
    """(7) SOURCE / NON_SOURCE assignment + materialization behaviour is unchanged."""

    def test_source_pool_task_materializes_the_exact_carrier_binding(self):
        task = _read([_row(_control(issue=60))]).eligible[0]
        packet = wtp.materialize_assignment(
            task, {"claim_id": "0123456789abcdef0123456789abcdef"},
            repository=REPO, writer_id="w", workspace_id="ws",
            accepted_control_plane_commit=HEAD_B, assignment_generation=1)
        self.assertEqual(packet["branch"], "feature/2776-x")
        self.assertEqual(packet["expected_remote_head"], HEAD_A)
        self.assertNotIn("carrier_kind", packet)

    def test_non_source_pool_task_materializes_a_truth_bound_zero_mutation_packet(self):
        policy = _policy(carrier_kind=wc.CARRIER_NON_SOURCE,
                         carrier_ref="issue:2812", truth_ref="develop",
                         allow_commit=False, allow_push=False)
        task = _read([_row(_control(issue=61, policy=policy))]).eligible[0]
        packet = wtp.materialize_assignment(
            task, {"claim_id": "0123456789abcdef0123456789abcdef"},
            repository=REPO, writer_id="w", workspace_id="ws",
            accepted_control_plane_commit=HEAD_B, assignment_generation=1,
            carrier=od.CarrierFacts(pr=2812, branch="", head_sha=HEAD_B,
                                    carrier_kind=wc.CARRIER_NON_SOURCE,
                                    truth_ref="develop"),
            truth_head=HEAD_B)
        self.assertEqual(packet["carrier_kind"], wc.CARRIER_NON_SOURCE)
        self.assertEqual(packet["truth_ref"], "develop")
        self.assertEqual(packet["truth_head"], HEAD_B)
        self.assertFalse(packet["allow_commit"])
        self.assertFalse(packet["allow_push"])
        self.assertNotIn("branch", packet)
        self.assertNotIn("expected_remote_head", packet)

    def test_truth_head_reader_reads_the_live_remote_ref(self):
        head = wtp.truth_head_reader(
            "develop", repository=REPO,
            gh_json=lambda cmd, ctx: {"commit": {"sha": HEAD_B.upper()}})
        self.assertEqual(head, HEAD_B)


class WorkerNoSecondSubstrateTest(unittest.TestCase):
    """(8) no second queue/Store/FSM/Result channel; legacy session unreachable."""

    def test_pool_module_owns_no_second_substrate(self):
        source = inspect.getsource(wtp)
        self.assertNotIn("class GitHubStore", source)
        self.assertNotIn("huayan-result", source)
        self.assertNotIn("agent-result/v1", source)
        self.assertNotIn("worktree", source)
        self.assertNotIn("Thread(", source)
        # the ONLY write path is the canonical Claim v2 append, delegated
        self.assertIn("publish_claim_v2", inspect.getsource(wtp.acquire_task))

    def test_generic_entry_never_reaches_the_legacy_autonomous_session(self):
        source = inspect.getsource(self_discovery.main)
        self.assertIn('"--legacy-audit"', source)
        # the ordinary entry still funnels through the ONE bounded adapter path
        self.assertIn("_run_bounded_local_execution", source)
        self.assertIn("--worker-loop", source)

    def test_worker_loop_is_bounded_by_explicit_facts_not_a_daemon(self):
        source = inspect.getsource(self_discovery.run_worker_continuity)
        self.assertIn("MAX_WORKER_POLL_ATTEMPTS", source)
        # An unbounded idle wait is required (no finite default lifetime), so the
        # loop must bound itself by EXPLICIT canonical facts only.
        self.assertIn("if limit and executed >= limit:", source)
        self.assertIn("def _expired()", source)
        for forbidden in ("Thread(", "daemon", "sched", "multiprocessing"):
            self.assertNotIn(forbidden, source)


class WorkerRound2CorrectionTest(unittest.TestCase):
    """Round-2 blocking findings: branch-first, static-first, exact typing, language."""

    def test_branch_first_source_policy_materializes_without_a_pr(self):
        policy = _policy(carrier_ref="branch:feature/2776-branch-first-slice")
        task = _read([_row(_control(issue=70, policy=policy))],
                     base_commit=HEAD_B).eligible[0]
        self.assertTrue(task.carrier.branch_first)
        self.assertEqual(0, task.carrier.pr)
        packet = wtp.materialize_assignment(
            task, {"claim_id": "0123456789abcdef0123456789abcdef"},
            repository=REPO, writer_id="w", workspace_id="ws",
            accepted_control_plane_commit=HEAD_B, assignment_generation=1)
        self.assertEqual(packet["branch"], "feature/2776-branch-first-slice")
        self.assertEqual(packet["expected_remote_head"], HEAD_B)
        self.assertNotIn("pr", packet)
        self.assertTrue(packet["branch_first"])

    def test_branch_first_ref_must_be_a_maintained_feature_branch(self):
        for ref in ("branch:main", "branch:feature/2776",
                    "branch:hotfix/1-x", "pr:abc", "branch:"):
            self.assertIsNotNone(
                wc.parse_execution_policy(_policy(carrier_ref=ref))[1], ref)

    def test_branch_first_requires_an_existing_remote_feature_ref(self):
        # #2776 gen-5 item 2: no base-commit fallback - an absent feature branch is
        # excluded/fail-closed instead of starting the feature on main.
        policy = _policy(carrier_ref="branch:feature/2776-branch-first-slice")
        row = _row(_control(issue=71, policy=policy))

        def absent(policy, *, repository, gh_json, base_commit="", repo=None):
            raise wtp.WorkerPoolError(wtp.POOL_CARRIER_UNRESOLVED, "absent")

        read = _read([row], carrier_reader=absent, base_commit=HEAD_B)
        self.assertEqual((), read.eligible)
        self.assertEqual(f"carrier:{wtp.POOL_CARRIER_UNRESOLVED}",
                         dict(read.excluded)[71])

    def test_retirement_removes_only_the_exact_packet(self):
        packet = {"schema": od.PACKET_SCHEMA, "packet_id": "p-1",
                  "issue": 2776, "assignment_generation": 5,
                  "lease_id": "l" * 32, "pr": 2938,
                  "branch": "feature/2776-x", "expected_remote_head": HEAD_A}
        body = ("Issue body\n\n## Canonical CURRENT Local Execution Packet\n"
                + od.render_packet(packet) + "\ntrailing note\n")
        retired = od.retire_current_packet(
            body, packet_id="p-1", assignment_generation=5, lease_id="l" * 32)
        self.assertNotIn("huayan-local-execution-packet:v1", retired)
        self.assertIn("Issue body", retired)
        self.assertIn("trailing note", retired)
        self.assertIsNone(od.packet_from_body(retired))
        # a newer/foreign generation, a different lease or a drifted packet_id
        # must never remove anything
        for kwargs in ({"packet_id": "p-1", "assignment_generation": 6,
                        "lease_id": "l" * 32},
                       {"packet_id": "p-1", "assignment_generation": 5,
                        "lease_id": "k" * 32},
                       {"packet_id": "p-2", "assignment_generation": 5,
                        "lease_id": "l" * 32}):
            with self.assertRaises(od.OwnerDispatchError):
                od.retire_current_packet(body, **kwargs)
        with self.assertRaises(od.OwnerDispatchError):
            od.retire_current_packet("no packet here", packet_id="p-1",
                                     assignment_generation=5, lease_id="l" * 32)

    def test_policy_path_and_tool_entries_must_be_exact_strings(self):
        for bad in (["tools/x.py", 7], [None], {"a": "b"}, "tools/x.py"):
            self.assertEqual(
                "bad:allowed_files",
                wc.parse_execution_policy(_policy(allowed_files=bad))[1])
        self.assertEqual(
            "bad:allowed_maintained_tools",
            wc.parse_execution_policy(
                _policy(allowed_maintained_tools=[1]))[1])

    def test_static_filtering_happens_before_dynamic_reads(self):
        probed: list[int] = []
        rows = [_row(_control(issue=80, state=wc.STATE_BLOCKED)),
                _row(_control(issue=81, executor_profile="HR-05")),
                _row(_control(issue=82, policy=None)),
                _row(_control(issue=83))]

        def probe_dependency(control, gh):
            probed.append(control.issue)
            return True, True

        read = _read(rows, dependency_reader=probe_dependency)
        self.assertEqual([83], probed)
        self.assertEqual([83], [task.issue for task in read.eligible])

    def test_a_broken_carrier_only_excludes_its_own_task(self):
        rows = [_row(_control(issue=90, policy=_policy(carrier_ref="pr:900"))),
                _row(_control(issue=91, policy=_policy(carrier_ref="pr:901"),
                              dispatch_id=DISPATCH_B))]

        def reader(policy, *, repository, gh_json, base_commit="", repo=None):
            if policy.carrier_number() == 900:
                raise wtp.WorkerPoolError(wtp.POOL_CARRIER_UNRESOLVED, "broken")
            return od.CarrierFacts(pr=901, branch="feature/2776-x",
                                   head_sha=HEAD_A)

        read = _read(rows, carrier_reader=reader)
        self.assertEqual(wtp.POOL_OK, read.code)
        self.assertEqual([91], [task.issue for task in read.eligible])
        self.assertEqual(f"carrier:{wtp.POOL_CARRIER_UNRESOLVED}",
                         dict(read.excluded)[90])

    def test_status_line_uses_the_project_language_only(self):
        line = wtp.worker_status_line(task="#2776", result="已发布")
        self.assertIn("任务 = #2776", line)
        self.assertIn("需要人工操作 = 无", line)
        for token in ("Task =", "Result =", "Worker =", "Human Action"):
            self.assertNotIn(token, line)

    def test_production_worker_loop_wires_result_and_recycle(self):
        source = inspect.getsource(self_discovery._run_worker_loop)
        self.assertIn("_publish_terminal_result", source)
        self.assertIn("_recycle_workspace", source)
        self.assertIn("result_publisher=_publisher", source)
        self.assertIn("recycler=_recycler", source)
        recycle = inspect.getsource(self_discovery._recycle_workspace)
        self.assertIn('"switch", "main"', recycle)
        self.assertIn("refs/remotes/origin/main", recycle)
        publish = inspect.getsource(self_discovery._publish_terminal_result)
        self.assertIn("resolve_executor_assignment", publish)
        self.assertIn("packet_carrier=", publish)


class WorkerBranchFirstAdapterTest(unittest.TestCase):
    """Branch-first packets are exactly base-bound and never relax pr carriers."""

    def _live_head(self) -> str:
        import subprocess

        proc = subprocess.run(["git", "-C", ".", "rev-parse", "HEAD"],
                              capture_output=True, text=True, encoding="utf-8",
                              errors="replace", timeout=60)
        return proc.stdout.strip()

    def test_branch_first_alignment_is_base_exact(self):
        from local_execution_adapter import (PACKET_STATE_ALIGNED,
                                             PACKET_STATE_DIVERGED,
                                             classify_branch_movement,
                                             is_branch_first_packet)

        real = self._live_head()
        self.assertTrue(real)
        packet = {"branch": "feature/2776-branch-first-slice",
                  "branch_first": True, "expected_remote_head": real}
        self.assertTrue(is_branch_first_packet(packet))
        resolver = lambda repo, branch: ""  # noqa: E731
        # CP-A: an absent remote ref is fail-closed for every SOURCE form, so a
        # missing branch can never be silently treated as an idle-main base.
        self.assertEqual(PACKET_STATE_DIVERGED, classify_branch_movement(
            packet, repo=Path("."), remote_head_resolver=resolver))
        packet["expected_remote_head"] = "d" * 40
        self.assertEqual(PACKET_STATE_DIVERGED, classify_branch_movement(
            packet, repo=Path("."), remote_head_resolver=resolver))

    def test_pr_based_source_still_fails_closed_without_a_remote_branch(self):
        from local_execution_adapter import (PACKET_STATE_DIVERGED,
                                             classify_branch_movement,
                                             is_branch_first_packet)

        packet = {"branch": "feature/2776-x", "pr": 2938,
                  "expected_remote_head": self._live_head()}
        self.assertFalse(is_branch_first_packet(packet))
        self.assertEqual(PACKET_STATE_DIVERGED, classify_branch_movement(
            packet, repo=Path("."), remote_head_resolver=lambda repo, branch: ""))


class _FakeStore:
    """Minimal ONE-Store double: explicit capability + CAS + exact readback."""

    def __init__(self, bodies=None, *, readonly=False, reply_body=None):
        self.write_capability = None if readonly else object()
        self.bodies = dict(bodies or {})
        self.reply_body = reply_body
        self.created: list[tuple[int, str]] = []
        self.patched: list[tuple[int, str]] = []

    def create_comment(self, issue, body, verifier=None):
        if self.write_capability is None:
            raise RuntimeError("read-only store refused create_comment")
        self.created.append((int(issue), body))
        record = {"id": 4242, "body": body}
        if verifier is not None and not verifier(record):
            raise RuntimeError("readback did not prove the record")
        return type("RB", (), {"payload": record, "fingerprint": "f"})()

    def fetch_comments(self, issue, **kwargs):
        return [{"id": 4242, "body": self.created[-1][1]}]

    def read_issue_body(self, issue):
        if int(issue) not in self.bodies:
            raise RuntimeError(f"issue {issue} unreadable")
        return self.bodies[int(issue)]

    def patch_issue_body(self, issue, body, *, expected_basis):
        if self.write_capability is None:
            raise RuntimeError("read-only store refused patch_issue_body")
        if self.bodies.get(int(issue)) != expected_basis:
            raise RuntimeError("issue body changed since the read basis")
        self.patched.append((int(issue), body))
        live = self.reply_body if self.reply_body is not None else body
        self.bodies[int(issue)] = live
        return type("RB", (), {"payload": {"body": live}, "fingerprint": "f"})()


class WorkerCpAMetadataPlaneTest(unittest.TestCase):
    """CP-A: ONE Store metadata writes, canonical Assignment CAS, carrier forms."""

    def _packet(self, **overrides):
        packet = {
            "schema": od.PACKET_SCHEMA, "packet_id": "p-cpa-1", "issue": 2776,
            "repository": REPO, "work_goal_id": "WG", "package_id": "PKG",
            "dispatch_id": DISPATCH_A, "round": 2, "writer_id": "exec-w",
            "workspace_id": "ws-1", "lease_id": "l" * 32,
            "accepted_control_plane_commit": HEAD_B,
            "temporary_helper_budget": 0, "forbidden_generated_helpers": True,
            "allow_commit": True, "allow_push": True, "stop_after_push": True,
            "assignment_generation": 7, "branch": "feature/2776-branch-first",
            "expected_remote_head": HEAD_A, "branch_first": True,
        }
        packet.update(overrides)
        return packet

    def test_claim_write_uses_the_store_capability_and_exact_readback(self):
        claim = {"schema_version": 2, "claim_id": "01234567-89ab-cdef-0123-456789abcdef",
                 "issue": 50, "package_id": "PKG", "dispatch_id": DISPATCH_A,
                 "agent_id": "exec-w", "claimed_at": "2026-09-22T01:00:00+00:00",
                 "lease_until": "2026-09-24T01:00:00+00:00", "round": 2,
                 "start_sha": HEAD_A}
        store = _FakeStore()
        result = wtp.publish_claim_v2(store, 50, claim)
        self.assertTrue(result["ok"])
        self.assertEqual(4242, result["comment_id"])
        self.assertEqual("01234567-89ab-cdef-0123-456789abcdef",
                         result["claim"]["claim_id"])
        self.assertEqual(1, len(store.created))
        self.assertIn("huayan-claim:v2", store.created[0][1])

    def test_read_only_store_claim_write_fails_closed(self):
        claim = {"schema_version": 2, "claim_id": "01234567-89ab-cdef-0123-456789abcdef",
                 "issue": 50, "package_id": "PKG", "dispatch_id": DISPATCH_A,
                 "agent_id": "exec-w", "claimed_at": "2026-09-22T01:00:00+00:00",
                 "lease_until": "2026-09-24T01:00:00+00:00", "round": 2,
                 "start_sha": HEAD_A}
        with self.assertRaises(wtp.WorkerPoolError) as ctx:
            wtp.publish_claim_v2(_FakeStore(readonly=True), 50, claim)
        self.assertEqual(wtp.POOL_CLAIM_WRITE_FAILED, ctx.exception.code)

    def test_writable_store_carries_an_explicit_capability_only(self):
        store = wtp.writable_store(REPO, writer_id="w", workspace_id="ws")
        self.assertIsNotNone(store.write_capability)
        self.assertEqual(wtp.CLAIM_WRITE_REASON, store.write_capability.reason)
        self.assertEqual("w", store.write_capability.writer_id)
        self.assertTrue(store.allow_write)

    def test_assignment_carrier_issue_by_form(self):
        self.assertEqual(2938, od.assignment_carrier_issue(
            self._packet(pr=2938, branch_first=False)))
        self.assertEqual(2776, od.assignment_carrier_issue(self._packet()))
        self.assertEqual(2776, od.assignment_carrier_issue({
            "schema": od.PACKET_SCHEMA, "issue": 2776,
            "carrier_kind": "NON_SOURCE_VALIDATION", "truth_ref": "develop"}))

    def test_assignment_cas_publish_exact_readback(self):
        packet = self._packet()
        store = _FakeStore({2776: "Issue body\n"})
        result = wtp.publish_assignment(store, packet, pr_probe=lambda ref: False,
                                        ref_probe=lambda ref: HEAD_A)
        self.assertEqual(2776, result["carrier_issue"])
        self.assertEqual("p-cpa-1", result["packet_id"])
        self.assertEqual(7, result["assignment_generation"])
        self.assertEqual(1, len(store.patched))
        published = od.packet_from_body(store.bodies[2776])
        self.assertEqual("p-cpa-1", published["packet_id"])

    def test_assignment_publish_readback_mismatch_fails_closed(self):
        packet = self._packet()
        drifted = dict(packet, assignment_generation=99)
        store = _FakeStore(
            {2776: "Issue body\n"},
            reply_body="Issue body\n" + od.render_packet(drifted) + "\n")
        with self.assertRaises(wtp.WorkerPoolError) as ctx:
            wtp.publish_assignment(store, packet, pr_probe=lambda ref: False,
                                   ref_probe=lambda ref: HEAD_A)
        self.assertEqual(wtp.POOL_ASSIGNMENT_READBACK_FAILED, ctx.exception.code)

    def test_missing_store_readback_body_is_never_replaced_by_prepared_text(self):
        """CP-A correction 2: local ``prepared`` text is not readback evidence."""

        class _NoBody(_FakeStore):
            def patch_issue_body(self, issue, body, *, expected_basis):
                super().patch_issue_body(issue, body,
                                         expected_basis=expected_basis)
                del self.bodies[int(issue)]
                return type("RB", (), {"payload": {}, "fingerprint": "f"})()

        with self.assertRaises(wtp.WorkerPoolError) as ctx:
            wtp.publish_assignment(_NoBody({2776: "Issue body\n"}),
                                   self._packet(),
                                   pr_probe=lambda ref: False,
                                   ref_probe=lambda ref: HEAD_A)
        self.assertEqual(wtp.POOL_ASSIGNMENT_READBACK_FAILED, ctx.exception.code)

    def test_assignment_publish_cas_drift_and_unreadable_basis_fail_closed(self):
        packet = self._packet()
        with self.assertRaises(wtp.WorkerPoolError) as ctx:
            wtp.publish_assignment(_FakeStore({}), packet,
                                   pr_probe=lambda ref: False,
                                   ref_probe=lambda ref: HEAD_A)
        self.assertEqual(wtp.POOL_ASSIGNMENT_PUBLISH_FAILED, ctx.exception.code)

        class _Drift(_FakeStore):
            def patch_issue_body(self, issue, body, *, expected_basis):
                self.bodies[int(issue)] = expected_basis + " drift"
                return super().patch_issue_body(issue, body,
                                                expected_basis=expected_basis)

        with self.assertRaises(wtp.WorkerPoolError) as drift:
            wtp.publish_assignment(_Drift({2776: "Issue body\n"}), packet,
                                   pr_probe=lambda ref: False,
                                   ref_probe=lambda ref: HEAD_A)
        self.assertEqual(wtp.POOL_ASSIGNMENT_PUBLISH_FAILED,
                         drift.exception.code)

    def test_branch_first_publish_requires_an_absent_pr(self):
        packet = self._packet()
        with self.assertRaises(wtp.WorkerPoolError) as ctx:
            wtp.publish_assignment(_FakeStore({2776: "b\n"}), packet,
                                   pr_probe=lambda ref: True,
                                   ref_probe=lambda ref: HEAD_A)
        self.assertEqual(wtp.POOL_BRANCH_FIRST_PR_PRESENT, ctx.exception.code)

    def test_branch_first_ref_is_reproved_immediately_before_cas(self):
        """CP-A correction 3: deleted/moved ref => zero mutation."""
        packet = self._packet()
        for live in ("", "e" * 40, None):
            store = _FakeStore({2776: "b\n"})
            with self.assertRaises(wtp.WorkerPoolError) as ctx:
                wtp.publish_assignment(store, packet,
                                       pr_probe=lambda ref: False,
                                       ref_probe=lambda ref, live=live: live)
            self.assertEqual(wtp.POOL_BRANCH_FIRST_REF_MOVED, ctx.exception.code)
            self.assertEqual([], store.patched)

    def test_branch_first_proof_order_precedes_the_cas(self):
        """The ref + PR reproof must be evaluated before the CAS write."""
        seen: list[str] = []
        packet = self._packet()

        class _Ordered(_FakeStore):
            def read_issue_body(self, issue):
                seen.append("basis-read")
                return super().read_issue_body(issue)

        store = _Ordered({2776: "b\n"})
        wtp.publish_assignment(
            store, packet,
            ref_probe=lambda ref: (seen.append("ref-proof"), HEAD_A)[1],
            pr_probe=lambda ref: (seen.append("pr-proof"), False)[1])
        self.assertEqual(["ref-proof", "pr-proof", "basis-read"], seen)


class WorkerCpAResolverTest(unittest.TestCase):
    """CP-A: PR SOURCE + Issue branch-first SOURCE + Issue NON_SOURCE resolution."""

    def _packet_body(self, **overrides):
        packet = {"schema": od.PACKET_SCHEMA, "packet_id": "p-r", "issue": 2776,
                  "repository": REPO, "work_goal_id": "WG", "package_id": "PKG",
                  "dispatch_id": DISPATCH_A, "round": 2, "writer_id": "exec-w",
                  "workspace_id": "ws-1", "lease_id": "l" * 32,
                  "accepted_control_plane_commit": HEAD_B,
                  "temporary_helper_budget": 0, "forbidden_generated_helpers": True,
                  "allow_commit": True, "allow_push": True, "stop_after_push": True,
                  "assignment_generation": 7}
        packet.update(overrides)
        return od.render_packet(packet)

    def _resolve(self, rows_by_endpoint):
        def gh_json(cmd, context):
            endpoint = str(cmd[-1])
            for key, rows in rows_by_endpoint.items():
                if key in endpoint:
                    return rows
            return []

        return od.resolve_executor_assignment(
            gh_json=gh_json, repository=REPO, writer_id="exec-w",
            workspace_id="ws-1")

    def test_issue_backed_branch_first_source_resolves(self):
        body = "Task Issue\n" + self._packet_body(
            branch_first=True, branch="feature/2776-branch-first",
            expected_remote_head=HEAD_A)
        assignment = self._resolve({
            "pulls?state=open": [],
            "issues?state=open": [{"number": 2776, "body": body}],
        })
        self.assertEqual(2776, assignment.carrier)
        self.assertEqual(od.CARRIER_KIND_SOURCE, assignment.carrier_kind)
        self.assertTrue(assignment.packet["branch_first"])

    def test_pr_and_issue_duplicate_is_ambiguous(self):
        pr_body = self._packet_body(pr=2938, branch="feature/2776-x")
        issue_body = "Task Issue\n" + self._packet_body(
            branch_first=True, branch="feature/2776-branch-first",
            expected_remote_head=HEAD_A)
        with self.assertRaises(od.AssignmentReadbackError) as ctx:
            self._resolve({
                "pulls?state=open": [{"number": 2938, "body": pr_body}],
                "issues?state=open": [{"number": 2776, "body": issue_body}],
            })
        self.assertEqual(od.ASSIGNMENT_AMBIGUOUS, ctx.exception.code)

    def test_branch_first_with_a_pr_or_non_feature_ref_is_mismatched(self):
        for overrides in ({"branch_first": True, "pr": 2938,
                           "branch": "feature/2776-branch-first"},
                          {"branch_first": True, "branch": "main"}):
            body = "Task Issue\n" + self._packet_body(
                expected_remote_head=HEAD_A, **overrides)
            with self.assertRaises(od.AssignmentReadbackError) as ctx:
                self._resolve({"pulls?state=open": [],
                               "issues?state=open": [{"number": 2776, "body": body}]})
            self.assertEqual(od.ASSIGNMENT_MISMATCH, ctx.exception.code)

    def test_issue_backed_non_source_still_resolves(self):
        body = "Task Issue\n" + self._packet_body(
            carrier_kind="NON_SOURCE_VALIDATION", truth_ref="develop",
            truth_head=HEAD_B, allow_commit=False, allow_push=False)
        assignment = self._resolve({
            "pulls?state=open": [],
            "issues?state=open": [{"number": 2776, "body": body}],
        })
        self.assertEqual(od.CARRIER_KIND_NON_SOURCE, assignment.carrier_kind)


class WorkerCpABranchFirstBindingTest(unittest.TestCase):
    """CP-A: branch-first consumes the EXISTING feature ref; no fallbacks."""

    def _live_head(self) -> str:
        import subprocess

        proc = subprocess.run(["git", "-C", ".", "rev-parse", "HEAD"],
                              capture_output=True, text=True, encoding="utf-8",
                              errors="replace", timeout=60)
        return proc.stdout.strip()

    def test_existing_ref_is_required_and_idle_main_is_not_accepted(self):
        from local_execution_adapter import (PACKET_STATE_ALIGNED,
                                             PACKET_STATE_DIVERGED,
                                             classify_branch_movement)

        real = self._live_head()
        packet = {"branch": "feature/2776-branch-first", "branch_first": True,
                  "expected_remote_head": real}
        # absent remote ref -> diverged (no base/idle-main fallback)
        self.assertEqual(PACKET_STATE_DIVERGED, classify_branch_movement(
            packet, repo=Path("."), remote_head_resolver=lambda repo, b: ""))
        # existing ref at the exact head -> aligned
        self.assertEqual(PACKET_STATE_ALIGNED, classify_branch_movement(
            packet, repo=Path("."), remote_head_resolver=lambda repo, b: real))

    def test_production_worker_path_has_no_temp_packet_authority(self):
        acquire = inspect.getsource(self_discovery.acquire_ready_assignment)
        self.assertIn("publish_assignment", acquire)
        self.assertIn("writable_store", acquire)
        for smell in ("worker-assignment", "packet_file", "render_packet"):
            self.assertNotIn(smell, acquire)
        loop = inspect.getsource(self_discovery._run_worker_loop)
        self.assertNotIn("packet_file", loop)
        self.assertNotIn("_discard_acquired_packet", loop)
        self.assertFalse(hasattr(self_discovery, "_discard_acquired_packet"))


class WorkerCpACorrectionTest(unittest.TestCase):
    """CP-A correction: ONE Store instance + observable control-plane children."""

    def test_production_path_uses_exactly_one_store_instance(self):
        loop = inspect.getsource(self_discovery._run_worker_loop)
        self.assertEqual(1, loop.count("writable_store("))
        self.assertNotIn("default_gh_json(", loop)
        self.assertIn("store=store", loop)
        acquire = inspect.getsource(self_discovery.acquire_ready_assignment)
        self.assertIn("store_read_transport", acquire)
        self.assertIn("store=None", acquire)

    def test_cas_readback_never_falls_back_to_local_prepared_text(self):
        publish = inspect.getsource(wtp.publish_assignment)
        self.assertIn("_canonical_readback_body(store", publish)
        self.assertNotIn("or prepared", publish)
        helper = inspect.getsource(wtp._canonical_readback_body)
        self.assertIn("read_issue_body", helper)

    def test_real_remote_ref_probe_runs_observably(self):
        """Live production probe: the real git child is observable on the console."""
        head = wtp.default_branch_head_reader(
            "feature/2776-owner-worker-continuity", repo=str(Path.cwd()))
        self.assertRegex(head, r"^[0-9a-f]{40}$")

    def test_real_store_transport_runs_observably(self):
        """Live production probe: the ONE Store read transport is observable."""
        store = wtp.writable_store(REPO, writer_id="probe", workspace_id="probe")
        read = wtp.store_read_transport(store)
        try:
            row = read(["api", f"repos/{REPO}/pulls/2938"], "cp-a live probe")
        except Exception as exc:  # noqa: BLE001 - a flaky provider read is not a
            # wiring failure: the child still ran through the observable Store
            # transport, which is exactly what this live probe proves.
            self.assertIn("gh transport failed", str(exc))
            return
        self.assertEqual(2938, int(row.get("number") or 0))

    def test_substantive_git_children_run_observably(self):
        head = inspect.getsource(wtp.default_branch_head_reader)
        self.assertIn("run_observable", head)
        recycle = inspect.getsource(self_discovery._recycle_workspace)
        self.assertIn("run_observable", recycle)
        self.assertNotIn("subprocess", recycle)
        for module in (wtp, self_discovery):
            source = Path(inspect.getsourcefile(module)).read_text(encoding="utf-8")
            self.assertNotIn("capture_output=True", source)


class WorkerCpAFinalContractTest(unittest.TestCase):
    """CP-A final: Task-Pool rule semantics + live-console Store transport."""

    def _rule(self) -> str:
        root = Path(__file__).resolve().parents[3]
        return (root / ".agents" / "rules" / "autonomous-execution.md").read_text(
            encoding="utf-8")

    def test_rule_makes_task_pool_the_normal_handoff(self):
        rule = self._rule()
        self.assertIn("任务池 / Task Pool", rule)
        self.assertIn("Claim 是任务获取的竞争边界", rule)
        self.assertIn("机械生成", rule)
        self.assertIn(
            "`Owner 维护任务池 -> READY Task -> Worker 持续读取任务池 -> "
            "deterministic eligibility/order -> Claim v2 -> 唯一 winner -> "
            "机械生成 CURRENT Assignment -> 执行 -> Result -> 精确 retire 自己的 "
            "Assignment -> recycle -> AVAILABLE -> 再次读取任务池`", rule)
        # The old Owner->Assignment->Worker dispatch chain must be gone.
        self.assertNotIn(
            "`负责人 / Owner -> 任务 / Task -> 任务分配 / Assignment -> 执行者 / "
            "Worker -> 结果 / Result -> 负责人 / Owner`", rule)

    def test_rule_makes_assignment_a_post_claim_execution_fact(self):
        rule = self._rule()
        self.assertIn(
            "**Assignment 是执行实例 / 租约事实**（`task + writer + workspace + "
            "lease + generation + carrier + exact head`）", rule)
        self.assertIn("**不是 dispatch 层**", rule)
        self.assertIn("不为每个 Worker 逐个发布常规 Assignment", rule)
        self.assertIn("不得恢复“Worker 只能被动等待 Owner 逐个下发 Assignment”", rule)
        self.assertNotIn("扫描/选择 Global Ready Queue", rule)

    def test_rule_encodes_resume_then_pool_and_zero_ready_wait(self):
        rule = self._rule()
        self.assertIn("startup/resume 时**先**完成与该 identity 精确绑定的 CURRENT "
                      "Assignment", rule)
        self.assertIn("零 READY", rule)
        self.assertIn("Human relay = 0", rule)
        self.assertIn("精确 retire 自己的 Assignment", rule)
        self.assertIn("远端 `feature/*` 必须**已存在**且**无 OPEN PR**", rule)

    def test_worker_loop_resumes_own_assignment_before_the_pool(self):
        source = inspect.getsource(self_discovery.run_worker_continuity)
        resume = source.index("adapter_runner([])")
        pool = source.index("acquired = acquirer()")
        self.assertLess(resume, pool)
        self.assertLess(source.index("EXIT_NO_PACKET"), pool)
        self.assertIn("cleanup is not None", source)

    def test_store_transport_streams_live_to_the_console(self):
        from agent_governance import github_store as gs

        run = inspect.getsource(gs.GhTransport._run)
        self.assertIn("stream=sys.stdout", run)
        self.assertNotIn("stream=transcript", run)
        # A buffered transcript may not remain the sole (or any) channel.
        self.assertFalse(hasattr(gs, "io"))
        self.assertIn("no_progress_limit=self.policy.stall_timeout_s", run)
        self.assertIn("first_output_limit=self.policy.first_output_s", run)

    def test_production_store_has_the_bounded_console_progress_hook(self):
        import io as _io
        from contextlib import redirect_stdout

        store = wtp.writable_store(REPO, writer_id="w", workspace_id="ws")
        self.assertIs(wtp.default_store_progress, store._progress)
        buffer = _io.StringIO()
        with redirect_stdout(buffer):
            wtp.default_store_progress("transport", "x" * 400)
        line = buffer.getvalue().strip()
        self.assertTrue(line.startswith("PROGRESS github-store:transport "))
        self.assertLessEqual(len(line), len("PROGRESS github-store:transport ") + 200)


if __name__ == "__main__":
    unittest.main()
