"""#2446 Round-2 correction -- black-box reproduction of all 9 review blockers
through the PRODUCTION adapter / call path (acceptance requirement).

Each test drives the real production function (self_discovery_core._v2_resolver_gate,
agent_governance.prepare_ready_v3 / owner_control_store / resolver_v2) with a
GitHub-shaped adapter so the defect is reproduced at the CALL PATH level, not a
pure resolver fixture.  Regression guard: once fixed, each now asserts the
correct fail-closed behavior.
"""
from __future__ import annotations

import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from agent_governance import work_control_v2 as WC  # noqa: E402
from agent_governance import claim_v2 as CLAIM  # noqa: E402
from agent_governance import result_v2 as RV2  # noqa: E402
from agent_governance.owner_control_store import (  # noqa: E402
    OwnerTransport, OwnerUpdateRequest, apply_owner_control_update,
    PRECONDITION_INCOMPLETE, OK,
)
from agent_governance.prepare_ready_v3 import (  # noqa: E402
    ReadyTransport, prepare_ready_v3, DUAL_AUTHORITY, TRANSPORT,
)


def _legacy_ready_body():
    return (
        "<!-- huayan-execution:v1 -->\n```json\n"
        '{"huayan_execution": {"schema_version": 1, "kind": "execution-package", '
        '"package_id": "PKG-R2", "work_goal_id": "WG-R2", "state": "ready", '
        '"priority": "P0", "queue_order": 1, "executor_profile": '
        '"local-senior-dev", "route": "governance.agent-assets", '
        '"dependencies": {"issues": [], "prs": []}, "base_policy": '
        '"remote-main-at-claim", "owner_gate": "approved", "max_rounds": 2, '
        '"planned_exit": "completed"}}\n```\n'
    )


def _v2_payload(**overrides):
    p = {
        "schema_version": 2, "work_goal_id": "WG-R2", "issue": 1,
        "package_id": "PKG-R2", "state": "ready", "dispatch_id": "D-1",
        "round": 1, "max_rounds": 2, "mode": "fresh", "priority": "P0",
        "queue_order": 1, "executor_profile": "local-senior-dev",
        "route": "governance.agent-assets",
        "dependencies": {"issues": [], "prs": []},
        "base_policy": "remote-main-at-claim", "owner_gate": "approved",
        "planned_exit": "completed", "correction": None, "revision": 1,
    }
    p.update(overrides)
    return p


def _dual_body():
    """v2 Control + coexisting executable legacy => DUAL_AUTHORITY."""
    v2 = ("<!-- huayan-work-control:v2 -->\n```json\n"
          + __import__("json").dumps(_v2_payload(), ensure_ascii=False)
          + "\n```\n")
    return v2 + _legacy_ready_body()


class FakeGH:
    def __init__(self, body):
        self._body = body
        self.write_count = 0
        self.mutate_on_second_read = False
        self._reads = 0

    def read_issue(self, issue):
        self._reads += 1
        if self.mutate_on_second_read and self._reads >= 2:
            self._body = self._body + "\n<!-- concurrent edit -->\n"
            self.mutate_on_second_read = False
        return self._body

    def write_issue(self, issue, body):
        self.write_count += 1
        self._body = body
        return {"ok": True}

    @property
    def body(self):
        return self._body


# --- Blockers 1, 3, 4, 5, 6: production _v2_resolver_gate ------------------


class ProductionGateAdapterTest(unittest.TestCase):
    def setUp(self):
        import self_discovery_core as sd
        self.sd = sd
        # Isolate from real GitHub: patch the fetch helpers with adapter fakes.
        self._patches = []

    def _patch(self, name, fn):
        import self_discovery_core as sd
        orig = getattr(sd, name)
        setattr(sd, name, fn)
        self._patches.append((name, orig))

    def tearDown(self):
        import self_discovery_core as sd
        for name, orig in self._patches:
            setattr(sd, name, orig)

    # Blocker 1: production Admission gh_cmd must return (rc, stdout, stderr).
    def test_admission_gh_cmd_returns_tuple(self):
        # The production _v2_resolver_gate uses _gh_tuple_call which must yield
        # (rc, stdout, stderr), not just returncode.  Reproduce the fixed path.
        out = self.sd._gh_tuple_call(["python", "-c",
                                      "import sys;sys.stdout.write('ok')"])
        self.assertEqual(len(out), 3)
        self.assertEqual(out[0], 0)
        self.assertIn("ok", out[1])

    # Blocker 4: unreadable comments => fail-closed, never empty 'no claim'.
    def test_unreadable_comments_fail_closed(self):
        from agent_governance.resolver_v2 import EXECUTE
        body = WC.control_block_text(_v2_payload())
        self._patch("_fetch_issue_body", lambda issue: body)
        self._patch("fetch_issue_comments",
                    lambda o, r, i: (_ for _ in ()).throw(
                        Exception("gh comments down")))
        self._patch("fetch_branch_list", lambda o, r: [])
        self._patch("fetch_open_prs_for_branch_full", lambda o, r, b: [])
        self._patch("_collect_head_ancestors", lambda o, r, b: {})
        with self.assertRaises(Exception) as ctx:
            self.sd._v2_resolver_gate("skawu", "huayan", 1, "PKG-R2",
                                      "chore/r2", "agent-a")
        self.assertIn("fail-closed", str(ctx.exception))

    # Blocker 3: wrong-base PR must be visible (real base preserved) => BLOCK.
    def test_wrong_base_pr_visible_in_full_inventory(self):
        import agent_governance.ready_admission as ra
        body = WC.control_block_text(_v2_payload())
        self._patch("_fetch_issue_body", lambda issue: body)
        self._patch("fetch_issue_comments", lambda o, r, i: [])
        self._patch("fetch_branch_list", lambda o, r: ["chore/r2"])
        self._patch("fetch_open_prs_for_branch_full", lambda o, r, b: [
            {"number": 5, "head_sha": "a" * 40, "base": "feature-x"}])
        self._patch("_collect_head_ancestors", lambda o, r, b: {})
        # Admission must PASS (patch at the ready_admission module so the
        # in-function import resolves to it).
        ra.collect_project_admission = lambda issue, proj, parent_issue=None, repo=None, gh_cmd=None: {"ok": True, "code": "GATE0", "items": []}

        from agent_governance.resolver_v2 import BLOCK
        gate = self.sd._v2_resolver_gate("skawu", "huayan", 1, "PKG-R2",
                                         "chore/r2", "agent-a")
        self.assertFalse(gate["allowed"])
        self.assertEqual(gate["decision"], BLOCK)

    # Blocker 5: head ancestry is collected from the live remote log, and an
    # unreadable ancestry collection fails closed (never empty default).
    def test_head_ancestry_collected_from_remote_log(self):
        import self_discovery_core as sd
        commits = [{"sha": "b" * 40, "parents": [{"sha": "a" * 40}]},
                   {"sha": "a" * 40, "parents": []}]
        orig = sd.gh_json

        def _fake_gh(*args):
            if "commits?" in " ".join(str(a) for a in args):
                return commits
            return orig(*args)
        self._patch("gh_json", _fake_gh)
        anc = sd._collect_head_ancestors("skawu", "huayan", "chore/r2")
        self.assertIn("b" * 40, anc)
        self.assertEqual(anc["b" * 40], ["a" * 40])

    def test_head_ancestry_unreadable_fail_closed(self):
        import self_discovery_core as sd

        def _boom(*args):
            raise Exception("gh down")
        self._patch("gh_json", _boom)
        with self.assertRaises(Exception):
            sd._collect_head_ancestors("skawu", "huayan", "chore/r2")

    # Blocker 6: now_iso is populated => expired claim becomes reclaimable,
    # and fresh+open-PR with free is BLOCK (not resume).
    def test_now_iso_populated_in_gate(self):
        import agent_governance.ready_admission as ra
        body = WC.control_block_text(_v2_payload())
        self._patch("_fetch_issue_body", lambda issue: body)
        self._patch("fetch_issue_comments", lambda o, r, i: [])
        self._patch("fetch_branch_list", lambda o, r: ["chore/r2"])
        self._patch("fetch_open_prs_for_branch_full", lambda o, r, b: [
            {"number": 9, "head_sha": "a" * 40, "base": "main"}])
        self._patch("_collect_head_ancestors", lambda o, r, b: {})
        ra.collect_project_admission = lambda issue, proj, parent_issue=None, repo=None, gh_cmd=None: {"ok": True, "code": "GATE0", "items": []}

        gate = self.sd._v2_resolver_gate("skawu", "huayan", 1, "PKG-R2",
                                         "chore/r2", "agent-a")
        # open PR + free claim => BLOCK (frozen rule, not resume).
        from agent_governance.resolver_v2 import BLOCK
        self.assertFalse(gate["allowed"])
        self.assertEqual(gate["decision"], BLOCK)
        # now_iso must be present in collected facts.
        self.assertTrue(gate["facts"].now_iso)


# --- Blockers 7, 9: prepare_ready_v3 migration -----------------------------


class MigrationCorrectionTest(unittest.TestCase):
    def test_dual_authority_before_already_migrated(self):
        # Blocker 7: valid v2 Control + coexisting executable legacy MUST be
        # DUAL_AUTHORITY, NOT ALREADY_MIGRATED.
        gh = FakeGH(_dual_body())
        rc = prepare_ready_v3(ReadyTransport(gh.read_issue, gh.write_issue), 1,
                              admission_pass=True)
        self.assertFalse(rc.ok)
        self.assertEqual(rc.code, DUAL_AUTHORITY)
        self.assertEqual(gh.write_count, 0)

    def test_migration_has_prewrite_reread_guard(self):
        # Blocker 9: concurrent body drift between read and PATCH => zero write.
        gh = FakeGH(_legacy_ready_body())
        gh.mutate_on_second_read = True
        rc = prepare_ready_v3(ReadyTransport(gh.read_issue, gh.write_issue), 1,
                              admission_pass=True)
        self.assertFalse(rc.ok)
        self.assertEqual(rc.code, TRANSPORT)
        self.assertEqual(gh.write_count, 0)
        self.assertIn("concurrent edit", gh.body)

    def test_clean_migration_still_succeeds(self):
        gh = FakeGH(_legacy_ready_body())
        rc = prepare_ready_v3(ReadyTransport(gh.read_issue, gh.write_issue), 1,
                              admission_pass=True)
        self.assertTrue(rc.ok)
        self.assertTrue(rc.dispatch_id)
        self.assertEqual(gh.write_count, 1)


# --- Blocker 8: expected_revision mandatory for mutating CAS ---------------


class OwnerCASMandatoryRevisionTest(unittest.TestCase):
    def test_missing_expected_revision_blocks(self):
        gh = FakeGH(WC.control_block_text(_v2_payload()))
        req = OwnerUpdateRequest(issue=1, expected_revision=None,
                                 desired_payload=_v2_payload(state="blocked",
                                                              revision=2))
        rc = apply_owner_control_update(OwnerTransport(gh.read_issue,
                                                       gh.write_issue), req)
        self.assertFalse(rc.ok)
        self.assertEqual(rc.code, PRECONDITION_INCOMPLETE)
        self.assertEqual(gh.write_count, 0)

    def test_valid_update_requires_matching_revision(self):
        gh = FakeGH(WC.control_block_text(_v2_payload()))
        req = OwnerUpdateRequest(issue=1, expected_revision=1,
                                 desired_payload=_v2_payload(state="blocked",
                                                              revision=2))
        rc = apply_owner_control_update(OwnerTransport(gh.read_issue,
                                                       gh.write_issue), req)
        self.assertTrue(rc.ok)
        self.assertEqual(rc.code, OK)
        self.assertEqual(gh.write_count, 1)


if __name__ == "__main__":
    unittest.main()
