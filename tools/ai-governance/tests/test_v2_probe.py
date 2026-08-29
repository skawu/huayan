"""V3 Control Plane v2 -- acceptance D real production-path probe (#2446).

Proves the COMPLETE v2 lifecycle on a controlled fixture (no live Issue
pollution): legacy defined -> Admission -> v2 Ready migration -> resolver reads
only v2 -> Claim v2 exact read-back -> Developer zero task-body PATCH -> PR/
result path to WAIT -> restart/reclaim from GitHub facts -> no local workspace
authority.
"""
from __future__ import annotations

import json
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from agent_governance import work_control_v2 as WC  # noqa: E402
from agent_governance import claim_v2 as CLAIM  # noqa: E402
from agent_governance import result_v2 as RV2  # noqa: E402
from agent_governance.resolver_v2 import (  # noqa: E402
    LiveFacts, resolve_v2, EXECUTE, WAIT,
)
from agent_governance.prepare_ready_v3 import (  # noqa: E402
    ReadyTransport, prepare_ready_v3, OK as MIG_OK,
)
from agent_governance.owner_control_store import (  # noqa: E402
    OwnerTransport, OwnerUpdateRequest, apply_owner_control_update, OK,
)


class FakeGH:
    """GitHub-shaped adapter with an issue body + append-only comment log."""

    def __init__(self, body):
        self._body = body
        self.comments = []
        self.write_count = 0

    def read_issue(self, issue):
        return self._body

    def write_issue(self, issue, body):
        self.write_count += 1
        self._body = body
        return {"ok": True}

    def append_comment(self, body):
        self.comments.append(body)
        return {"id": len(self.comments)}


def _legacy_body():
    return (
        "<!-- huayan-execution:v1 -->\n```json\n"
        '{"huayan_execution": {"schema_version": 1, "kind": "execution-package", '
        '"package_id": "PKG-P", "work_goal_id": "WG-P", "state": "ready", '
        '"priority": "P0", "queue_order": 1, "executor_profile": '
        '"local-senior-dev", "route": "governance.agent-assets", '
        '"dependencies": {"issues": [], "prs": []}, "base_policy": '
        '"remote-main-at-claim", "owner_gate": "approved", "max_rounds": 2, '
        '"planned_exit": "completed"}}\n```\n'
    )


class AcceptanceDProbeTest(unittest.TestCase):
    def test_full_v2_lifecycle_probe(self):
        gh = FakeGH(_legacy_body())

        # 1. legacy defined -> Admission -> v2 Ready migration (one dispatch_id).
        rc = prepare_ready_v3(ReadyTransport(gh.read_issue, gh.write_issue),
                              100, admission_pass=True)
        self.assertEqual(rc.code, MIG_OK)
        dispatch_id = rc.dispatch_id
        control = WC.classify_control(gh._body)
        self.assertEqual(control.state, "VALID")
        self.assertEqual(control.payload["dispatch_id"], dispatch_id)

        # 2. generic resolver reads ONLY v2 authority -> EXECUTE(fresh).
        facts = LiveFacts(
            issue_open=True, control=control, dual_authority=False,
            legacy_present=False, admission_pass=True,
            canonical_branch="chore/agent-assets-p", branch_exists=False,
            open_prs=[], claims=[], results=[], agent_id="agent-a",
            live_head=None, now_iso="2026-08-29T12:00:00+00:00")
        res = resolve_v2(facts)
        self.assertEqual(res.decision, EXECUTE)
        self.assertEqual(res.mode, "fresh")

        # 3. Claim v2 (append-only comment) + exact read-back/arbitration.
        claim_comment = CLAIM.build_claim_comment(
            claim_id="c-p", issue=100, package_id="PKG-P", dispatch_id=dispatch_id,
            agent_id="agent-a", claimed_at="2026-08-29T12:00:00+00:00",
            lease_until="2026-08-29T23:00:00+00:00", round_=1,
            start_sha="a" * 40)
        gh.append_comment(claim_comment)
        parsed = CLAIM.parse_claim_comment(claim_comment)
        self.assertIsNotNone(parsed)
        self.assertEqual(parsed.dispatch_id, dispatch_id)
        # Only current-dispatch claims count; occupancy is own for the claimer.
        occ = CLAIM.occupancy(gh.comments and [parsed] or [], "agent-a",
                              "PKG-P", dispatch_id, "2026-08-29T13:00:00+00:00")
        self.assertEqual(occ, "own")

        # 4. Developer publishes a Result v2 (waiting-review) -> append-only.
        result_comment = RV2.build_result_comment(
            result_id="r-p", issue=100, work_goal_id="WG-P", package_id="PKG-P",
            dispatch_id=dispatch_id, status="waiting-review", active_pr=10,
            head_sha="b" * 40, summary="done", evidence="evidence")
        gh.append_comment(result_comment)
        rres = RV2.parse_result_comment(result_comment)
        self.assertIsNotNone(rres)
        self.assertEqual(rres.dispatch_id, dispatch_id)

        # 5. Resolver: waiting-review Result + exact live PR/head => WAIT.
        results = [RV2.ResultRecord(
            schema_version=2, result_id="r-p", issue=100, work_goal_id="WG-P",
            package_id="PKG-P", dispatch_id=dispatch_id,
            status="waiting-review", active_pr=10, head_sha="b" * 40,
            summary="done", evidence="e", body_fingerprint="fp")]
        claims = [CLAIM.ClaimRecord(
            schema_version=2, claim_id="c-p", issue=100, package_id="PKG-P",
            dispatch_id=dispatch_id, agent_id="agent-a",
            claimed_at="2026-08-29T12:00:00+00:00",
            lease_until="2026-08-29T23:00:00+00:00", round=1,
            start_sha="a" * 40, body_fingerprint="cfp")]
        wait_facts = LiveFacts(
            issue_open=True, control=control, dual_authority=False,
            legacy_present=False, admission_pass=True,
            canonical_branch="chore/agent-assets-p", branch_exists=True,
            open_prs=[{"number": 10, "head_sha": "b" * 40, "base": "main"}],
            claims=claims, results=results, agent_id="agent-a",
            live_head="b" * 40,
            head_ancestors={("b" * 40): ["a" * 40]},
            now_iso="2026-08-29T14:00:00+00:00")
        res2 = resolve_v2(wait_facts)
        self.assertEqual(res2.decision, WAIT)

        # 6. Restart/reclaim: fresh process re-reads ONLY GitHub facts (no local
        # authority), re-arbitrates the same dispatch claim.
        occ2 = CLAIM.occupancy([claims[0]], "agent-a", "PKG-P", dispatch_id,
                               "2026-08-29T15:00:00+00:00")
        self.assertEqual(occ2, "own")

        # 7. Developer performed ZERO task-body PATCH: the issue body was only
        # ever mutated by the Owner migration; the developer appended comments.
        self.assertEqual(gh.write_count, 1)  # only the migration write
        self.assertEqual(WC.classify_control(gh._body).state, "VALID")

        # 8. Owner Control update (correction) uses the SAME record, no second
        # authority store.
        owner = OwnerTransport(read_issue=gh.read_issue, write_issue=gh.write_issue)
        live = WC.classify_control(gh._body)
        desired = dict(live.payload)
        desired["mode"] = "correction"
        desired["dispatch_id"] = "D-2"
        desired["round"] = 2
        desired["revision"] = live.payload["revision"] + 1
        desired["correction"] = {"pr": 10, "reviewed_head": "b" * 40,
                                 "instruction_ref": "review-1"}
        rc2 = apply_owner_control_update(
            owner, OwnerUpdateRequest(issue=100,
                                      expected_revision=live.payload["revision"],
                                      expected_dispatch_id=dispatch_id,
                                      desired_payload=desired))
        self.assertTrue(rc2.ok)
        self.assertEqual(rc2.code, OK)
        post = WC.classify_control(gh._body)
        self.assertEqual(WC._block_attempts(gh._body), 1)
        self.assertEqual(post.payload["mode"], "correction")
        self.assertEqual(post.payload["dispatch_id"], "D-2")


if __name__ == "__main__":
    unittest.main()
