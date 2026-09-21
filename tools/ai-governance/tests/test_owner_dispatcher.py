"""Focused regressions for the Owner-side ADS dispatcher (#2770)."""
from __future__ import annotations

import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import owner_dispatcher as od  # noqa: E402
from agent_governance import work_control_v2 as wc  # noqa: E402


HEAD_A = "a" * 40
HEAD_B = "b" * 40
ACCEPTED = "c" * 40
DISPATCH_A = "d" * 32
DISPATCH_B = "e" * 32
WRITER_ID = "writer-1"
WORKSPACE_ID = "workspace-1"
LEASE_ID = "f" * 32


def facts(**over):
    base = dict(
        issue=100,
        work_goal_id="WG-100",
        package_id="PKG-100",
        state=wc.STATE_READY,
        priority="P1",
        queue_order=20,
        owner_gate="approved",
        dispatch_id=DISPATCH_A,
        round=1,
        dependencies_satisfied=True,
        pending_review=False,
        source_conflict=False,
        writer_available=True,
        writer_id=WRITER_ID,
        workspace_id=WORKSPACE_ID,
        lease_id=LEASE_ID,
        carrier=od.CarrierFacts(
            pr=200,
            branch="governance/100-WG-100",
            head_sha=HEAD_A,
        ),
    )
    base.update(over)
    return od.DispatchFacts(**base)


class OwnerDispatcherProjectionTest(unittest.TestCase):
    def test_ready_task_is_dispatchable(self):
        projected = od.classify(facts())
        self.assertTrue(projected.ready)
        self.assertEqual(od.READY_DISPATCH, projected.status)

    def test_failed_project_admission_is_not_admissible(self):
        projected = od.classify(
            facts(admission_ok=False, admission_reason="Project item missing")
        )
        self.assertEqual(od.NOT_ADMISSIBLE, projected.status)
        self.assertIn("Project item missing", projected.reason)

    def test_non_executable_owner_gate_is_not_admissible(self):
        projected = od.classify(facts(owner_gate="pending"))
        self.assertEqual(od.NOT_ADMISSIBLE, projected.status)
        self.assertIn("owner_gate", projected.reason)

    def test_all_canonical_executable_owner_gates_are_accepted(self):
        for gate in wc.EXECUTABLE_GATES:
            with self.subTest(gate=gate):
                projected = od.classify(facts(owner_gate=gate))
                self.assertEqual(od.READY_DISPATCH, projected.status)

    def test_invalid_generation_fails_closed(self):
        with self.assertRaises(od.OwnerDispatchError):
            od.classify(facts(dispatch_id="bad"))
        with self.assertRaises(od.OwnerDispatchError):
            od.classify(facts(round=0))

    def test_ready_without_writer_is_waiting_writer_not_zero_task(self):
        projected = od.classify(facts(writer_available=False))
        self.assertEqual(od.WAITING_WRITER, projected.status)
        self.assertIn("writer", projected.reason.lower())

    def test_writer_without_unique_assignment_is_waiting_writer(self):
        projected = od.classify(
            facts(writer_id="", workspace_id="", lease_id="")
        )
        self.assertEqual(od.WAITING_WRITER, projected.status)
        self.assertIn("lease", projected.reason.lower())

    def test_malformed_assignment_fails_closed(self):
        with self.assertRaises(od.OwnerDispatchError):
            od.classify(facts(lease_id="not-a-lease"))

    def test_dependencies_block_before_writer(self):
        projected = od.classify(
            facts(dependencies_satisfied=False, writer_available=False)
        )
        self.assertEqual(od.WAITING_DEPENDENCY, projected.status)

    def test_source_conflict_is_explicit_waiting_state(self):
        projected = od.classify(facts(source_conflict=True))
        self.assertEqual(od.WAITING_CONFLICT, projected.status)
        self.assertIn("overlap", projected.reason)

    def test_pending_review_is_not_redispatched(self):
        projected = od.classify(facts(pending_review=True))
        self.assertEqual(od.WAITING_REVIEW, projected.status)

    def test_missing_carrier_is_explicit_waiting_state(self):
        projected = od.classify(facts(carrier=None))
        self.assertEqual(od.WAITING_CARRIER, projected.status)

    def test_non_ready_work_control_is_not_admissible(self):
        projected = od.classify(facts(state=wc.STATE_BLOCKED))
        self.assertEqual(od.NOT_ADMISSIBLE, projected.status)

    def test_select_one_is_deterministic_priority_then_queue_then_issue(self):
        p2 = facts(issue=102, priority="P2", queue_order=1)
        p0_late = facts(issue=103, priority="P0", queue_order=50)
        p0_early = facts(issue=101, priority="P0", queue_order=10)
        chosen, projected = od.select_one([p2, p0_late, p0_early])
        self.assertIsNotNone(chosen)
        self.assertEqual(101, chosen.issue)
        self.assertEqual(3, len(projected))

    def test_select_one_skips_non_ready_projection(self):
        chosen, projected = od.select_one([
            facts(issue=1, priority="P0", writer_available=False),
            facts(issue=2, priority="P1", writer_available=True),
        ])
        self.assertIsNotNone(chosen)
        self.assertEqual(2, chosen.issue)
        statuses = {item.issue: item.status for item in projected}
        self.assertEqual(od.WAITING_WRITER, statuses[1])

    def test_select_many_is_deterministic_and_slot_bounded(self):
        chosen, projected = od.select_many([
            facts(issue=102, priority="P1", queue_order=1,
                  writer_id="writer-2", workspace_id="workspace-2",
                  lease_id="2" * 32,
                  carrier=od.CarrierFacts(pr=102, branch="governance/102-WG-102",
                                          head_sha=HEAD_A)),
            facts(issue=101, priority="P0", queue_order=99,
                  carrier=od.CarrierFacts(pr=101, branch="governance/101-WG-101",
                                          head_sha=HEAD_A)),
            facts(issue=103, priority="P2", queue_order=1,
                  writer_id="writer-3", workspace_id="workspace-3",
                  lease_id="3" * 32,
                  carrier=od.CarrierFacts(pr=103, branch="governance/103-WG-103",
                                          head_sha=HEAD_B)),
        ], writer_slots=2)
        self.assertEqual([101, 102], [item.issue for item in chosen])
        self.assertEqual(3, len(projected))

    def test_select_many_rejects_duplicate_assignment(self):
        with self.assertRaises(od.OwnerDispatchError):
            od.select_many([facts(), facts(issue=101)], writer_slots=2)

    def test_select_many_rejects_duplicate_carrier_across_distinct_slots(self):
        # #2770 packet-003: distinct executor tuples are still unsafe when two
        # READY projections point at the same canonical carrier; the strict
        # duplicate-carrier fail-closed invariant must survive the fixture fix.
        with self.assertRaises(od.OwnerDispatchError):
            od.select_many([
                facts(issue=201, priority="P0", queue_order=1,
                      writer_id="writer-2", workspace_id="workspace-2",
                      lease_id="2" * 32,
                      carrier=od.CarrierFacts(
                          pr=500, branch="governance/500-WG-500",
                          head_sha=HEAD_A)),
                facts(issue=202, priority="P1", queue_order=2,
                      writer_id="writer-3", workspace_id="workspace-3",
                      lease_id="3" * 32,
                      carrier=od.CarrierFacts(
                          pr=500, branch="governance/500-WG-500",
                          head_sha=HEAD_B)),
            ], writer_slots=2)

    def test_select_many_rejects_same_workspace_with_rotated_lease(self):
        # R2 P0 (`5710973977`): a rotated lease_id never creates additional
        # physical writer capacity for one mutable workspace/checkout/HEAD.
        with self.assertRaises(od.OwnerDispatchError):
            od.select_many([
                facts(issue=301, priority="P0", queue_order=1,
                      writer_id="writer-2", workspace_id="workspace-2",
                      lease_id="2" * 32,
                      carrier=od.CarrierFacts(
                          pr=601, branch="governance/601-WG-601",
                          head_sha=HEAD_A)),
                facts(issue=302, priority="P1", queue_order=2,
                      writer_id="writer-3", workspace_id="workspace-2",
                      lease_id="3" * 32,
                      carrier=od.CarrierFacts(
                          pr=602, branch="governance/602-WG-602",
                          head_sha=HEAD_B)),
            ], writer_slots=2)

    def test_select_many_rejects_one_writer_on_two_physical_workspaces(self):
        # The current stable-identity contract does not let one writer identity
        # represent two simultaneous physical writers in one allocation cycle.
        with self.assertRaises(od.OwnerDispatchError):
            od.select_many([
                facts(issue=311, priority="P0", queue_order=1,
                      writer_id="writer-2", workspace_id="workspace-2",
                      lease_id="2" * 32,
                      carrier=od.CarrierFacts(
                          pr=611, branch="governance/611-WG-611",
                          head_sha=HEAD_A)),
                facts(issue=312, priority="P1", queue_order=2,
                      writer_id="writer-2", workspace_id="workspace-3",
                      lease_id="3" * 32,
                      carrier=od.CarrierFacts(
                          pr=612, branch="governance/612-WG-612",
                          head_sha=HEAD_B)),
            ], writer_slots=2)

    def test_select_many_allows_distinct_writer_workspace_capacity(self):
        chosen, _ = od.select_many([
            facts(issue=321, priority="P0", queue_order=1,
                  writer_id="writer-2", workspace_id="workspace-2",
                  lease_id="2" * 32,
                  carrier=od.CarrierFacts(
                      pr=621, branch="governance/621-WG-621",
                      head_sha=HEAD_A)),
            facts(issue=322, priority="P1", queue_order=2,
                  writer_id="writer-3", workspace_id="workspace-3",
                  lease_id="3" * 32,
                  carrier=od.CarrierFacts(
                      pr=622, branch="governance/622-WG-622",
                      head_sha=HEAD_B)),
        ], writer_slots=2)
        self.assertEqual([321, 322], [item.issue for item in chosen])


class OwnerDispatcherAssignmentReadbackTest(unittest.TestCase):
    """#2770 packet-003: executor-specific assignment fresh-read."""

    def policy(self, **over):
        base = dict(repository="skawu/huayan",
                    accepted_control_plane_commit=ACCEPTED,
                    assignment_generation=3)
        base.update(over)
        return od.PacketPolicy(**base)

    def body(self, **facts_over):
        facts_over.setdefault("carrier", od.CarrierFacts(
            pr=200, branch="governance/100-WG-100", head_sha=HEAD_A))
        packet = od.build_packet(od.classify(facts(**facts_over)), self.policy())
        return od.render_packet(packet), packet

    def reader(self, rows):
        calls = []

        def read(command, context):
            calls.append((list(command), context))
            return rows

        return read, calls

    def resolve(self, read, **over):
        return od.resolve_executor_assignment(
            gh_json=read,
            repository=over.pop("repository", "skawu/huayan"),
            writer_id=over.pop("writer_id", WRITER_ID),
            workspace_id=over.pop("workspace_id", WORKSPACE_ID),
            lease_id=over.pop("lease_id", LEASE_ID),
            generation=over.pop("generation", None),
        )

    # --- #2926: NON_SOURCE_VALIDATION canonical Issue carrier ----------------

    def dual_reader(self, *, prs=(), issues=()):
        """Endpoint-aware reader: SOURCE PR rows and NON_SOURCE Issue rows."""
        calls = []

        def read(command, context):
            calls.append((list(command), context))
            endpoint = str(command[1])
            return list(prs) if "/pulls?" in endpoint else list(issues)

        return read, calls

    def non_source_packet(self, *, issue=300, policy=None):
        """One canonical NON_SOURCE_VALIDATION packet bound to an Issue carrier."""
        carrier = od.CarrierFacts(
            pr=issue, branch="", head_sha=HEAD_B,
            carrier_kind=od.CARRIER_KIND_NON_SOURCE, truth_ref="develop")
        over = dict(carrier_kind=od.CARRIER_KIND_NON_SOURCE,
                    truth_ref="develop", truth_head=HEAD_B,
                    allow_commit=False, allow_push=False)
        over.update(policy or {})
        packet = od.build_packet(
            od.classify(facts(issue=issue, carrier=carrier)), self.policy(**over))
        return od.render_packet(packet), packet

    def test_non_source_issue_assignment_resolves_with_exact_truth_binding(self):
        body, _ = self.non_source_packet()
        read, calls = self.dual_reader(issues=[{"number": 300, "body": body}])
        assignment = self.resolve(read)
        self.assertEqual(od.CARRIER_KIND_NON_SOURCE, assignment.carrier_kind)
        self.assertEqual(300, assignment.carrier)
        self.assertIn("issue:300", assignment.source)
        self.assertIs(False, assignment.packet["allow_commit"])
        self.assertIs(False, assignment.packet["allow_push"])
        self.assertEqual("develop", assignment.packet["truth_ref"])
        self.assertEqual(HEAD_B, assignment.packet["truth_head"])
        self.assertNotIn("branch", assignment.packet)
        self.assertEqual(2, len(calls))

    def test_non_source_packet_in_a_pr_body_fails_closed(self):
        # A non-source packet must never ride in a PR body: its canonical carrier
        # is an OPEN Issue body.
        body, _ = self.non_source_packet()
        read, _ = self.dual_reader(prs=[{"number": 300, "body": body}])
        with self.assertRaises(od.AssignmentReadbackError) as ctx:
            self.resolve(read)
        self.assertEqual(od.ASSIGNMENT_MISMATCH, ctx.exception.code)

    def test_pr_and_issue_duplicate_binding_is_ambiguous(self):
        source_body, _ = self.body()
        issue_body, _ = self.non_source_packet(issue=300)
        read, _ = self.dual_reader(
            prs=[{"number": 200, "body": source_body}],
            issues=[{"number": 300, "body": issue_body}])
        with self.assertRaises(od.AssignmentReadbackError) as ctx:
            self.resolve(read)
        self.assertEqual(od.ASSIGNMENT_AMBIGUOUS, ctx.exception.code)

    def test_source_packet_on_an_issue_carrier_is_not_an_assignment(self):
        # A packet without carrier_kind stays SOURCE, so an Issue row can never
        # resolve it (the source path owns PR carriers only).
        source_body, _ = self.body()
        read, _ = self.dual_reader(issues=[{"number": 200, "body": source_body}])
        with self.assertRaises(od.AssignmentReadbackError) as ctx:
            self.resolve(read)
        self.assertEqual(od.ASSIGNMENT_NOT_FOUND, ctx.exception.code)

    def test_issue_without_a_packet_is_not_found(self):
        read, _ = self.dual_reader(issues=[{"number": 301, "body": "no packet"}])
        with self.assertRaises(od.AssignmentReadbackError) as ctx:
            self.resolve(read)
        self.assertEqual(od.ASSIGNMENT_NOT_FOUND, ctx.exception.code)

    def test_non_source_packet_cannot_claim_source_authority(self):
        _, packet = self.non_source_packet()
        packet["allow_commit"] = True
        read, _ = self.dual_reader(
            issues=[{"number": 300, "body": od.render_packet(packet)}])
        with self.assertRaises(od.AssignmentReadbackError) as ctx:
            self.resolve(read)
        self.assertEqual(od.ASSIGNMENT_NON_SOURCE_INVALID, ctx.exception.code)

    def test_non_source_packet_requires_exact_truth_ref_and_head(self):
        for over in ({"truth_ref": "feature/2926-x"}, {"truth_head": "not-a-sha"}):
            with self.subTest(over=over):
                _, packet = self.non_source_packet()
                packet.update(over)
                read, _ = self.dual_reader(
                    issues=[{"number": 300, "body": od.render_packet(packet)}])
                with self.assertRaises(od.AssignmentReadbackError) as ctx:
                    self.resolve(read)
                self.assertEqual(od.ASSIGNMENT_NON_SOURCE_INVALID,
                                 ctx.exception.code)

    def test_non_source_packet_must_bind_its_own_carrier_issue(self):
        _, packet = self.non_source_packet()
        packet["issue"] = 999
        read, _ = self.dual_reader(
            issues=[{"number": 300, "body": od.render_packet(packet)}])
        with self.assertRaises(od.AssignmentReadbackError) as ctx:
            self.resolve(read)
        self.assertEqual(od.ASSIGNMENT_NON_SOURCE_INVALID, ctx.exception.code)

    def test_stale_generation_cannot_consume_a_non_source_assignment(self):
        body, _ = self.non_source_packet()
        read, _ = self.dual_reader(issues=[{"number": 300, "body": body}])
        with self.assertRaises(od.AssignmentReadbackError) as ctx:
            self.resolve(read, generation=2)
        self.assertEqual(od.ASSIGNMENT_GENERATION_STALE, ctx.exception.code)

    def test_non_source_policy_cannot_authorize_source_mutation(self):
        with self.assertRaises(od.OwnerDispatchError):
            od.build_packet(
                od.classify(facts(
                    issue=300,
                    carrier=od.CarrierFacts(
                        pr=300, branch="", head_sha=HEAD_B,
                        carrier_kind=od.CARRIER_KIND_NON_SOURCE,
                        truth_ref="develop"))),
                self.policy(carrier_kind=od.CARRIER_KIND_NON_SOURCE,
                            truth_ref="develop", truth_head=HEAD_B,
                            allow_commit=True, allow_push=False))

    def test_single_assignment_resolves_with_one_bounded_read(self):
        body, packet = self.body()
        read, calls = self.reader([{"number": 200, "body": body}])
        assignment = self.resolve(read)
        self.assertEqual(packet["packet_id"], assignment.packet["packet_id"])
        self.assertEqual(200, assignment.carrier)
        self.assertEqual(3, assignment.assignment_generation)
        self.assertIn("pr:200", assignment.source)
        # #2926: SOURCE (OPEN PR bodies) and NON_SOURCE_VALIDATION (OPEN canonical
        # Issue bodies) are resolved through the SAME bounded Store pagination
        # primitive - one exhaustive enumeration each, never a fixed-size read.
        self.assertEqual(2, len(calls))
        # R2 P0 (`5711020849`): the OPEN-carrier enumeration goes through the ONE
        # bounded pagination primitive, so the endpoint carries page/per_page.
        self.assertEqual(
            ["api", "repos/skawu/huayan/pulls?state=open&per_page=100&page=1"],
            calls[0][0])
        self.assertEqual(
            ["api", "repos/skawu/huayan/issues?state=open&per_page=100&page=1"],
            calls[1][0])

    def test_assignment_beyond_the_first_page_is_resolved(self):
        # A single fixed-size read could silently truncate at 100 carriers and
        # mis-report NO_LOCAL_EXECUTION_PACKET; the exhaustive walk must find a
        # valid CURRENT packet that only appears on page 2.
        body, packet = self.body()
        filler = [{"number": 1000 + index, "body": "no packet here"}
                  for index in range(100)]

        def read(command, context):
            return filler if command[-1].endswith("page=1") else [
                {"number": 200, "body": body}]

        assignment = self.resolve(read)
        self.assertEqual(packet["packet_id"], assignment.packet["packet_id"])
        self.assertEqual(200, assignment.carrier)

    def test_repeated_page_fails_closed_as_unavailable(self):
        filler = [{"number": 1000 + index, "body": "no packet here"}
                  for index in range(100)]
        with self.assertRaises(od.AssignmentReadbackError) as ctx:
            self.resolve(lambda command, context: filler)
        self.assertEqual(od.ASSIGNMENT_READBACK_UNAVAILABLE, ctx.exception.code)

    def test_unreadable_later_page_fails_closed_as_unavailable(self):
        filler = [{"number": 1000 + index, "body": "no packet here"}
                  for index in range(100)]

        def read(command, context):
            if command[-1].endswith("page=1"):
                return filler
            raise RuntimeError("gh transport down")

        with self.assertRaises(od.AssignmentReadbackError) as ctx:
            self.resolve(read)
        self.assertEqual(od.ASSIGNMENT_READBACK_UNAVAILABLE, ctx.exception.code)

    def test_absent_assignment_is_no_local_execution_packet(self):
        body, _ = self.body()
        read, _ = self.reader([{"number": 200, "body": body}])
        with self.assertRaises(od.AssignmentReadbackError) as ctx:
            self.resolve(read, writer_id="writer-other")
        self.assertEqual(od.ASSIGNMENT_NOT_FOUND, ctx.exception.code)

    def test_multiple_assignments_fail_closed(self):
        first, _ = self.body()
        second, _ = self.body(
            issue=101,
            carrier=od.CarrierFacts(pr=201, branch="governance/101-WG-101",
                                    head_sha=HEAD_A))
        read, _ = self.reader([
            {"number": 200, "body": first},
            {"number": 201, "body": second},
        ])
        with self.assertRaises(od.AssignmentReadbackError) as ctx:
            self.resolve(read)
        self.assertEqual(od.ASSIGNMENT_AMBIGUOUS, ctx.exception.code)

    def test_unreadable_readback_fails_closed(self):
        def broken(command, context):
            raise RuntimeError("gh transport down")

        with self.assertRaises(od.AssignmentReadbackError) as ctx:
            self.resolve(broken)
        self.assertEqual(od.ASSIGNMENT_READBACK_UNAVAILABLE, ctx.exception.code)

    def test_reader_returning_non_list_fails_closed(self):
        read, _ = self.reader({"number": 200})
        with self.assertRaises(od.AssignmentReadbackError) as ctx:
            self.resolve(read)
        self.assertEqual(od.ASSIGNMENT_READBACK_UNAVAILABLE, ctx.exception.code)

    def test_wrong_lease_fails_closed(self):
        body, _ = self.body()
        read, _ = self.reader([{"number": 200, "body": body}])
        with self.assertRaises(od.AssignmentReadbackError) as ctx:
            self.resolve(read, lease_id="9" * 32)
        self.assertEqual(od.ASSIGNMENT_MISMATCH, ctx.exception.code)

    def test_stale_local_generation_cannot_consume_a_newer_assignment(self):
        body, _ = self.body()
        read, _ = self.reader([{"number": 200, "body": body}])
        with self.assertRaises(od.AssignmentReadbackError) as ctx:
            self.resolve(read, generation=1)
        self.assertEqual(od.ASSIGNMENT_GENERATION_STALE, ctx.exception.code)

    def test_carrier_pr_mismatch_fails_closed(self):
        body, _ = self.body()
        read, _ = self.reader([{"number": 999, "body": body}])
        with self.assertRaises(od.AssignmentReadbackError) as ctx:
            self.resolve(read)
        self.assertEqual(od.ASSIGNMENT_MISMATCH, ctx.exception.code)

    def test_duplicate_packet_marker_fails_closed(self):
        body, _ = self.body()
        read, _ = self.reader([{"number": 200, "body": body + "\n" + body}])
        with self.assertRaises(od.AssignmentReadbackError) as ctx:
            self.resolve(read)
        self.assertEqual(od.ASSIGNMENT_AMBIGUOUS, ctx.exception.code)

    def test_marker_without_packet_block_fails_closed(self):
        read, _ = self.reader([
            {"number": 200, "body": f"{od.PACKET_MARKER}\nno packet here\n"}])
        with self.assertRaises(od.AssignmentReadbackError) as ctx:
            self.resolve(read)
        self.assertEqual(od.ASSIGNMENT_MISMATCH, ctx.exception.code)

    def test_identity_assignment_is_required(self):
        read, calls = self.reader([])
        with self.assertRaises(od.AssignmentReadbackError) as ctx:
            self.resolve(read, writer_id="")
        self.assertEqual(od.ASSIGNMENT_MISMATCH, ctx.exception.code)
        self.assertEqual([], calls)


class CarrierSourceWriteExclusionTest(unittest.TestCase):
    """F12 ``owner_cloud_source_write_guard``: expose the active lease and refuse
    a second mutation-capable writer on the same carrier."""

    def policy(self, **over):
        base = dict(repository="skawu/huayan",
                    accepted_control_plane_commit=ACCEPTED,
                    assignment_generation=3)
        base.update(over)
        return od.PacketPolicy(**base)

    def body(self, **facts_over):
        facts_over.setdefault("carrier", od.CarrierFacts(
            pr=200, branch="governance/100-WG-100", head_sha=HEAD_A))
        return od.render_packet(
            od.build_packet(od.classify(facts(**facts_over)), self.policy()))

    def test_carrier_without_current_packet_has_no_active_lease(self):
        self.assertIsNone(od.carrier_active_lease("# Carrier\nno packet\n"))
        self.assertIsNone(od.assert_sole_mutation_writer(
            "# Carrier\nno packet\n", writer_id=WRITER_ID,
            workspace_id=WORKSPACE_ID, lease_id=LEASE_ID))

    def test_active_lease_is_exposed_from_the_current_packet(self):
        active = od.carrier_active_lease(self.body(), carrier="pr:200")
        self.assertIsNotNone(active)
        self.assertEqual(LEASE_ID, active.lease_id)
        self.assertEqual(WRITER_ID, active.writer_id)
        self.assertEqual(WORKSPACE_ID, active.workspace_id)

    def test_same_writer_is_the_sole_mutation_writer(self):
        active = od.assert_sole_mutation_writer(
            self.body(), writer_id=WRITER_ID, workspace_id=WORKSPACE_ID,
            lease_id=LEASE_ID, carrier="pr:200")
        self.assertEqual(LEASE_ID, active.lease_id)

    def test_second_mutation_capable_writer_is_refused(self):
        for over in ({"writer_id": "other-writer"},
                     {"workspace_id": "other-workspace"},
                     {"lease_id": "9" * 32}):
            kwargs = {"writer_id": WRITER_ID, "workspace_id": WORKSPACE_ID,
                      "lease_id": LEASE_ID}
            kwargs.update(over)
            with self.assertRaises(od.OwnerDispatchError) as ctx:
                od.assert_sole_mutation_writer(self.body(), **kwargs)
            self.assertIn(od.CARRIER_SOURCE_WRITE_EXCLUDED,
                          str(ctx.exception))


class OwnerDispatcherPacketTest(unittest.TestCase):
    def policy(self, **over):
        base = dict(
            repository="skawu/huayan",
            accepted_control_plane_commit=ACCEPTED,
            temporary_helper_budget=0,
            allow_commit=True,
            allow_push=True,
            stop_after_push=True,
            edit_mechanism="editor|apply_patch|maintained_tool",
            allowed_maintained_tools=("build.cmd",),
            allowed_files=("src/a.cpp",),
        )
        base.update(over)
        return od.PacketPolicy(**base)

    def test_packet_policy_requires_exactly_zero_helper_budget(self):
        # ADS V4.0: a non-zero temporary-helper budget must fail as an invalid
        # packet instead of silently admitting a generated helper into a child.
        for budget in (1, 2, -1, True, "0"):
            with self.subTest(budget=budget):
                with self.assertRaises(od.OwnerDispatchError):
                    od.build_packet(
                        od.classify(facts()),
                        self.policy(temporary_helper_budget=budget))

    def test_ready_projection_builds_exact_carrier_and_generation_packet(self):
        selected = od.classify(facts())
        packet = od.build_packet(selected, self.policy())
        self.assertEqual(od.PACKET_SCHEMA, packet["schema"])
        self.assertEqual(100, packet["issue"])
        self.assertEqual(200, packet["pr"])
        self.assertEqual("skawu/huayan", packet["repository"])
        self.assertEqual("WG-100", packet["work_goal_id"])
        self.assertEqual("PKG-100", packet["package_id"])
        self.assertEqual(DISPATCH_A, packet["dispatch_id"])
        self.assertEqual(1, packet["round"])
        self.assertIn(DISPATCH_A[:12], packet["packet_id"])
        self.assertIn(LEASE_ID[:12], packet["packet_id"])
        self.assertEqual(WRITER_ID, packet["writer_id"])
        self.assertEqual(WORKSPACE_ID, packet["workspace_id"])
        self.assertEqual(LEASE_ID, packet["lease_id"])
        self.assertEqual(HEAD_A, packet["expected_remote_head"])
        self.assertEqual(ACCEPTED, packet["accepted_control_plane_commit"])
        self.assertEqual(["src/a.cpp"], packet["allowed_files"])

    def test_successor_generation_has_distinct_packet_identity(self):
        first = od.build_packet(od.classify(facts()), self.policy())
        second = od.build_packet(
            od.classify(facts(dispatch_id=DISPATCH_B, round=2)), self.policy()
        )
        self.assertNotEqual(first["packet_id"], second["packet_id"])
        self.assertNotEqual(first["dispatch_id"], second["dispatch_id"])
        self.assertEqual(2, second["round"])

    def test_non_ready_projection_cannot_build_packet(self):
        selected = od.classify(facts(writer_available=False))
        with self.assertRaises(od.OwnerDispatchError):
            od.build_packet(selected, self.policy())

    def test_append_packet_to_body_without_existing_marker(self):
        packet = od.build_packet(od.classify(facts()), self.policy())
        body = od.replace_current_packet("# Carrier\n", packet)
        self.assertEqual(1, od.packet_marker_count(body))
        self.assertIn('"issue": 100', body)
        self.assertIn(DISPATCH_A, body)

    def test_successor_replaces_current_body_packet_not_appends_second(self):
        first = od.build_packet(od.classify(facts()), self.policy())
        body = od.replace_current_packet("# Carrier\n", first)
        second_facts = facts(
            dispatch_id=DISPATCH_B,
            round=2,
            carrier=od.CarrierFacts(
                pr=200,
                branch="governance/100-WG-100",
                head_sha=HEAD_B,
            ),
        )
        second = od.build_packet(od.classify(second_facts), self.policy())
        updated = od.replace_current_packet(body, second)
        self.assertEqual(1, od.packet_marker_count(updated))
        self.assertIn(HEAD_B, updated)
        self.assertIn(DISPATCH_B, updated)
        self.assertNotIn(HEAD_A, updated)
        self.assertNotIn(DISPATCH_A, updated)

    def test_duplicate_marker_fails_closed(self):
        packet = od.build_packet(od.classify(facts()), self.policy())
        body = od.render_packet(packet) + "\n" + od.render_packet(packet)
        with self.assertRaises(od.OwnerDispatchError):
            od.replace_current_packet(body, packet)

    def test_malformed_marker_without_json_block_fails_closed(self):
        packet = od.build_packet(od.classify(facts()), self.policy())
        body = "# Carrier\n" + od.PACKET_MARKER + "\nnot-json\n"
        with self.assertRaises(od.OwnerDispatchError):
            od.replace_current_packet(body, packet)

    def test_bad_repository_or_accepted_commit_fails_closed(self):
        selected = od.classify(facts())
        with self.assertRaises(od.OwnerDispatchError):
            od.build_packet(selected, self.policy(repository="bad"))
        with self.assertRaises(od.OwnerDispatchError):
            od.build_packet(
                selected,
                self.policy(accepted_control_plane_commit="not-a-commit"),
            )


if __name__ == "__main__":
    unittest.main()
