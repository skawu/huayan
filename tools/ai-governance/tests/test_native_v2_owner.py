from __future__ import annotations

import contextlib
import json
import sys
import unittest
from pathlib import Path
from unittest import mock

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import native_v2 as nv_mod  # noqa: E402
import native_v2_owner as adapter  # noqa: E402
from agent_governance import work_control_v2 as wc  # noqa: E402
from agent_governance import work_control_v2_owner as owner  # noqa: E402


def issue_body(**over):
    lines = [
        "Parent WBS: #3", "Programme: #2548", "Product Stage: V0.0",
        "Product Version: V0.0.0.0", "Work Type: AtomicTask", "Priority: P0",
        "Primary Responsible Role: HR-04", "Execution Role: HR-DEV-01",
        "Acceptance Role: HR-05", "Max Rounds: 2 semantic rounds",
        "Work Goal ID: `WG-X`", "", "## goal", "implement things",
    ]
    return "\n".join(lines)


def issue_data(body=None, number=7):
    return {"number": number, "state": "open",
            "body": body if body is not None else issue_body()}


class StaticFactsTest(unittest.TestCase):
    def test_parse_static_facts(self):
        facts = adapter.parse_static_facts(issue_data())
        self.assertEqual(7, facts["issue"])
        self.assertEqual("AtomicTask", facts["work_type"])
        self.assertEqual("V0.0", facts["product_stage"])
        self.assertEqual("V0.0.0.0", facts["product_version"])
        self.assertEqual(3, facts["parent_issue"])
        self.assertEqual("WG-X", facts["work_goal_id"])
        self.assertEqual(2, facts["max_rounds"])

    def test_missing_required_fact_fails_closed(self):
        body = issue_body().replace("Work Type: AtomicTask\n", "")
        with self.assertRaisesRegex(adapter.OwnerAdapterError, "work_type"):
            adapter.parse_static_facts(issue_data(body=body))

    def test_unparsable_parent_fails_closed(self):
        body = issue_body().replace("Parent WBS: #3", "Parent WBS: broken")
        with self.assertRaisesRegex(adapter.OwnerAdapterError, "Parent WBS"):
            adapter.parse_static_facts(issue_data(body=body))


class StructuralAdmissionWiringTest(unittest.TestCase):
    def _collected(self, **over):
        base = dict(issue=7, project_number=2, item_count=1,
                    work_type="AtomicTask", product_stage="V0.0",
                    product_version="V0.0.0.0", parent_issue=3,
                    parent_item_count=1, github_parent_number=3)
        base.update(over)
        return adapter.ready_admission.ProjectAdmissionFacts(**base)

    def test_admission_uses_collected_facts_not_hardcode(self):
        facts = adapter.parse_static_facts(issue_data())
        facts["owner_gate"] = "not-required"
        with mock.patch.object(adapter.ready_admission,
                               "collect_project_admission",
                               return_value=self._collected()) as collect:
            gate = adapter.structural_admission_for(facts)
        self.assertTrue(gate.ok, gate.reason)
        collect.assert_called_once()

    def test_admission_blocks_on_project_drift(self):
        facts = adapter.parse_static_facts(issue_data())
        facts["owner_gate"] = "not-required"
        with mock.patch.object(adapter.ready_admission,
                               "collect_project_admission") as collect:
            collect.return_value = self._collected(item_count=0)
            gate = adapter.structural_admission_for(facts)
        self.assertFalse(gate.ok)
        self.assertEqual("SA-ITEM-NOT-EXACTLY-ONCE", gate.code)


class ActionTransactionTest(unittest.TestCase):
    def _args(self, **over):
        argv = ["--issue", "7", "--action", "block"]
        ns = adapter.build_parser().parse_args(argv)
        for k, v in over.items():
            setattr(ns, k, v)
        return ns

    def test_block_full_transaction_with_readback(self):
        collected = adapter.ready_admission.ProjectAdmissionFacts(
            issue=7, project_number=2, item_count=1, work_type="AtomicTask",
            product_stage="V0.0", product_version="V0.0.0.0", parent_issue=3,
            parent_item_count=1, github_parent_number=3)
        store = {"body": issue_body()}

        def read(i, g):
            return issue_data(body=store["body"])

        def patch(i, b, *, expected_basis=None, transport=None):
            store["body"] = b
            return {"number": i, "body": b}

        with mock.patch.object(adapter, "read_issue", read), \
                mock.patch.object(adapter, "patch_issue_body", patch), \
                mock.patch.object(adapter.ready_admission,
                                  "collect_project_admission",
                                  return_value=collected):
            ready_report = adapter.run(self._args(
                action="ready", owner_gate="not-required", package_id="PKG-7"))
            self.assertTrue(ready_report["ok"])
            report = adapter.run(self._args())
        self.assertTrue(report["ok"])
        self.assertEqual("blocked", report["state"])
        self.assertEqual(2, report["revision"])

    def test_ready_publication_via_adapter(self):
        args = self._args(action="ready", owner_gate="not-required",
                          package_id="PKG-7")
        facts_store = {"body": issue_body()}

        def read(i, g):
            return issue_data(body=facts_store["body"])

        def patch(i, b, *, expected_basis=None, transport=None):
            facts_store["body"] = b
            return {"number": i, "body": b}

        collected = adapter.ready_admission.ProjectAdmissionFacts(
            issue=7, project_number=2, item_count=1, work_type="AtomicTask",
            product_stage="V0.0", product_version="V0.0.0.0", parent_issue=3,
            parent_item_count=1, github_parent_number=3)
        with mock.patch.object(adapter, "read_issue", read), \
                mock.patch.object(adapter, "patch_issue_body", patch), \
                mock.patch.object(adapter.ready_admission,
                                  "collect_project_admission",
                                  return_value=collected):
            report = adapter.run(args)
        self.assertTrue(report["ok"])
        self.assertEqual("ready", report["state"])
        self.assertEqual(1, report["revision"])
        # exact readback: body now carries exactly one WC block
        control, code, diag = wc.parse_work_control(facts_store["body"])
        self.assertEqual(wc.WC2_OK, code, diag)
        self.assertEqual(wc.STATE_READY, control.state)
        self.assertEqual("not-required", control.owner_gate)

    def test_transition_write_carries_the_prepared_cas_basis(self):
        """B: a non-dry-run transition must hand the CAS read basis to the write.

        The Owner write now travels through the canonical deliberately-writable
        Store CAS, so the adapter must pass the body basis it just re-proved; a
        write without that basis would be a non-CAS mutation.
        """
        args = self._args(action="ready", owner_gate="not-required",
                          package_id="PKG-7")
        store = {"body": issue_body()}
        seen = []

        def read(i, g):
            return issue_data(body=store["body"])

        def patch(i, b, *, expected_basis=None, transport=None):
            seen.append(expected_basis)
            store["body"] = b
            return {"number": i, "body": b}

        collected = adapter.ready_admission.ProjectAdmissionFacts(
            issue=7, project_number=2, item_count=1, work_type="AtomicTask",
            product_stage="V0.0", product_version="V0.0.0.0", parent_issue=3,
            parent_item_count=1, github_parent_number=3)
        with mock.patch.object(adapter, "read_issue", read), \
                mock.patch.object(adapter, "patch_issue_body", patch), \
                mock.patch.object(adapter.ready_admission,
                                  "collect_project_admission",
                                  return_value=collected):
            report = adapter.run(args)
        self.assertTrue(report["ok"])
        self.assertEqual(1, len(seen), "exactly one transition write")
        self.assertIsNotNone(seen[0],
                             "the prepared CAS basis must reach the write")

    def test_ready_blocked_by_structural_admission(self):
        args = self._args(action="ready", owner_gate="not-required",
                          package_id="PKG-7")
        collected = adapter.ready_admission.ProjectAdmissionFacts(
            issue=7, project_number=2, item_count=0, work_type="AtomicTask",
            product_stage="V0.0", product_version="V0.0.0.0", parent_issue=3,
            parent_item_count=1, github_parent_number=3)
        with mock.patch.object(adapter, "read_issue",
                               lambda i, g: issue_data()), \
                mock.patch.object(adapter.ready_admission,
                                  "collect_project_admission",
                                  return_value=collected):
            with self.assertRaisesRegex(adapter.OwnerAdapterError,
                                        "SA-ITEM-NOT-EXACTLY-ONCE"):
                adapter.run(args)

    def test_resume_requires_owner_round_policy(self):
        with mock.patch.object(adapter, "read_issue",
                               lambda i, g: issue_data()):
            with self.assertRaisesRegex(adapter.OwnerAdapterError,
                                        "round-policy"):
                adapter.run(self._args(action="resume"))

    def test_no_hardcoded_issue_dependency(self):
        source = Path(adapter.__file__).read_text(encoding="utf-8")
        self.assertNotIn("2557", source)


def _ready_body(revision=1, deps=None):
    """A body carrying a ready WC (dispatch/round stable across repairs)."""
    control = wc.WorkControlV2(
        revision=revision, work_goal_id="WG-2545", issue=2545,
        package_id="PKG-2545", state=wc.STATE_READY,
        dispatch_id="4" * 32, round=1, max_rounds=1, mode=wc.MODE_FRESH,
        priority="P1", queue_order=71, executor_profile="local-senior-dev",
        route="docs.formal",
        dependencies={"issues": [2483]} if deps is None else deps,
        base_policy="remote-main-at-claim", owner_gate="approved",
        planned_exit="waiting-review", correction=None)
    return "body head\n" + wc.render_work_control(control)


class DependencyAuthorityTest(unittest.TestCase):
    """#2628: parent (hierarchy) and execution dependencies are separated."""

    def _args(self, **over):
        argv = ["--issue", "7", "--action", "ready",
                "--owner-gate", "not-required", "--package-id", "PKG-7"]
        ns = adapter.build_parser().parse_args(argv)
        for k, v in over.items():
            setattr(ns, k, v)
        return ns

    def _collected(self, **over):
        base = dict(issue=7, project_number=2, item_count=1,
                    work_type="AtomicTask", product_stage="V0.0",
                    product_version="V0.0.0.0", parent_issue=3,
                    parent_item_count=1, github_parent_number=3)
        base.update(over)
        return adapter.ready_admission.ProjectAdmissionFacts(**base)

    def _run_ready(self, args):
        collected = self._collected()
        store = {"body": issue_body()}
        with mock.patch.object(adapter, "read_issue",
                               lambda i, g: issue_data(body=store["body"])), \
                mock.patch.object(adapter, "patch_issue_body",
                                  lambda i, b, *, expected_basis=None,
                                         transport=None:
                                  store.update(body=b) or
                                  {"number": i, "body": b}), \
                mock.patch.object(adapter.ready_admission,
                                  "collect_project_admission",
                                  return_value=collected):
            report = adapter.run(args)
        return report, store

    def test_future_ready_does_not_inject_parent(self):
        """parent #3 stays a Structural Admission fact only."""
        report, store = self._run_ready(self._args())
        self.assertTrue(report["ok"])
        control, code, diag = wc.parse_work_control(store["body"])
        self.assertEqual(wc.WC2_OK, code, diag)
        self.assertEqual({"issues": [], "prs": []},
                         control.as_dict()["dependencies"],
                         "parent must never be injected as dependency")

    def test_explicit_dependency_args_round_trip(self):
        report, store = self._run_ready(self._args(
            dependency_issue=[2488, 2487, 2488], dependency_pr=[2627]))
        self.assertTrue(report["ok"])
        control, code, diag = wc.parse_work_control(store["body"])
        self.assertEqual(wc.WC2_OK, code, diag)
        deps = control.as_dict()["dependencies"]
        self.assertEqual([2487, 2488], deps["issues"],
                         "duplicates collapse into sorted unique ints")
        self.assertEqual([2627], deps["prs"])

    def test_structural_admission_still_enforces_native_parent(self):
        """The parent fact stays enforced by Structural Admission."""
        facts = adapter.parse_static_facts(issue_data())
        facts["owner_gate"] = "not-required"
        with mock.patch.object(
                adapter.ready_admission, "collect_project_admission",
                return_value=self._collected(github_parent_number=9)):
            gate = adapter.structural_admission_for(facts)
        self.assertFalse(gate.ok)
        self.assertEqual("SA-NATIVE-PARENT-DRIFT", gate.code)


class RepairDependenciesTransitionTest(unittest.TestCase):
    """Owner-only audited repair: only revision+1 and dependencies change."""

    def _expected(self, body):
        return owner.expected_authority(2545, body)

    def test_repair_changes_only_revision_and_dependencies(self):
        body = _ready_body()
        prepared = owner.prepare_repair_dependencies(
            body, self._expected(body),
            dependencies={"issues": [2487, 2488, 2538, 2539, 2540, 2541,
                                     2542, 2543, 2544], "prs": []})
        control = prepared.new_control
        self.assertEqual(2, control.revision)
        self.assertEqual([2487, 2488, 2538, 2539, 2540, 2541, 2542, 2543,
                          2544], control.dependencies["issues"])
        self.assertEqual([], control.dependencies["prs"])
        self.assertEqual("4" * 32, control.dispatch_id, "dispatch preserved")
        self.assertEqual(1, control.round, "round preserved")
        self.assertEqual(wc.STATE_READY, control.state)
        self.assertEqual(1, control.max_rounds)
        self.assertEqual("WG-2545", control.work_goal_id)
        self.assertEqual("PKG-2545", control.package_id)
        self.assertEqual("P1", control.priority)
        self.assertEqual(71, control.queue_order)
        self.assertEqual("docs.formal", control.route)
        self.assertEqual("local-senior-dev", control.executor_profile)
        self.assertEqual("remote-main-at-claim", control.base_policy)
        self.assertEqual("approved", control.owner_gate)
        self.assertEqual("waiting-review", control.planned_exit)
        self.assertIsNone(control.correction)
        # exact readback round-trip
        readback = owner.verify_readback(prepared.new_body, prepared)
        self.assertEqual(control, readback)

    def test_repair_rejects_non_ready_state(self):
        body = _ready_body().replace('"state": "ready"', '"state": "blocked"')
        with self.assertRaisesRegex(owner.OwnerTransitionError,
                                    "state=ready"):
            owner.prepare_repair_dependencies(
                body, self._expected(body),
                dependencies={"issues": [2487], "prs": []})

    def test_repair_rejects_identical_dependencies(self):
        body = _ready_body(deps={"issues": [2487], "prs": []})
        with self.assertRaisesRegex(owner.OwnerTransitionError,
                                    "nothing to repair"):
            owner.prepare_repair_dependencies(
                body, self._expected(body),
                dependencies={"issues": [2487], "prs": []})

    def test_repair_rejects_non_positive_and_non_int(self):
        body = _ready_body()
        with self.assertRaisesRegex(owner.OwnerTransitionError, "positive"):
            owner.prepare_repair_dependencies(
                body, self._expected(body),
                dependencies={"issues": [0], "prs": []})
        with self.assertRaisesRegex(owner.OwnerTransitionError, "integers"):
            owner.prepare_repair_dependencies(
                body, self._expected(body),
                dependencies={"issues": ["2487"], "prs": []})
        with self.assertRaisesRegex(owner.OwnerTransitionError, "integers"):
            owner.prepare_repair_dependencies(
                body, self._expected(body),
                dependencies={"issues": [True], "prs": []})

    def test_repair_requires_explicit_set_at_cli(self):
        ns = adapter.build_parser().parse_args(
            ["--issue", "2545", "--action", "repair-dependencies"])
        with self.assertRaisesRegex(adapter.OwnerAdapterError,
                                    "explicit replacement"):
            adapter.prepare_action(ns, _ready_body(), {})


class RepairExecutorProfileTransitionTest(unittest.TestCase):
    """#2629: audited Owner profile repair, only revision+1 + profile change."""

    def _expected(self, body):
        return owner.expected_authority(2545, body)

    def test_repair_changes_only_revision_and_profile(self):
        body = _ready_body()  # executor_profile=local-senior-dev
        prepared = owner.prepare_repair_executor_profile(
            body, self._expected(body), executor_profile="HR-DEV-01")
        control = prepared.new_control
        self.assertEqual(2, control.revision, "#2545-equivalent revision 1->2")
        self.assertEqual("HR-DEV-01", control.executor_profile)
        # every other field byte/semantic preserved
        self.assertEqual("4" * 32, control.dispatch_id, "dispatch preserved")
        self.assertEqual(1, control.round, "round preserved")
        self.assertEqual(wc.STATE_READY, control.state)
        self.assertEqual({"issues": [2483]}, control.dependencies,
                         "dependencies must be preserved")
        self.assertEqual(1, control.max_rounds)
        self.assertEqual("WG-2545", control.work_goal_id)
        self.assertEqual("PKG-2545", control.package_id)
        self.assertEqual("P1", control.priority)
        self.assertEqual(71, control.queue_order)
        self.assertEqual("docs.formal", control.route)
        self.assertEqual("remote-main-at-claim", control.base_policy)
        self.assertEqual("approved", control.owner_gate)
        self.assertEqual("waiting-review", control.planned_exit)
        self.assertIsNone(control.correction)
        # exact readback round-trip
        readback = owner.verify_readback(prepared.new_body, prepared)
        self.assertEqual(control, readback)

    def test_repair_rejects_non_ready_state(self):
        body = _ready_body().replace('"state": "ready"', '"state": "blocked"')
        with self.assertRaisesRegex(owner.OwnerTransitionError,
                                    "state=ready"):
            owner.prepare_repair_executor_profile(
                body, self._expected(body), executor_profile="HR-DEV-01")

    def test_repair_rejects_blank_and_same_profile(self):
        body = _ready_body()
        with self.assertRaisesRegex(owner.OwnerTransitionError, "non-empty"):
            owner.prepare_repair_executor_profile(
                body, self._expected(body), executor_profile="   ")
        with self.assertRaisesRegex(owner.OwnerTransitionError,
                                    "nothing to repair"):
            owner.prepare_repair_executor_profile(
                body, self._expected(body), executor_profile="local-senior-dev")

    def test_repair_rejects_malformed_profile(self):
        body = _ready_body()
        with self.assertRaisesRegex(owner.OwnerTransitionError, "non-empty"):
            owner.prepare_repair_executor_profile(
                body, self._expected(body), executor_profile=None)
        with self.assertRaisesRegex(owner.OwnerTransitionError, "non-empty"):
            owner.prepare_repair_executor_profile(
                body, self._expected(body), executor_profile=123)

    def test_repair_requires_explicit_profile_at_cli(self):
        ns = adapter.build_parser().parse_args(
            ["--issue", "2545", "--action", "repair-executor-profile"])
        with self.assertRaisesRegex(adapter.OwnerAdapterError,
                                    "--executor-profile"):
            adapter.prepare_action(ns, _ready_body(), {})


class RepairFactsProofTest(unittest.TestCase):
    """Pre-mutation live-fact proof: any unmet fact => BLOCK before mutation."""

    def _env(self, *, comments=None, open_prs=(True, []), dep_states=None,
             dep_prs=None, target_error=False, patch_no_effect=False,
             action="repair-dependencies", profile=None, profile_same=False):
        """Fake live environment for repair preparation AND full run().

        The issue store starts at the ready rev-1 body; ``patch_issue_body``
        echoes the desired body and (unless ``patch_no_effect``) also updates
        the store, so the post-PATCH fresh GET reflects what really landed —
        a lying PATCH response cannot mask drift.  ``calls`` counts PATCH and
        ``read_issue`` invocations.  ``action`` defaults to the dependency
        repair; pass ``action="repair-executor-profile"`` to exercise the
        profile repair (which requires no dependency arguments).
        """
        cli = ["--issue", "2545", "--action", action]
        if action == "repair-dependencies":
            cli += ["--dependency-issue", "2487"]
            for pr_number in (dep_prs or []):
                cli += ["--dependency-pr", str(pr_number)]
        else:
            cli += ["--executor-profile",
                    "local-senior-dev" if profile_same
                    else (profile or "HR-DEV-01")]
        ns = adapter.build_parser().parse_args(cli)
        calls = {"patch": 0, "read_issue": 0}
        # canonical static lines (parse_static_facts) + ready WC block
        store = {"body": issue_body() + "\n" + _ready_body()}

        def fake_comments(i):
            return comments if comments is not None else []

        def fake_read_issue(i, g):
            calls["read_issue"] += 1
            if target_error and i == 2545:
                raise nv_mod.NativeV2Error(f"gh failed: read issue #{i}")
            state = "open" if i == 2545 else "closed"
            if dep_states and i in dep_states:
                state = dep_states[i]
            return {"number": i, "state": state, "body": store["body"]}

        def fake_read_pr(p, g):
            return {"number": p, "merged": bool((dep_prs or {}).get(p))}

        def fake_patch(i, b, *, expected_basis=None, transport=None):
            calls["patch"] += 1
            if not patch_no_effect:
                store["body"] = b
            return {"number": i, "body": b}

        stack = contextlib.ExitStack()
        stack.enter_context(mock.patch.object(adapter, "read_issue",
                                              fake_read_issue))
        stack.enter_context(mock.patch.object(adapter, "read_issue_comments",
                                              fake_comments))
        stack.enter_context(mock.patch.object(adapter, "_gh_json",
                                              lambda c, x: {}))
        stack.enter_context(mock.patch.object(nv_mod, "fetch_open_prs",
                                              lambda i, g: open_prs))
        stack.enter_context(mock.patch.object(nv_mod, "read_pr", fake_read_pr))
        stack.enter_context(mock.patch.object(adapter, "patch_issue_body",
                                              fake_patch))
        return stack, ns, calls

    def _run(self, *, comments=None, open_prs=(True, []), dep_states=None,
             dep_prs=None, action="repair-dependencies", profile=None):
        """prepare_action happy path (prepare only, no PATCH expected)."""
        stack, ns, calls = self._env(comments=comments, open_prs=open_prs,
                                     dep_states=dep_states, dep_prs=dep_prs,
                                     action=action, profile=profile)
        with stack:
            prepared = adapter.prepare_action(
                ns, _ready_body(), {"issue": 2545, "parent_issue": 2557})
        return prepared, calls

    def _run_blocked(self, **kw):
        """prepare_action that must BLOCK; returns (message, calls)."""
        stack, ns, calls = self._env(**kw)
        with stack:
            with self.assertRaises(adapter.OwnerAdapterError) as caught:
                adapter.prepare_action(
                    ns, _ready_body(), {"issue": 2545, "parent_issue": 2557})
        return str(caught.exception), calls

    def test_happy_path_prepares_without_mutation(self):
        prepared, calls = self._run()
        self.assertEqual(2, prepared.new_control.revision)
        self.assertEqual(0, calls["patch"],
                         "prepare_action alone must never PATCH")

    def test_active_claim_blocks(self):
        import check_claim_arbitration as cca

        claim_payload = {
            "schema_version": 2, "claim_id": "c1", "issue": 2545,
            "package_id": "PKG-2545", "dispatch_id": "4" * 32,
            "agent_id": "agent-A",
            "claimed_at": "2026-09-01T00:00:00+00:00",
            "lease_until": "2026-09-02T00:00:00+00:00", "round": 1,
            "start_sha": "b" * 40}
        body = (f"{cca.CLAIM_V2_MARKER}\n```json\n"
                + json.dumps({cca.CLAIM_V2_PAYLOAD_KEY: claim_payload})
                + "\n```")
        with self.assertRaisesRegex(adapter.OwnerAdapterError, "Claim"):
            self._run(comments=[{"body": body}])

    def test_current_result_blocks(self):
        import self_discovery_core as sdc

        result_payload = {"dispatch_id": "4" * 32, "status": "waiting-review"}
        body = (f"{sdc.RESULT_V2_MARKER}\n```json\n"
                + json.dumps({sdc.RESULT_V2_PAYLOAD_KEY: result_payload})
                + "\n```")
        with self.assertRaisesRegex(adapter.OwnerAdapterError, "Result"):
            self._run(comments=[{"body": body}])

    def test_open_delivery_pr_blocks(self):
        with self.assertRaisesRegex(adapter.OwnerAdapterError,
                                    "open delivery PR"):
            self._run(open_prs=(True, [{"number": 2627}]))

    def test_unreadable_open_pr_facts_fail_closed(self):
        with self.assertRaisesRegex(adapter.OwnerAdapterError, "unreadable"):
            self._run(open_prs=(False, []))

    def test_dependency_issue_not_closed_blocks(self):
        with self.assertRaisesRegex(adapter.OwnerAdapterError,
                                    "not closed"):
            self._run(dep_states={2487: "open"})

    def test_dependency_pr_not_merged_blocks(self):
        with self.assertRaisesRegex(adapter.OwnerAdapterError,
                                    "not merged"):
            self._run(dep_prs={2627: False})

    def test_unreadable_claim_facts_fail_closed(self):
        import check_claim_arbitration as cca

        with self.assertRaisesRegex(adapter.OwnerAdapterError,
                                    "Claim facts unreadable"):
            self._run(comments=[{"body": cca.CLAIM_V2_MARKER + " broken"}])

    def test_unreadable_result_facts_fail_closed(self):
        import self_discovery_core as sdc

        with self.assertRaisesRegex(adapter.OwnerAdapterError,
                                    "Result facts unreadable"):
            self._run(comments=[{"body": sdc.RESULT_V2_MARKER + " broken"}])

    # ------------------------------------------------------------------ #
    # C1 — target Issue liveness (correction packet 5492900750)
    # ------------------------------------------------------------------ #
    def test_closed_target_issue_blocks_before_patch(self):
        message, calls = self._run_blocked(dep_states={2545: "closed"})
        self.assertIn("not open", message)
        self.assertEqual(0, calls["patch"], "closed target => no mutation")
        self.assertEqual(1, calls["read_issue"],
                         "target liveness must be a fresh GitHub read")

    def test_unreadable_target_issue_fails_closed(self):
        message, calls = self._run_blocked(target_error=True)
        self.assertIn("unreadable", message)
        self.assertEqual(0, calls["patch"], "unreadable target => no mutation")

    # ------------------------------------------------------------------ #
    # C2 — true post-PATCH fresh read-back (correction packet 5492900750)
    # ------------------------------------------------------------------ #
    def test_patch_response_cannot_substitute_fresh_readback(self):
        stack, ns, calls = self._env(patch_no_effect=True)
        with stack:
            with self.assertRaisesRegex(adapter.OwnerAdapterError,
                                        "verification FAILED"):
                adapter.run(ns)
        self.assertEqual(1, calls["patch"], "PATCH happened, then drift")
        self.assertGreaterEqual(
            calls["read_issue"], 3,
            "initial read + CAS re-proof + post-PATCH fresh GET required")

    def test_run_repair_happy_path_uses_fresh_readback(self):
        stack, ns, calls = self._env()
        with stack:
            report = adapter.run(ns)
        self.assertTrue(report["ok"])
        self.assertEqual(2, report["revision"])
        self.assertEqual(1, calls["patch"])
        self.assertGreaterEqual(calls["read_issue"], 3)

    # ---- #2629: profile-repair shares the guard + fresh read-back --------- #
    def test_profile_repair_happy_path_prepares_without_mutation(self):
        prepared, calls = self._run(action="repair-executor-profile")
        self.assertEqual(2, prepared.new_control.revision)
        self.assertEqual("HR-DEV-01", prepared.new_control.executor_profile)
        self.assertEqual(0, calls["patch"],
                         "prepare_action alone must never PATCH")

    def test_profile_repair_same_value_blocks_before_patch(self):
        message, calls = self._run_blocked(action="repair-executor-profile",
                                           profile_same=True)
        self.assertIn("nothing to repair", message)
        self.assertEqual(0, calls["patch"])

    def test_profile_repair_blank_profile_blocks(self):
        message, calls = self._run_blocked(action="repair-executor-profile",
                                           profile="   ")
        self.assertIn("non-empty", message)
        self.assertEqual(0, calls["patch"])

    def test_profile_repair_closed_target_blocks(self):
        message, calls = self._run_blocked(
            action="repair-executor-profile", dep_states={2545: "closed"})
        self.assertIn("not open", message)
        self.assertEqual(0, calls["patch"])

    def test_profile_repair_active_claim_blocks(self):
        import check_claim_arbitration as cca

        claim_payload = {
            "schema_version": 2, "claim_id": "c1", "issue": 2545,
            "package_id": "PKG-2545", "dispatch_id": "4" * 32,
            "agent_id": "agent-A",
            "claimed_at": "2026-09-01T00:00:00+00:00",
            "lease_until": "2026-09-02T00:00:00+00:00", "round": 1,
            "start_sha": "b" * 40}
        body = (f"{cca.CLAIM_V2_MARKER}\n```json\n"
                + json.dumps({cca.CLAIM_V2_PAYLOAD_KEY: claim_payload})
                + "\n```")
        with self.assertRaisesRegex(adapter.OwnerAdapterError, "Claim"):
            self._run(action="repair-executor-profile",
                      comments=[{"body": body}])

    def test_profile_repair_current_result_blocks(self):
        import self_discovery_core as sdc

        result_payload = {"dispatch_id": "4" * 32, "status": "waiting-review"}
        body = (f"{sdc.RESULT_V2_MARKER}\n```json\n"
                + json.dumps({sdc.RESULT_V2_PAYLOAD_KEY: result_payload})
                + "\n```")
        with self.assertRaisesRegex(adapter.OwnerAdapterError, "Result"):
            self._run(action="repair-executor-profile",
                      comments=[{"body": body}])

    def test_profile_repair_open_delivery_pr_blocks(self):
        with self.assertRaisesRegex(adapter.OwnerAdapterError,
                                    "open delivery PR"):
            self._run(action="repair-executor-profile",
                      open_prs=(True, [{"number": 2627}]))

    def test_profile_repair_unreadable_facts_fail_closed(self):
        with self.assertRaisesRegex(adapter.OwnerAdapterError, "unreadable"):
            self._run(action="repair-executor-profile",
                      open_prs=(False, []))

    def test_profile_repair_patch_cannot_substitute_fresh_readback(self):
        stack, ns, calls = self._env(action="repair-executor-profile",
                                     patch_no_effect=True)
        with stack:
            with self.assertRaisesRegex(adapter.OwnerAdapterError,
                                        "verification FAILED"):
                adapter.run(ns)
        self.assertEqual(1, calls["patch"])
        self.assertGreaterEqual(
            calls["read_issue"], 3,
            "initial read + CAS re-proof + post-PATCH fresh GET required")

    def test_profile_repair_run_happy_path_fresh_readback(self):
        stack, ns, calls = self._env(action="repair-executor-profile")
        with stack:
            report = adapter.run(ns)
        self.assertTrue(report["ok"])
        self.assertEqual(2, report["revision"])
        self.assertEqual("HR-DEV-01", report["executor_profile"])
        self.assertEqual(1, calls["patch"])
        self.assertGreaterEqual(calls["read_issue"], 3)


# #2669 C4: hermetic fixtures must carry REAL comparable UTC timestamps.  A
# placeholder such as ``"t"`` cannot prove any Claim/Result ordering invariant,
# so every raw Result now publishes a concrete ISO-8601 instant.
#: default raw Result instant: strictly AFTER the default Claim instant below
#: => the valid pre-terminal (Claim-before-Result) production shape.
_RAW_RESULT_PUBLISHED_AT = "2026-09-01T00:00:05+00:00"
_CLAIM_CLAIMED_AT_PRE_TERMINAL = "2026-09-01T00:00:00+00:00"
#: real #2665 production shape: terminal Result FIRST, late Claim afterwards.
_RESULT_PUBLISHED_AT_2665 = "2026-09-05T23:58:45.844896Z"
_CLAIM_CLAIMED_AT_2665 = "2026-09-05T23:58:50.933426Z"


def _failed_mechanical_comment(*, dispatch="4" * 32, status=None,
                               claimed=None, active_pr=None, head_sha=None,
                               docs=None, pr=None, raw=False,
                               machine_code="B-BRANCH-MISSING",
                               published_at=_RAW_RESULT_PUBLISHED_AT):
    """Hermetic Result-v2 comment (canonical build for the happy shape).

    ``raw=True`` hand-renders the payload instead of going through
    ``build_result`` so guard branches that valid production records cannot
    reach through the builder (claimed=true / delivery identity) stay
    testable against the exact parser path.
    """
    import native_v2_result as nvr
    import self_discovery_core as sdc
    evidence = {
        "claimed": False if claimed is None else claimed,
        "claim_id": "", "claim_comment_id": "",
        "docs": False if docs is None else docs,
        "pr": False if pr is None else pr,
        "machine_code": machine_code,
        "machine_reason": "resume requires the delivery branch to exist",
        "start_sha": "b" * 40,
    }
    if raw:
        payload = {
            "schema_version": 2, "result_id": "r-1", "issue": 2545,
            "work_goal_id": "WG-2545", "package_id": "PKG-2545",
            "dispatch_id": dispatch,
            "status": status or nvr.STATUS_FAILED_MECHANICAL,
            "round": 1, "agent_id": "agent-A",
            "published_at": published_at,
            "evidence": evidence, "active_pr": active_pr,
            "head_sha": head_sha,
        }
        body = (f"{sdc.RESULT_V2_MARKER}\n```json\n"
                + json.dumps({sdc.RESULT_V2_PAYLOAD_KEY: payload}) + "\n```")
        return {"body": body}
    result = nvr.build_result(
        issue=2545, work_goal_id="WG-2545", package_id="PKG-2545",
        dispatch_id=dispatch, status=status or nvr.STATUS_FAILED_MECHANICAL,
        round=1, agent_id="agent-A", evidence=evidence,
        active_pr=active_pr, head_sha=head_sha)
    return {"body": nvr.render_result(result)}


class FreshRecoveryTransitionTest(unittest.TestCase):
    """#2649: pre-delivery failed-mechanical -> same-round fresh restart."""

    def _blocked_body(self, *, dispatch="4" * 32, mode=None, state="blocked"):
        control = wc.WorkControlV2(
            revision=1, work_goal_id="WG-2545", issue=2545,
            package_id="PKG-2545", state=state, dispatch_id=dispatch,
            round=1, max_rounds=1, mode=mode or wc.MODE_RESUME,
            priority="P1", queue_order=71, executor_profile="HR-DEV-01",
            route="docs.formal", dependencies={"issues": [], "prs": []},
            base_policy="remote-main-at-claim", owner_gate="approved",
            planned_exit="waiting-review", correction=None)
        return "body head\n" + wc.render_work_control(control)

    def _expected(self, body):
        return owner.expected_authority(2545, body)

    def _prepare(self, body):
        return owner.prepare_fresh_recovery(body, self._expected(body))

    def _assert_restarted(self, prepared, old_dispatch):
        c = prepared.new_control
        self.assertEqual(wc.STATE_READY, c.state)
        self.assertEqual(2, c.revision)
        self.assertEqual(1, c.round, "same semantic round")
        self.assertEqual(wc.MODE_FRESH, c.mode)
        self.assertNotEqual(old_dispatch, c.dispatch_id)
        self.assertEqual(32, len(c.dispatch_id))
        self.assertIsNone(c.correction)
        self.assertEqual("WG-2545", c.work_goal_id)
        self.assertEqual("PKG-2545", c.package_id)
        self.assertEqual(2545, c.issue)
        self.assertEqual("HR-DEV-01", c.executor_profile)
        self.assertEqual("docs.formal", c.route)
        self.assertEqual({"issues": [], "prs": []}, c.dependencies)
        self.assertEqual("remote-main-at-claim", c.base_policy)
        self.assertEqual("approved", c.owner_gate)
        self.assertEqual("waiting-review", c.planned_exit)
        self.assertEqual(1, c.max_rounds)
        parsed, code, diag = wc.parse_work_control(prepared.new_body)
        self.assertEqual(wc.WC2_OK, code, diag)
        self.assertEqual(prepared.new_control.as_dict(), parsed.as_dict())

    def test_blocked_ready_restarts_same_round_fresh(self):
        import native_v2_result as nvr

        old_dispatch = "4" * 32
        prepared = self._prepare(self._blocked_body(dispatch=old_dispatch))
        self._assert_restarted(prepared, old_dispatch)
        old_result = _failed_mechanical_comment(dispatch=old_dispatch)
        readable, results = nvr.parse_results([old_result])
        self.assertTrue(readable)
        bound, conflict = nvr.current_dispatch_result(
            results, prepared.new_control.dispatch_id)
        self.assertIsNone(bound, "old Result never binds the new dispatch")
        self.assertIsNone(conflict)

    def test_fresh_source_state_also_recovers(self):
        prepared = self._prepare(
            self._blocked_body(dispatch="4" * 32, mode=wc.MODE_FRESH))
        self._assert_restarted(prepared, "4" * 32)

    def test_rejects_non_decision_state(self):
        with self.assertRaisesRegex(owner.OwnerTransitionError,
                                    "blocked\\|needs-decision"):
            self._prepare(self._blocked_body(state=wc.STATE_READY))

    def test_recovered_generation_resolves_x_fresh(self):
        old = wc.parse_work_control(self._blocked_body())[0]
        prepared = self._prepare(self._blocked_body())
        admission = wc.StructuralAdmissionResult(True, wc.WC2_OK, "")
        new_inp = wc.ResolverInput(
            control=prepared.new_control, control_code=wc.WC2_OK,
            control_diagnosis="", admission=admission,
            executor_profile="HR-DEV-01",
            dependencies_met=True, canonical_branch_exists=False)
        decision = wc.resolve(new_inp)
        self.assertEqual("EXECUTE", decision.kind)
        self.assertEqual("X-FRESH", decision.code)
        # the pre-delivery resume generation could never resolve (frozen
        # invariant) — exactly the gap this transition exists to close.
        stale_inp = wc.ResolverInput(
            control=wc.WorkControlV2(**{**old.as_dict(), "state": "ready"}),
            control_code=wc.WC2_OK, control_diagnosis="", admission=admission,
            executor_profile="HR-DEV-01", dependencies_met=True,
            canonical_branch_exists=False)
        stale = wc.resolve(stale_inp)
        self.assertEqual("BLOCK", stale.kind)
        self.assertEqual("B-BRANCH-MISSING", stale.code)


class FreshRecoveryFactsProofTest(unittest.TestCase):
    """Adapter-level fail-closed proof for ``fresh-recovery`` (#2649)."""

    def _env(self, *, comments=None, open_prs=(True, []), branch=(True, False),
             target_state="open", target_error=False, patch_no_effect=False):
        cli = ["--issue", "2545", "--action", "fresh-recovery"]
        ns = adapter.build_parser().parse_args(cli)
        calls = {"patch": 0, "read_issue": 0}
        store = {"body": issue_body() + "\n"
                 + FreshRecoveryTransitionTest()._blocked_body()}

        def fake_comments(i):
            return comments if comments is not None else []

        def fake_read_issue(i, g):
            calls["read_issue"] += 1
            if target_error and i == 2545:
                raise nv_mod.NativeV2Error(f"gh failed: read issue #{i}")
            state = target_state if i == 2545 else "closed"
            return {"number": i, "state": state, "body": store["body"]}

        def fake_patch(i, b, *, expected_basis=None, transport=None):
            calls["patch"] += 1
            if not patch_no_effect:
                store["body"] = b
            return {"number": i, "body": b}

        stack = contextlib.ExitStack()
        stack.enter_context(mock.patch.object(adapter, "read_issue",
                                              fake_read_issue))
        stack.enter_context(mock.patch.object(adapter, "read_issue_comments",
                                              fake_comments))
        stack.enter_context(mock.patch.object(adapter, "_gh_json",
                                              lambda c, x: {}))
        stack.enter_context(mock.patch.object(nv_mod, "fetch_open_prs",
                                              lambda i, g: open_prs))
        stack.enter_context(mock.patch.object(nv_mod, "branch_status",
                                              lambda c, g: branch))
        stack.enter_context(mock.patch.object(adapter, "patch_issue_body",
                                              fake_patch))
        return stack, ns, calls

    def _prepare(self, **kw):
        stack, ns, calls = self._env(**kw)
        with stack:
            prepared = adapter.prepare_action(
                ns, issue_body() + "\n"
                + FreshRecoveryTransitionTest()._blocked_body(),
                {"issue": 2545, "parent_issue": 2557})
        return prepared, calls

    def _prepare_blocked(self, **kw):
        stack, ns, calls = self._env(**kw)
        with stack:
            with self.assertRaises(adapter.OwnerAdapterError) as caught:
                adapter.prepare_action(
                    ns, issue_body() + "\n"
                    + FreshRecoveryTransitionTest()._blocked_body(),
                    {"issue": 2545, "parent_issue": 2557})
        return str(caught.exception), calls

    # ---- happy paths ----------------------------------------------------- #
    def test_happy_path_prepares_without_mutation(self):
        comments = [_failed_mechanical_comment()]
        prepared, calls = self._prepare(comments=comments)
        self.assertEqual(2, prepared.new_control.revision)
        self.assertEqual(wc.MODE_FRESH, prepared.new_control.mode)
        self.assertEqual(1, prepared.new_control.round)
        self.assertNotEqual("4" * 32, prepared.new_control.dispatch_id)
        self.assertEqual(0, calls["patch"],
                         "prepare_action alone must never PATCH")

    def test_run_happy_path_uses_fresh_readback(self):
        comments = [_failed_mechanical_comment()]
        stack, ns, calls = self._env(comments=comments)
        with stack:
            report = adapter.run(ns)
        self.assertTrue(report["ok"])
        self.assertEqual(2, report["revision"])
        self.assertNotEqual("4" * 32, report["dispatch_id"])
        self.assertEqual(1, calls["patch"])
        self.assertGreaterEqual(
            calls["read_issue"], 3,
            "initial read + CAS re-proof + post-PATCH fresh GET required")

    def test_run_patch_response_cannot_substitute_fresh_readback(self):
        comments = [_failed_mechanical_comment()]
        stack, ns, calls = self._env(comments=comments, patch_no_effect=True)
        with stack:
            with self.assertRaisesRegex(adapter.OwnerAdapterError,
                                        "verification FAILED"):
                adapter.run(ns)
        self.assertEqual(1, calls["patch"])

    # ---- hard BLOCKs (each with 0 mutation) ------------------------------- #
    def test_existing_branch_blocks(self):
        comments = [_failed_mechanical_comment()]
        message, calls = self._prepare_blocked(comments=comments,
                                               branch=(True, True))
        self.assertIn("already exists", message)
        self.assertEqual(0, calls["patch"])

    def test_unreadable_branch_facts_fail_closed(self):
        comments = [_failed_mechanical_comment()]
        message, calls = self._prepare_blocked(comments=comments,
                                               branch=(False, False))
        self.assertIn("branch facts unreadable", message)
        self.assertEqual(0, calls["patch"])

    def test_claimed_true_blocks(self):
        comments = [_failed_mechanical_comment(claimed=True, raw=True)]
        message, calls = self._prepare_blocked(comments=comments)
        self.assertIn("claimed=false", message)
        self.assertEqual(0, calls["patch"])

    def test_delivery_identity_blocks(self):
        comments = [_failed_mechanical_comment(active_pr=2645,
                                               head_sha="a" * 40, raw=True)]
        message, calls = self._prepare_blocked(comments=comments)
        self.assertIn("delivery identity", message)
        self.assertEqual(0, calls["patch"])

    def test_docs_true_blocks(self):
        comments = [_failed_mechanical_comment(docs=True)]
        message, calls = self._prepare_blocked(comments=comments)
        self.assertIn("docs/pr", message)
        self.assertEqual(0, calls["patch"])

    def test_no_current_result_blocks(self):
        message, calls = self._prepare_blocked(comments=[])
        self.assertIn("no current-dispatch Result", message)
        self.assertEqual(0, calls["patch"])

    def test_other_dispatch_result_blocks(self):
        comments = [_failed_mechanical_comment(dispatch="5" * 32)]
        message, calls = self._prepare_blocked(comments=comments)
        self.assertIn("no current-dispatch Result", message)
        self.assertEqual(0, calls["patch"])

    def test_wrong_status_blocks(self):
        comments = [_failed_mechanical_comment(status="waiting-review",
                                               active_pr=2645,
                                               head_sha="a" * 40)]
        message, calls = self._prepare_blocked(comments=comments)
        self.assertIn("failed-mechanical", message)
        self.assertEqual(0, calls["patch"])

    def test_current_dispatch_claim_blocks(self):
        import check_claim_arbitration as cca

        claim_payload = {
            "schema_version": 2, "claim_id": "c1", "issue": 2545,
            "package_id": "PKG-2545", "dispatch_id": "4" * 32,
            "agent_id": "agent-A",
            "claimed_at": "2026-09-01T00:00:00+00:00",
            "lease_until": "2026-09-02T00:00:00+00:00", "round": 1,
            "start_sha": "b" * 40,
        }
        body = (f"{cca.CLAIM_V2_MARKER}\n```json\n"
                + json.dumps({cca.CLAIM_V2_PAYLOAD_KEY: claim_payload})
                + "\n```")
        comments = [_failed_mechanical_comment(), {"body": body}]
        message, calls = self._prepare_blocked(comments=comments)
        self.assertIn("Claim", message)
        self.assertEqual(0, calls["patch"])

    def _claim_comment(self, *, dispatch="4" * 32,
                       claimed_at=_CLAIM_CLAIMED_AT_PRE_TERMINAL,
                       lease_until="2026-09-02T00:00:00+00:00"):
        import check_claim_arbitration as cca
        claim_payload = {
            "schema_version": 2, "claim_id": "c-r3", "issue": 2545,
            "package_id": "PKG-2545", "dispatch_id": dispatch,
            "agent_id": "agent-A", "claimed_at": claimed_at,
            "lease_until": lease_until, "round": 1,
            "start_sha": "b" * 40,
        }
        body = (f"{cca.CLAIM_V2_MARKER}\n```json\n"
                + json.dumps({cca.CLAIM_V2_PAYLOAD_KEY: claim_payload})
                + "\n```")
        return {"body": body}

    def test_transport_class_claimed_claim_zero_carrier_recovers(self):
        """R6 case 5 / AER-08 R3: transport/readability-only failed-mechanical
        Result with claimed=true plus a current-dispatch Claim and zero delivery
        carrier -> same-round fresh recovery PASS (Claim isolated to old dispatch)."""
        result = _failed_mechanical_comment(
            claimed=True, machine_code="B-PR-UNREADABLE", raw=True)
        comments = [result, self._claim_comment()]
        prepared, calls = self._prepare(comments=comments)
        self.assertEqual(wc.STATE_READY, prepared.new_control.state)
        self.assertEqual(2, prepared.new_control.revision)
        self.assertEqual(wc.MODE_FRESH, prepared.new_control.mode)
        self.assertEqual(1, prepared.new_control.round)
        self.assertNotEqual("4" * 32, prepared.new_control.dispatch_id)
        self.assertEqual(0, calls["patch"],
                         "prepare_action alone must never PATCH")

    def test_transport_class_late_claim_does_not_block(self):
        """R6 case 4 / AER-08 R2 / #2669 C4: terminal transport Result first,
        later same-dispatch Claim is stale/late-invalid and must not block
        recovery.  Uses the REAL #2665 production instants (comparable UTC)."""
        import native_v2_result as nvr

        result = _failed_mechanical_comment(
            claimed=False, machine_code="B-BRANCH-UNREADABLE", raw=True,
            published_at=_RESULT_PUBLISHED_AT_2665)
        claim = self._claim_comment(claimed_at=_CLAIM_CLAIMED_AT_2665,
                                    lease_until="2026-09-06T23:58:50+00:00")
        # the frozen invariant is now PROVEN, not asserted by a placeholder
        ordering, _reason = nvr.classify_claim_result_ordering(
            {"claimed_at": _CLAIM_CLAIMED_AT_2665},
            {"published_at": _RESULT_PUBLISHED_AT_2665})
        self.assertEqual(nvr.CLAIM_LATE_STALE, ordering)
        comments = [result, claim]
        prepared, calls = self._prepare(comments=comments)
        self.assertEqual(wc.MODE_FRESH, prepared.new_control.mode)
        self.assertEqual(0, calls["patch"])

    def test_transport_class_claim_with_branch_blocks(self):
        """R6 case 6: transport Result + Claim but a delivery branch exists
        -> special recovery must BLOCK (R4 hard stop after delivery begins)."""
        result = _failed_mechanical_comment(
            claimed=True, machine_code="B-PR-UNREADABLE", raw=True)
        comments = [result, self._claim_comment()]
        message, calls = self._prepare_blocked(comments=comments,
                                               branch=(True, True))
        self.assertIn("already exists", message)
        self.assertEqual(0, calls["patch"])

    def test_transport_class_claim_with_open_pr_blocks(self):
        """R6 case 7: transport Result + Claim but an open delivery PR exists
        -> special recovery BLOCK."""
        result = _failed_mechanical_comment(
            claimed=True, machine_code="B-PR-UNREADABLE", raw=True)
        comments = [result, self._claim_comment()]
        message, calls = self._prepare_blocked(
            comments=comments, open_prs=(True, [{"number": 2645}]))
        self.assertIn("open delivery PR", message)
        self.assertEqual(0, calls["patch"])

    def test_non_transport_claimed_true_still_blocks(self):
        """R6 case 9: semantic/authority failure (non-transport machine code)
        with claimed=true must still BLOCK — never transport-masked."""
        result = _failed_mechanical_comment(claimed=True, raw=True)  # B-BRANCH-MISSING
        comments = [result, self._claim_comment()]
        message, calls = self._prepare_blocked(comments=comments)
        self.assertIn("claimed=false", message)
        self.assertEqual(0, calls["patch"])

    def test_transport_class_docs_evidence_blocks(self):
        """R6 case 8: even a transport-class Result must BLOCK once delivery
        evidence (docs/head/active_pr) is present — R4 never weakened."""
        result = _failed_mechanical_comment(
            claimed=True, machine_code="B-PR-UNREADABLE", raw=True, docs=True)
        comments = [result, self._claim_comment()]
        message, calls = self._prepare_blocked(comments=comments)
        self.assertIn("docs/pr", message)
        self.assertEqual(0, calls["patch"])

    def test_wrong_dispatch_binding_blocks(self):
        """R6 case 10: semantic binding mismatch (dispatch differs from the
        recovery target) must BLOCK and must never trigger a recovery write."""
        result = _failed_mechanical_comment(
            dispatch="9" * 32, claimed=True,
            machine_code="B-PR-UNREADABLE", raw=True)
        comments = [result, self._claim_comment(dispatch="9" * 32)]
        message, calls = self._prepare_blocked(comments=comments)
        self.assertIn("fresh-recovery BLOCK", message)
        self.assertEqual(0, calls["patch"])

    def test_unreadable_result_facts_fail_closed(self):
        import self_discovery_core as sdc

        comments = [_failed_mechanical_comment(),
                    {"body": sdc.RESULT_V2_MARKER + " broken"}]
        message, calls = self._prepare_blocked(comments=comments)
        self.assertIn("Result facts unreadable", message)
        self.assertEqual(0, calls["patch"])

    def test_unreadable_claim_facts_fail_closed(self):
        import check_claim_arbitration as cca

        comments = [_failed_mechanical_comment(),
                    {"body": cca.CLAIM_V2_MARKER + " broken"}]
        message, calls = self._prepare_blocked(comments=comments)
        self.assertIn("Claim facts unreadable", message)
        self.assertEqual(0, calls["patch"])

    def test_open_delivery_pr_blocks(self):
        comments = [_failed_mechanical_comment()]
        message, calls = self._prepare_blocked(
            comments=comments, open_prs=(True, [{"number": 2645}]))
        self.assertIn("open delivery PR", message)
        self.assertEqual(0, calls["patch"])

    def test_unreadable_open_pr_facts_fail_closed(self):
        comments = [_failed_mechanical_comment()]
        message, calls = self._prepare_blocked(comments=comments,
                                               open_prs=(False, []))
        self.assertIn("open PR facts unreadable", message)
        self.assertEqual(0, calls["patch"])

    def test_closed_target_issue_blocks(self):
        comments = [_failed_mechanical_comment()]
        message, calls = self._prepare_blocked(comments=comments,
                                               target_state="closed")
        self.assertIn("not open", message)
        self.assertEqual(0, calls["patch"], "closed target => no mutation")
        self.assertEqual(1, calls["read_issue"],
                         "target liveness must be a fresh GitHub read")

    def test_unreadable_target_issue_fails_closed(self):
        comments = [_failed_mechanical_comment()]
        message, calls = self._prepare_blocked(comments=comments,
                                               target_error=True)
        self.assertIn("unreadable", message)
        self.assertEqual(0, calls["patch"])

    # ---- #2669 C3: ordering proof inside Owner fresh recovery ------------- #
    def test_pre_terminal_claim_keeps_recovery_eligible(self):
        """C3/C4: a Claim strictly BEFORE the terminal Result is valid
        old-dispatch history and stays eligible (never reclassified stale)."""
        import native_v2_result as nvr

        result = _failed_mechanical_comment(
            claimed=True, machine_code="B-PR-UNREADABLE", raw=True,
            published_at=_RAW_RESULT_PUBLISHED_AT)
        claim = self._claim_comment()
        ordering, _reason = nvr.classify_claim_result_ordering(
            {"claimed_at": _CLAIM_CLAIMED_AT_PRE_TERMINAL},
            {"published_at": _RAW_RESULT_PUBLISHED_AT})
        self.assertEqual(nvr.CLAIM_PRE_TERMINAL, ordering)
        prepared, calls = self._prepare(comments=[result, claim])
        self.assertEqual(wc.STATE_READY, prepared.new_control.state)
        self.assertEqual(0, calls["patch"])

    def test_ambiguous_ordering_blocks_recovery(self):
        """C3: a transport-class Result alone never bypasses ordering proof —
        an unparsable Result instant is fail-closed."""
        result = _failed_mechanical_comment(
            claimed=True, machine_code="B-PR-UNREADABLE", raw=True,
            published_at="t")
        comments = [result, self._claim_comment()]
        message, calls = self._prepare_blocked(comments=comments)
        self.assertIn("ambiguous", message)
        self.assertEqual(0, calls["patch"])

    def test_equal_timestamps_block_recovery(self):
        """C3: exactly equal Claim/Result instants are ambiguous => BLOCK."""
        result = _failed_mechanical_comment(
            claimed=True, machine_code="B-PR-UNREADABLE", raw=True,
            published_at=_CLAIM_CLAIMED_AT_PRE_TERMINAL)
        comments = [result, self._claim_comment()]
        message, calls = self._prepare_blocked(comments=comments)
        self.assertIn("ambiguous", message)
        self.assertEqual(0, calls["patch"])

    def test_late_stale_claim_with_carrier_still_blocks(self):
        """C3/C4: late-stale eligibility never weakens the carrier hard stop."""
        result = _failed_mechanical_comment(
            claimed=False, machine_code="B-BRANCH-UNREADABLE", raw=True,
            published_at=_RESULT_PUBLISHED_AT_2665)
        claim = self._claim_comment(claimed_at=_CLAIM_CLAIMED_AT_2665,
                                    lease_until="2026-09-06T23:58:50+00:00")
        message, calls = self._prepare_blocked(comments=[result, claim],
                                               branch=(True, True))
        self.assertIn("already exists", message)
        self.assertEqual(0, calls["patch"])


class ClaimResultOrderingTest(unittest.TestCase):
    """#2669 C1/C4: ONE canonical Claim/Result ordering classification."""

    def _classify(self, claimed_at, published_at):
        import native_v2_result as nvr
        return nvr.classify_claim_result_ordering(
            {"claimed_at": claimed_at}, {"published_at": published_at})[0]

    def test_pre_terminal_claim_before_result(self):
        import native_v2_result as nvr

        self.assertEqual(nvr.CLAIM_PRE_TERMINAL,
                         self._classify("2026-09-01T00:00:00+00:00",
                                        "2026-09-01T00:00:05+00:00"))

    def test_late_stale_real_production_shape_2665(self):
        """Exact #2665 production instants => late/stale."""
        import native_v2_result as nvr

        self.assertEqual(
            nvr.CLAIM_LATE_STALE,
            self._classify(_CLAIM_CLAIMED_AT_2665, _RESULT_PUBLISHED_AT_2665))

    def test_equal_timestamps_are_ambiguous(self):
        import native_v2_result as nvr

        self.assertEqual(nvr.CLAIM_ORDERING_AMBIGUOUS,
                         self._classify("2026-09-01T00:00:00+00:00",
                                        "2026-09-01T00:00:00+00:00"))

    def test_missing_timestamps_are_ambiguous(self):
        import native_v2_result as nvr

        self.assertEqual(nvr.CLAIM_ORDERING_AMBIGUOUS,
                         self._classify(None, "2026-09-01T00:00:05+00:00"))
        self.assertEqual(nvr.CLAIM_ORDERING_AMBIGUOUS,
                         self._classify("2026-09-01T00:00:00+00:00", None))

    def test_unparsable_timestamps_are_ambiguous(self):
        import native_v2_result as nvr

        self.assertEqual(nvr.CLAIM_ORDERING_AMBIGUOUS,
                         self._classify("t", "2026-09-01T00:00:05+00:00"))
        self.assertEqual(nvr.CLAIM_ORDERING_AMBIGUOUS,
                         self._classify("2026-09-01T00:00:00+00:00", ""))

    def test_timezone_naive_timestamps_are_ambiguous(self):
        import native_v2_result as nvr

        self.assertEqual(nvr.CLAIM_ORDERING_AMBIGUOUS,
                         self._classify("2026-09-01T00:00:00",
                                        "2026-09-01T00:00:05+00:00"))

    def test_mixed_offsets_and_z_suffix_compare_chronologically(self):
        """A 'Z' suffix and a non-UTC offset must compare as true UTC order."""
        import native_v2_result as nvr

        self.assertEqual(nvr.CLAIM_LATE_STALE,
                         self._classify("2026-09-06T07:58:50.933426+08:00",
                                        "2026-09-05T23:58:45.844896Z"))
        self.assertEqual(nvr.CLAIM_PRE_TERMINAL,
                         self._classify("2026-09-05T23:58:45.844896Z",
                                        "2026-09-06T07:58:50.933426+08:00"))


class F28ProductionCompletionProofTest(unittest.TestCase):
    """F28 (#2812) §38-§43: the REAL production completion proof executes.

    Every canonical seam ``native_v2_owner._require_completion_facts`` reads is
    injected with explicit facts, so this class proves the production path
    (not only the pure selector).
    """

    HEAD = "a" * 40
    MERGE = "b" * 40
    MAIN = "c" * 40
    DEVELOP = "d" * 40
    PR = 2907
    ISSUE = 2812
    DEVELOP_REF = [{"ref": "refs/heads/develop", "object": {"sha": "d" * 40}}]

    def _tag(self, *, name="ads-v4.0", target=None, object_type="tag",
             ref=None):
        return adapter.TagIdentity(
            name=name, ref=ref or f"refs/tags/{name}", object_sha="e" * 40,
            object_type=object_type, target_commit=target or self.MERGE)

    def _run(self, *, body, develop_refs=None, proven=True, decision=None,
             evaluation=None, pr_detail=None, tag="ok"):
        import acceptance_decision as acc
        import native_v2_result as nvr
        import task_evaluation as tev
        from types import SimpleNamespace

        control = SimpleNamespace(dispatch_id="f" * 32)
        result = {"status": wc.RESULT_WAITING_REVIEW, "active_pr": self.PR,
                  "head_sha": self.HEAD, "result_id": "r1"}

        def fake_tag(name, gh_json, patterns=None):
            if not name:
                raise adapter.CompletionTruthError(
                    "release tag fact missing (fail closed)")
            if not adapter.validate_release_tag_name(name, patterns or ()):
                raise adapter.CompletionTruthError(
                    f"illegal release tag name {name!r}")
            if tag == "wrong_target":
                return self._tag(target="9" * 40)
            if tag == "lightweight":
                return self._tag(object_type="commit")
            if tag == "raise":
                raise adapter.CompletionTruthError("tag readback failed")
            return self._tag()

        patches = [
            mock.patch.object(wc, "parse_work_control",
                              lambda text: (control, wc.WC2_OK, "")),
            mock.patch.object(adapter, "read_issue_comments",
                              lambda issue: []),
            mock.patch.object(nvr, "parse_results",
                              lambda comments: (True, [result])),
            mock.patch.object(nvr, "current_dispatch_result",
                              lambda results, dispatch: (result, None)),
            mock.patch.object(acc, "parse_decisions",
                              lambda comments: (True, [])),
            mock.patch.object(acc, "decision_for",
                              lambda r, d: (decision if decision is not None
                                            else {"verdict": "PASS"})),
            mock.patch.object(nv_mod, "read_pr",
                              lambda pr, gh_json=None: (
                                  pr_detail if pr_detail is not None else
                                  {"merged": True,
                                   "merge_commit_sha": self.MERGE,
                                   "head": {"sha": self.HEAD}})),
            mock.patch.object(adapter, "read_truth_ref_sha",
                              lambda gh_json, branch: self.MAIN),
            mock.patch.object(adapter, "read_develop_refs",
                              lambda gh_json, branch=None: (
                                  list(develop_refs) if develop_refs is not None
                                  else [])),
            mock.patch.object(nv_mod, "ancestry_status",
                              lambda start, head, gh_json: (True, proven)),
            mock.patch.object(tev, "parse_evaluations",
                              lambda comments: (True, [])),
            mock.patch.object(tev, "exact_evaluation",
                              lambda issue, evaluations: (
                                  evaluation if evaluation is not None else
                                  {"outcome": "PASS", "result_id": "r1",
                                   "merge_sha": self.MERGE})),
            mock.patch.object(adapter, "read_tag_identity", fake_tag),
        ]
        with contextlib.ExitStack() as stack:
            for patch in patches:
                stack.enter_context(patch)
            return adapter._require_completion_facts(self.ISSUE, body,
                                                     pr=self.PR)

    def _body(self, *extra):
        return "\n".join([issue_body(), *extra])

    # --- 39: pre-activation main proof ------------------------------------ #
    def test_pre_activation_path_switches_only_the_mode(self):
        facts = self._run(body=self._body())
        self.assertEqual("PRE_ACTIVATION_MAIN", facts["mode"])
        self.assertEqual(adapter.PRE_ACTIVATION_STAGE, facts["stage"])

    def test_pre_activation_without_main_proof_fails_closed(self):
        with self.assertRaises(adapter.OwnerAdapterError):
            self._run(body=self._body(), proven=False)

    # --- 40: development --------------------------------------------------- #
    def test_development_production_path(self):
        facts = self._run(body=self._body("Completion Level: development"),
                          develop_refs=self.DEVELOP_REF, proven=True)
        self.assertEqual("DEVELOPMENT_COMPLETE", facts["mode"])

    def test_development_without_develop_inclusion_fails_closed(self):
        with self.assertRaises(adapter.OwnerAdapterError):
            self._run(body=self._body("Completion Level: development"),
                      develop_refs=self.DEVELOP_REF, proven=False)

    # --- 41: release-accepted --------------------------------------------- #
    def test_release_accepted_production_path(self):
        facts = self._run(body=self._body("Completion Level: release-accepted"),
                          develop_refs=self.DEVELOP_REF, proven=True)
        self.assertEqual("RELEASE_ACCEPTED", facts["mode"])

    def test_release_accepted_without_main_inclusion_fails_closed(self):
        with self.assertRaises(adapter.OwnerAdapterError):
            self._run(body=self._body("Completion Level: release-accepted"),
                      develop_refs=self.DEVELOP_REF, proven=False)

    # --- 42: released ------------------------------------------------------ #
    def test_released_production_path(self):
        facts = self._run(
            body=self._body("Completion Level: released",
                            "Release Tag: ads-v4.0"),
            develop_refs=self.DEVELOP_REF, proven=True, tag="ok")
        self.assertEqual("RELEASED", facts["mode"])

    # --- 43: production negatives ----------------------------------------- #
    def test_production_negatives_fail_closed(self):
        cases = {
            "missing-level": dict(body=self._body(),
                                  develop_refs=self.DEVELOP_REF),
            "unknown-level": dict(body=self._body("Completion Level: shipped"),
                                  develop_refs=self.DEVELOP_REF),
            "released-missing-tag-fact": dict(
                body=self._body("Completion Level: released"),
                develop_refs=self.DEVELOP_REF),
            "released-malformed-tag-name": dict(
                body=self._body("Completion Level: released",
                                "Release Tag: ads-v4"),
                develop_refs=self.DEVELOP_REF),
            "released-lightweight": dict(
                body=self._body("Completion Level: released",
                                "Release Tag: ads-v4.0"),
                develop_refs=self.DEVELOP_REF, tag="lightweight"),
            "released-wrong-target": dict(
                body=self._body("Completion Level: released",
                                "Release Tag: ads-v4.0"),
                develop_refs=self.DEVELOP_REF, tag="wrong_target"),
            "released-without-main-inclusion": dict(
                body=self._body("Completion Level: released",
                                "Release Tag: ads-v4.0"),
                develop_refs=self.DEVELOP_REF, proven=False),
            "pr-head-drift": dict(
                body=self._body(),
                pr_detail={"merged": True, "merge_commit_sha": self.MERGE,
                           "head": {"sha": "9" * 40}}),
            "acceptance-not-pass": dict(body=self._body(),
                                        decision={"verdict": "FAIL"}),
            "evaluation-wrong-merge": dict(
                body=self._body(),
                evaluation={"outcome": "PASS", "result_id": "r1",
                            "merge_sha": "9" * 40}),
            "evaluation-wrong-outcome": dict(
                body=self._body(),
                evaluation={"outcome": "FAIL", "result_id": "r1",
                            "merge_sha": self.MERGE}),
        }
        for label, over in cases.items():
            with self.subTest(case=label):
                with self.assertRaises(adapter.OwnerAdapterError):
                    self._run(**over)

    def test_completion_policy_comes_from_the_registry(self):
        policy = adapter.load_completion_policy()
        self.assertTrue(policy.development_truth_branch)
        self.assertTrue(policy.release_truth_branch)
        self.assertNotEqual(policy.development_truth_branch,
                            policy.release_truth_branch)
        self.assertTrue(policy.tag_patterns)
        # an injected registry value drives the helpers (no hardcode)
        self.assertEqual(adapter.PRE_ACTIVATION_STAGE,
                         adapter.resolve_completion_stage([], branch="trunk"))
        self.assertEqual(adapter.POST_ACTIVATION_STAGE,
                         adapter.resolve_completion_stage(
                             [{"ref": "refs/heads/trunk",
                               "object": {"sha": self.DEVELOP}}],
                             branch="trunk"))
        self.assertFalse(adapter.validate_release_tag_name(
            "ads-v4.0-extra", policy.tag_patterns))
        self.assertTrue(adapter.validate_release_tag_name(
            "ads-v4.0", policy.tag_patterns))


if __name__ == "__main__":
    unittest.main()
