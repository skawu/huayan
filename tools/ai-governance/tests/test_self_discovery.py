"""Focused tests for the Self-discovery Mode adapter + GitHub Ready Queue fetch.

V3-AT03 (#2277): dependency-fact key canonicalization, explicit GitHub facts
(closed Issue / merged PR satisfy, open/missing/inaccessible fail-closed), mode
detection (explicit / self-discovery / intake-only), clean exit, and
winner-gated claim enforcement.
"""
from __future__ import annotations

import sys
import json
import os
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import check_execution_contract as ec   # resolver core (#2275)
import self_discovery as sd
from agent_governance.runtime_gate import GATE_OK


def make_block(**overrides):
    block = {
        "schema_version": 1,
        "kind": "execution-package",
        "package_id": "EP-X",
        "state": "ready",
        "priority": "P1",
        "queue_order": 100,
        "executor_profile": "local-senior-dev",
        "route": "governance.agent-assets",
        "ordered_children": [1234],
        "dependencies": {"issues": [], "prs": []},
        "base_policy": "remote-main-at-claim",
        "owner_gate": "not-required",
        "max_rounds": 2,
        "planned_exit": "completed",
    }
    block.update(overrides)
    return block


def make_issue(number, block):
    import json
    return {"number": number, "title": "task %d" % number, "state": "open",
            "body": json.dumps({"huayan_execution": block})}


def sample_registry():
    return {"task_routes": [{"id": "governance.agent-assets"}]}


class ModeDetectionTest(unittest.TestCase):

    def test_self_discovery_trigger(self):
        self.assertEqual(sd.detect_mode("从 AGENTS 开始执行当前 ready 工作"),
                         sd.MODE_SELF_DISCOVERY)

    def test_self_discovery_trigger_cn_agents(self):
        self.assertEqual(sd.detect_mode("从 AGENTS 开始执行当前 ready 工作"),
                         sd.MODE_SELF_DISCOVERY)

    def test_explicit_pointer(self):
        self.assertEqual(sd.detect_mode("执行 #1234", has_issue_pointer=True),
                         sd.MODE_EXPLICIT)

    def test_intake_only_new_requirement(self):
        self.assertEqual(sd.detect_mode("帮我加个功能", has_owner_new_requirement=True),
                         sd.MODE_INTAKE_ONLY)

    def test_intake_only_wins_over_trigger(self):
        self.assertEqual(
            sd.detect_mode("执行当前 ready 工作", has_owner_new_requirement=True),
            sd.MODE_INTAKE_ONLY)

    def test_conservative_default_explicit(self):
        self.assertEqual(sd.detect_mode("做点别的"), sd.MODE_EXPLICIT)


class CanonicalizeKeysTest(unittest.TestCase):

    def test_string_keys_to_int(self):
        raw = {"123": {"type": "issue", "state": "closed", "satisfied": True},
               "456": {"type": "pr", "state": "merged", "satisfied": True}}
        out = sd.canonicalize_dependency_keys(raw)
        self.assertEqual(set(out), {123, 456})
        self.assertTrue(out[123]["satisfied"])

    def test_empty_returns_empty(self):
        self.assertEqual(sd.canonicalize_dependency_keys(None), {})
        self.assertEqual(sd.canonicalize_dependency_keys({}), {})

    def test_non_object_rejected(self):
        with self.assertRaises(sd.SelfDiscoveryError):
            sd.canonicalize_dependency_keys([1, 2])

    def test_bool_key_rejected(self):
        with self.assertRaises(sd.SelfDiscoveryError):
            sd.canonicalize_dependency_keys({True: {"type": "issue"}})

    def test_non_numeric_key_rejected(self):
        with self.assertRaises(sd.SelfDiscoveryError):
            sd.canonicalize_dependency_keys({"abc": {"type": "issue"}})

    def test_float_key_rejected(self):
        with self.assertRaises(sd.SelfDiscoveryError):
            sd.canonicalize_dependency_keys({"1.5": {"type": "issue"}})

    def test_negative_key_rejected(self):
        with self.assertRaises(sd.SelfDiscoveryError):
            sd.canonicalize_dependency_keys({"-1": {"type": "issue"}})

    def test_duplicate_normalization_conflict_rejected(self):
        with self.assertRaises(sd.SelfDiscoveryError):
            sd.canonicalize_dependency_keys(
                {"1": {"type": "issue"}, "01": {"type": "issue"}})

    def test_bad_fact_type_rejected(self):
        with self.assertRaises(sd.SelfDiscoveryError):
            sd.canonicalize_dependency_keys(
                {"1": {"type": "other", "state": "x", "satisfied": True}})

    def test_bad_satisfied_type_rejected(self):
        with self.assertRaises(sd.SelfDiscoveryError):
            sd.canonicalize_dependency_keys(
                {"1": {"type": "issue", "state": "closed", "satisfied": "yes"}})


class BuildDependencyFactsTest(unittest.TestCase):

    def test_closed_issue_and_merged_pr_satisfied(self):
        facts = sd.build_dependency_facts(open_issue_numbers=set(),
                                          merged_pr_numbers={5, 6},
                                          closed_issue_numbers={7, 8})
        self.assertTrue(facts[5]["satisfied"] and facts[5]["state"] == "merged")
        self.assertTrue(facts[7]["satisfied"] and facts[7]["state"] == "closed")

    def test_open_issue_not_satisfied(self):
        facts = sd.build_dependency_facts(open_issue_numbers={9},
                                          merged_pr_numbers=set(),
                                          closed_issue_numbers=set())
        self.assertFalse(facts[9]["satisfied"])
        self.assertEqual(facts[9]["state"], "open")

    def test_resolver_closed_issue_satisfies(self):
        registry = sample_registry()
        block = make_block(dependencies={"issues": [7], "prs": [5]})
        facts = sd.build_dependency_facts(open_issue_numbers=set(),
                                          merged_pr_numbers={5},
                                          closed_issue_numbers={7})
        self.assertTrue(ec.eligible(block, registry, dependency_facts=facts))

    def test_resolver_open_dep_fails_closed(self):
        registry = sample_registry()
        block = make_block(dependencies={"issues": [9], "prs": []})
        facts = sd.build_dependency_facts(open_issue_numbers={9},
                                          merged_pr_numbers=set(),
                                          closed_issue_numbers=set())
        with self.assertRaises(ec.ContractError):
            ec.eligible(block, registry, dependency_facts=facts)

    def test_resolver_missing_dep_fails_closed(self):
        registry = sample_registry()
        block = make_block(dependencies={"issues": [42], "prs": []})
        # No fact supplied for 42 -> unmet.
        with self.assertRaises(ec.ContractError):
            ec.eligible(block, registry, dependency_facts={})

    def test_resolver_unmerged_pr_fails_closed(self):
        registry = sample_registry()
        block = make_block(dependencies={"issues": [], "prs": [5]})
        facts = sd.build_dependency_facts(open_issue_numbers=set(),
                                          merged_pr_numbers=set(),  # 5 not merged
                                          closed_issue_numbers=set())
        with self.assertRaises(ec.ContractError):
            ec.eligible(block, registry, dependency_facts=facts)


class SelectNextPackageTest(unittest.TestCase):

    def test_no_eligible_clean_exit(self):
        registry = sample_registry()
        issues = [make_issue(1, make_block(state="defined", priority="P1"))]
        nxt, resolved = sd.select_next_package(issues, registry, {})
        self.assertIsNone(nxt)
        self.assertEqual(len(resolved["excluded"]), 1)

    def test_ready_selected(self):
        registry = sample_registry()
        issues = [make_issue(1, make_block(state="ready", priority="P1"))]
        nxt, _ = sd.select_next_package(issues, registry, {})
        self.assertEqual(nxt["issue"], 1)

    def test_defined_never_becomes_ready(self):
        registry = sample_registry()
        defined = make_issue(2, make_block(state="defined", priority="P1"))
        ready = make_issue(1, make_block(state="ready", priority="P1"))
        nxt, _ = sd.select_next_package([defined, ready], registry, {})
        self.assertEqual(nxt["issue"], 1)  # only the ready one, not defined

    def test_dependency_gated(self):
        registry = sample_registry()
        block = make_block(state="ready", priority="P1",
                           dependencies={"issues": [42], "prs": []})
        issues = [make_issue(1, block)]
        nxt, resolved = sd.select_next_package(issues, registry, {})
        self.assertIsNone(nxt)  # dep 42 unmet -> no eligible -> clean exit
        self.assertIn("42", resolved["excluded"][0]["reason"])


class ClaimPayloadTest(unittest.TestCase):

    def test_prepare_claim_shape(self):
        claim = sd.prepare_claim("V3-EP02", "8a0f0b3c0a3cffd710b449e3a77f26ca539cd61c")
        self.assertEqual(claim["package_id"], "V3-EP02")
        self.assertEqual(claim["schema_version"], 1)
        self.assertEqual(claim["round"], 1)
        self.assertRegex(claim["claim_id"], r"^[0-9a-f-]{36}$")

    def test_claim_passes_core_validation(self):
        claim = sd.prepare_claim("V3-EP02", "8a0f0b3c0a3cffd710b449e3a77f26ca539cd61c")
        import check_claim_arbitration as cc
        self.assertTrue(cc.validate_claim({"huayan_claim": claim}))

    def test_extract_claim_from_pure_json_body(self):
        import json
        claim = sd.prepare_claim("EP-X", "8a0f0b3c0a3cffd710b449e3a77f26ca539cd61c")
        body = json.dumps({"huayan_claim": claim})
        extracted = sd.extract_claim_from_comment(body)
        self.assertEqual(extracted["claim_id"], claim["claim_id"])

    def test_extract_claim_from_prose_wrapped_body(self):
        import json
        claim = sd.prepare_claim("EP-X", "8a0f0b3c0a3cffd710b449e3a77f26ca539cd61c")
        body = ("# Claim\n\nprose here\n\n```json\n"
                + json.dumps({"huayan_claim": claim}, indent=2)
                + "\n```\n")
        extracted = sd.extract_claim_from_comment(body)
        self.assertEqual(extracted["agent_id"], claim["agent_id"])

    def test_extract_claim_no_marker_fails(self):
        with self.assertRaises(sd.SelfDiscoveryError):
            sd.extract_claim_from_comment("no claim here")


class _GhJsonPager(object):
    """Return scripted pages for gh_json based on the page query param."""

    def __init__(self, pages):
        # pages: list of lists; pages[i] is returned for page i+1
        self.pages = pages
        self.calls = 0

    def __call__(self, path):
        import re
        m = re.search(r"[?&]page=(\d+)", path)
        page = int(m.group(1)) if m else 1
        if page < 1 or page > len(self.pages):
            # GitHub returns empty list past the last page
            return []
        self.calls += 1
        return self.pages[page - 1]


class FetchOpenIssuesTest(unittest.TestCase):
    """Correction 1: complete paginated open-issue snapshot + PR exclusion."""

    def test_paginates_until_short_page(self):
        # page1 full (100), page2 partial (3). One of page1 is a PR object.
        page1 = [{"number": i, "title": "t", "state": "open",
                  "body": "{}"} for i in range(1, 101)]
        page1.append({"number": 999, "title": "pr", "state": "open",
                      "pull_request": {"url": "x"}})
        page2 = [{"number": i, "title": "t", "state": "open",
                  "body": "{}"} for i in range(101, 104)]
        sd.gh_json = _GhJsonPager([page1, page2])
        out = sd.fetch_open_issues("o", "r")
        nums = {it["number"] for it in out}
        self.assertEqual(len(out), 103)          # 101 + 3, PR excluded
        self.assertNotIn(999, nums)              # PR object dropped

    def test_excludes_pull_requests(self):
        batch = [
            {"number": 1, "state": "open", "body": "{}"},
            {"number": 2, "state": "open", "pull_request": {"url": "x"}},
        ]
        sd.gh_json = lambda p: list(batch)
        out = sd.fetch_open_issues("o", "r")
        self.assertEqual([it["number"] for it in out], [1])

    def test_pagination_failure_fail_closed(self):
        def boom(path):
            import re
            page = re.search(r"[?&]page=(\d+)", path)
            page = int(page.group(1)) if page else 1
            if page == 2:
                raise RuntimeError("transport down")
            # page 1 returns a full batch so pagination continues to page 2
            return [{"number": i, "state": "open", "body": "{}"} for i in range(100)]
        sd.gh_json = boom
        with self.assertRaises(sd.SelfDiscoveryError):
            sd.fetch_open_issues("o", "r")

    def test_non_list_fail_closed(self):
        sd.gh_json = lambda p: {"unexpected": True}
        with self.assertRaises(sd.SelfDiscoveryError):
            sd.fetch_open_issues("o", "r")


class FetchRemoteMainShaTest(unittest.TestCase):
    """Correction 3: fresh remote-main SHA fetch (fail-closed)."""

    def test_returns_lowercased_sha(self):
        repo = {"default_branch": "main"}
        branch = {"commit": {"sha": "8A0F0B3C0A3CFFD710B449E3A77F26CA539CD61C"}}
        calls = {"n": 0}

        def fake(path):
            calls["n"] += 1
            if path == "repos/o/r":
                return repo
            if path.endswith("/branches/main"):
                return branch
            raise AssertionError("unexpected " + path)

        sd.gh_json = fake
        sha = sd.fetch_remote_main_sha("o", "r")
        self.assertEqual(sha, "8a0f0b3c0a3cffd710b449e3a77f26ca539cd61c")
        self.assertEqual(calls["n"], 2)

    def test_failure_fail_closed(self):
        sd.gh_json = lambda p: (_ for _ in ()).throw(RuntimeError("down"))
        with self.assertRaises(sd.SelfDiscoveryError):
            sd.fetch_remote_main_sha("o", "r")

    def test_malformed_sha_fail_closed(self):
        repo = {"default_branch": "main"}
        branch = {"commit": {"sha": "not-a-sha"}}
        sd.gh_json = lambda p: repo if p.endswith("/repos/o/r") else branch
        with self.assertRaises(sd.SelfDiscoveryError):
            sd.fetch_remote_main_sha("o", "r")


class ConfirmWinnerTest(unittest.TestCase):
    """Corrections 2 & 3: full claim-comment snapshot + remote-main race."""

    def _claim(self, remote_main_sha):
        return sd.prepare_claim("V3-EP02", remote_main_sha)

    def _comment_body(self, claim):
        return json.dumps({"huayan_claim": claim})

    def test_paginated_comments_full_snapshot(self):
        claim = self._claim("8a0f0b3c0a3cffd710b449e3a77f26ca539cd61c")
        # page1 full (100 filler non-claim comments) + page2 with the claim
        page1 = [{"body": "not a claim"} for _ in range(100)]
        page2 = [{"body": self._comment_body(claim)}]
        sd.gh_json = _GhJsonPager([page1, page2])
        sd.fetch_remote_main_sha = lambda o, r: claim["remote_main_sha"]
        winner_id = sd.confirm_winner("o", "r", 2285, claim)
        self.assertEqual(winner_id, claim["claim_id"])

    def test_roundtrip_winner(self):
        claim = self._claim("8a0f0b3c0a3cffd710b449e3a77f26ca539cd61c")
        sd.gh_json = lambda p: [{"body": self._comment_body(claim)}]
        sd.fetch_remote_main_sha = lambda o, r: claim["remote_main_sha"]
        self.assertEqual(
            sd.confirm_winner("o", "r", 2285, claim), claim["claim_id"])

    def test_remote_main_changed_fail_closed(self):
        # Claim was written against old main; main moved before reread.
        claim = self._claim("8a0f0b3c0a3cffd710b449e3a77f26ca539cd61c")
        sd.gh_json = lambda p: [{"body": self._comment_body(claim)}]
        sd.fetch_remote_main_sha = lambda o, r: "ffffffffffffffffffffffffffffffffffffffff"
        with self.assertRaises(sd.SelfDiscoveryError):
            sd.confirm_winner("o", "r", 2285, claim)

    def test_missing_claim_fail_closed(self):
        claim = self._claim("8a0f0b3c0a3cffd710b449e3a77f26ca539cd61c")
        sd.gh_json = lambda p: [{"body": "unrelated comment"}]
        sd.fetch_remote_main_sha = lambda o, r: claim["remote_main_sha"]
        with self.assertRaises(sd.SelfDiscoveryError):
            sd.confirm_winner("o", "r", 2285, claim)


class CollectDependencyNumbersTest(unittest.TestCase):
    """Correction 4: fail-closed dependency adapter schema/type handling."""

    def test_string_to_int_canonicalization(self):
        issues = [make_issue(1, make_block(
            dependencies={"issues": ["123", 124], "prs": ["456"]}))]
        i_set, p_set = sd._collect_dependency_numbers(issues)
        self.assertEqual(i_set, {123, 124})
        self.assertEqual(p_set, {456})

    def test_plain_open_issue_ignored(self):
        # #2305: an ordinary Open Issue WITHOUT a huayan_execution marker is NOT an
        # execution package -- it must be IGNORED for dependency collection (never
        # DoS the Ready Queue), not raise.
        plain = {"number": 1, "state": "open", "body": "no execution block here"}
        i_set, p_set = sd._collect_dependency_numbers([plain])
        self.assertEqual(i_set, set())
        self.assertEqual(p_set, set())

    def test_mixed_issues_collect_valid_only(self):
        # #2305: a valid execution package's dependencies are collected even when
        # ordinary Open Issues (no marker) coexist; the ordinary Issues are ignored.
        plain1 = {"number": 1, "state": "open", "body": "ordinary issue, no block"}
        plain2 = {"number": 2, "state": "open", "body": ""}
        valid = make_issue(3, make_block(
            dependencies={"issues": ["123", 124], "prs": ["456"]}))
        i_set, p_set = sd._collect_dependency_numbers([plain1, valid, plain2])
        self.assertEqual(i_set, {123, 124})
        self.assertEqual(p_set, {456})

    def test_malformed_marker_fail_closed(self):
        # #2305: an Issue that DOES carry a huayan_execution marker but is malformed
        # is fail-closed -- never silently skip a declared dependency, even though
        # plain Open Issues without a marker are ignored.
        import json
        malformed = {"number": 9, "state": "open",
                     "body": json.dumps({"huayan_execution": {
                         "schema_version": 1,
                         "kind": "execution-package",
                         "package_id": "EP-MALFORMED",
                         "dependencies": {"issues": ["not-an-int"], "prs": []}}})}
        with self.assertRaises(sd.SelfDiscoveryError):
            sd._collect_dependency_numbers([malformed])

    def test_bool_rejected(self):
        issues = [make_issue(1, make_block(dependencies={"issues": [True], "prs": []}))]
        with self.assertRaises(sd.SelfDiscoveryError):
            sd._collect_dependency_numbers(issues)

    def test_non_int_string_rejected(self):
        issues = [make_issue(1, make_block(
            dependencies={"issues": ["abc"], "prs": []}))]
        with self.assertRaises(sd.SelfDiscoveryError):
            sd._collect_dependency_numbers(issues)

    def test_type_mismatch_same_number_fail_closed(self):
        issues = [make_issue(1, make_block(
            dependencies={"issues": [7], "prs": [7]}))]
        with self.assertRaises(sd.SelfDiscoveryError):
            sd._collect_dependency_numbers(issues)

    def test_cross_issue_type_mismatch_fail_closed(self):
        a = make_issue(1, make_block(dependencies={"issues": [7], "prs": []}))
        b = make_issue(2, make_block(dependencies={"issues": [], "prs": [7]}))
        with self.assertRaises(sd.SelfDiscoveryError):
            sd._collect_dependency_numbers([a, b])


# ---------------------------------------------------------------------------
# #2305 V3-FINAL: actual mutation boundary FRESH gate (exactly-once).  The branch/
# PR create gates must re-fetch live GitHub facts + re-read the machine-state/v1
# immediately before mutation -- never reuse the entry snapshot as authority.
# ---------------------------------------------------------------------------
class FreshMutationGateTest(unittest.TestCase):
    ISSUE = 2305
    ROUTE = "governance.agent-assets"
    PKG = "V3-FINAL-2305"
    WG = "AI-V3-FINAL-MAIN-MUTATION-ONCE-01"
    BRANCH = "chore/agent-assets-2305"
    MAIN = "bea0612452058384d1127d5bcc848043b84b2175"

    def _machine_body(self):
        """An Issue body carrying a valid canonical machine-state/v1 record."""
        import json as _json
        rec = sd.build_machine_state_record(
            self.ISSUE, self.WG, self.ROUTE, self.BRANCH, self.MAIN,
            1, 1, scope_identity="issue-%d:in-scope-v1" % self.ISSUE,
            dod_identity="issue-%d:dod-v1" % self.ISSUE)
        block = sd.serialize_machine_state_record(rec)
        # Wrap into an issue-shaped body (huayan_execution + machine-state).
        ms = _json.loads(block.split("```json\n", 1)[1].rsplit("\n```", 1)[0])
        return _json.dumps({"huayan_execution": {
            "schema_version": 1, "kind": "execution-package",
            "package_id": self.PKG, "state": "ready", "priority": "P0",
            "queue_order": 0, "executor_profile": "local-senior-dev",
            "route": self.ROUTE, "work_goal_id": self.WG,
            "dependencies": {"issues": [], "prs": []}}}) + "\n\n" + block + "\n"

    def _patch(self, branch_list, open_prs):
        from unittest import mock
        p1 = mock.patch.object(sd, "fetch_branch_list", return_value=branch_list)
        p2 = mock.patch.object(
            sd, "fetch_open_prs_for_branch", return_value=open_prs)
        p3 = mock.patch.object(sd, "gh_json",
                               return_value={"body": self._machine_body()})
        p1.start(); p2.start(); p3.start()
        self.addCleanup(p1.stop); self.addCleanup(p2.stop); self.addCleanup(p3.stop)

    def test_fresh_branch_allow_when_absent(self):
        # Branch absent in FRESH facts -> first branch ALLOW (exactly-once).
        self._patch(branch_list=(), open_prs=())
        res = sd.fresh_mutation_gate("o", "r", self.ISSUE, self.WG, self.ROUTE,
                                     self.BRANCH, sd.ACTION_CREATE_BRANCH,
                                     target_branch=self.BRANCH)
        self.assertTrue(res["decision"].ok)
        self.assertEqual(res["decision"].code, GATE_OK)

    def test_fresh_branch_block_when_exists(self):
        # Branch appeared in FRESH facts (even if entry snapshot was empty) ->
        # replacement BLOCK, never a second create.
        self._patch(branch_list=(self.BRANCH,), open_prs=())
        res = sd.fresh_mutation_gate("o", "r", self.ISSUE, self.WG, self.ROUTE,
                                     self.BRANCH, sd.ACTION_CREATE_BRANCH,
                                     target_branch=self.BRANCH)
        self.assertFalse(res["decision"].ok)
        self.assertIn("GATE", res["decision"].code)

    def test_fresh_pr_allow_when_branch_exists_no_open_pr(self):
        self._patch(branch_list=(self.BRANCH,), open_prs=())
        res = sd.fresh_mutation_gate("o", "r", self.ISSUE, self.WG, self.ROUTE,
                                     self.BRANCH, sd.ACTION_CREATE_PR,
                                     target_branch=self.BRANCH)
        self.assertTrue(res["decision"].ok)
        self.assertEqual(res["decision"].code, GATE_OK)

    def test_fresh_pr_reuse_when_open_pr_exists(self):
        # An open PR already exists in FRESH facts -> REUSE, never re-create.
        self._patch(branch_list=(self.BRANCH,), open_prs=[{"number": 99, "title": "t"}])
        res = sd.fresh_mutation_gate("o", "r", self.ISSUE, self.WG, self.ROUTE,
                                     self.BRANCH, sd.ACTION_CREATE_PR,
                                     target_branch=self.BRANCH)
        self.assertFalse(res["decision"].ok)

    def test_fresh_branch_pr_absent_fail_closed(self):
        # Fresh facts fetch failure -> SelfDiscoveryError, ZERO mutation.
        from unittest import mock
        p = mock.patch.object(
            sd, "fetch_branch_list",
            side_effect=sd.SelfDiscoveryError("down"))
        p.start(); self.addCleanup(p.stop)
        with self.assertRaises(sd.SelfDiscoveryError):
            sd.fresh_mutation_gate("o", "r", self.ISSUE, self.WG, self.ROUTE,
                                   self.BRANCH, sd.ACTION_CREATE_BRANCH,
                                   target_branch=self.BRANCH)


# ---------------------------------------------------------------------------
# #2299 Execution bridge: fresh-task first branch/PR exactly-once + replacement
# BLOCK + Risk-Proportional Validation.  Frozen matrix subset (cases 3/4/5 + RPV).
# ---------------------------------------------------------------------------
class ExecutionBridgeTest(unittest.TestCase):
    ISSUE = 2299
    ROUTE = "governance.agent-assets"
    PKG = "PKG-2299"

    def test_canonical_branch_deterministic(self):
        b1 = sd.derive_canonical_branch(self.ISSUE, self.PKG, self.ROUTE)
        b2 = sd.derive_canonical_branch(self.ISSUE, self.PKG, self.ROUTE)
        self.assertEqual(b1, b2)
        self.assertEqual(b1, "chore/agent-assets-2299")

    def test_fresh_first_branch_allow(self):
        # Case 4: fresh task first branch ALLOW (exactly-once canonical).
        d = sd.evaluate_execution_branch(
            self.ISSUE, self.PKG, route=self.ROUTE,
            target_branch="chore/agent-assets-2299", existing_branches=())
        self.assertTrue(d.ok)
        self.assertEqual(d.code, GATE_OK)

    def test_replacement_branch_block(self):
        # Case 5: a replacement branch name BLOCKs (GATE121).
        d = sd.evaluate_execution_branch(
            self.ISSUE, self.PKG, route=self.ROUTE,
            target_branch="feat/something-else-2299", existing_branches=())
        self.assertFalse(d.ok)
        self.assertEqual(d.code, "GATE121")

    def test_second_branch_block_exactly_once(self):
        # Case 5/4: canonical branch already exists -> replacement BLOCK.
        d = sd.evaluate_execution_branch(
            self.ISSUE, self.PKG, route=self.ROUTE,
            target_branch="chore/agent-assets-2299",
            existing_branches=["chore/agent-assets-2299"])
        self.assertFalse(d.ok)
        self.assertEqual(d.code, "GATE121")

    def test_correction_reuses_active_branch(self):
        # Correction (active branch set) only reuses the active branch.
        d = sd.evaluate_execution_branch(
            self.ISSUE, self.PKG, route=self.ROUTE,
            target_branch="chore/agent-assets-2299", active_branch="chore/agent-assets-2299")
        self.assertTrue(d.ok)
        d_bad = sd.evaluate_execution_branch(
            self.ISSUE, self.PKG, route=self.ROUTE,
            target_branch="chore/agent-assets-2299",
            active_branch="chore/other-2299")
        self.assertFalse(d_bad.ok)
        self.assertEqual(d_bad.code, "GATE121")

    def test_fresh_first_pr_allow(self):
        # Case 3: fresh task first PR ALLOW (exactly-once canonical; branch exists).
        d = sd.evaluate_execution_pr(
            self.ISSUE, self.PKG, route=self.ROUTE,
            target_branch="chore/agent-assets-2299",
            open_prs_for_canonical=0,
            existing_branches=["chore/agent-assets-2299"])
        self.assertTrue(d.ok)
        self.assertEqual(d.code, GATE_OK)

    def test_replacement_pr_block(self):
        # Case 5: PR for a non-canonical branch BLOCKs (GATE122).
        d = sd.evaluate_execution_pr(
            self.ISSUE, self.PKG, route=self.ROUTE,
            target_branch="feat/something-else-2299",
            open_prs_for_canonical=0,
            existing_branches=["chore/agent-assets-2299"])
        self.assertFalse(d.ok)
        self.assertEqual(d.code, "GATE122")

    def test_second_pr_block_exactly_once(self):
        # Case 5/3: a PR already open for canonical -> replacement BLOCK.
        d = sd.evaluate_execution_pr(
            self.ISSUE, self.PKG, route=self.ROUTE,
            target_branch="chore/agent-assets-2299",
            open_prs_for_canonical=1,
            existing_branches=["chore/agent-assets-2299"])
        self.assertFalse(d.ok)
        self.assertEqual(d.code, "GATE122")

    def test_bridge_builds_machine_state(self):
        reg = json.load(open(os.path.join(ROOT, "..", "..", ".agents", "registry.json"),
                             encoding="utf-8"))
        ctx = sd.bridge_claim_to_execution(
            self.ISSUE, self.PKG, route=self.ROUTE, registry=reg,
            existing_branches=["chore/agent-assets-2299"])
        self.assertEqual(ctx["canonical_branch"], "chore/agent-assets-2299")
        self.assertIn("machine_state_v1", ctx)

    # --- C1: real registry.json is a LIST of route objects ---
    def test_c1_real_registry_list_shape(self):
        reg = json.load(open(os.path.join(ROOT, "..", "..", ".agents", "registry.json"),
                             encoding="utf-8"))
        self.assertIsInstance(reg["task_routes"], list)
        self.assertEqual(
            sd._route_validation_profile(self.ROUTE, registry=reg), "governance")

    def test_c1_missing_route_fail_closed(self):
        reg = json.load(open(os.path.join(ROOT, "..", "..", ".agents", "registry.json"),
                             encoding="utf-8"))
        self.assertIsNone(
            sd._route_validation_profile("no.such.route", registry=reg))

    def test_c1_duplicate_route_fail_closed(self):
        # Duplicate id in task_routes -> ambiguous -> fail-closed (None).
        dup = {"task_routes": [
            {"id": self.ROUTE, "validation_profile": "governance"},
            {"id": self.ROUTE, "validation_profile": "governance"},
        ]}
        self.assertIsNone(sd._route_validation_profile(self.ROUTE, registry=dup))

    def test_c1_invalid_blank_profile_fail_closed(self):
        bad = {"task_routes": [
            {"id": self.ROUTE, "validation_profile": ""},
        ]}
        self.assertIsNone(sd._route_validation_profile(self.ROUTE, registry=bad))

    # --- C2/C4: GitHub Issue carrier with fake transport (injected) ---
    def _fake_carrier(self, store):
        # store: dict that records written body; read returns it.
        def _write(owner, repo, issue, body):
            store["body"] = body
            return {"ok": True}
        def _read(owner, repo, issue):
            return store.get("body", "")
        return sd.MachineStateGitHubCarrier(
            "skawu", "huayan", self.ISSUE, read_issue=_read, write_issue=_write)

    def test_c2_github_carrier_write_readback(self):
        reg = json.load(open(os.path.join(ROOT, "..", "..", ".agents", "registry.json"),
                             encoding="utf-8"))
        store = {}
        carrier = self._fake_carrier(store)
        ctx = sd.bridge_claim_to_execution(
            self.ISSUE, self.PKG, route=self.ROUTE, registry=reg,
            carrier=carrier, work_goal_id="WG", current_round=1, max_rounds=2,
            scope_identity="issue-2299:in-scope-v1", dod_identity="issue-2299:dod-v1")
        # Record was written to the GitHub carrier (not a local file).
        self.assertIn("<!-- machine-state/v1 -->", store["body"])
        # It was read back, parsed and identity-verified.
        self.assertIsNotNone(ctx["machine_state_record"])
        self.assertEqual(ctx["machine_state_record"]["carrier_issue"], self.ISSUE)
        self.assertEqual(ctx["machine_state_record"]["work_goal_id"], "WG")

    def test_c2_carrier_transport_failure_fail_closed(self):
        def _boom(owner, repo, issue, body=None):
            raise RuntimeError("transport down")
        reg = json.load(open(os.path.join(ROOT, "..", "..", ".agents", "registry.json"),
                             encoding="utf-8"))
        carrier = sd.MachineStateGitHubCarrier(
            "skawu", "huayan", self.ISSUE, read_issue=_boom, write_issue=_boom)
        with self.assertRaises(sd.SelfDiscoveryError):
            sd.bridge_claim_to_execution(
                self.ISSUE, self.PKG, route=self.ROUTE, registry=reg, carrier=carrier)

    # --- C3: PR exactly-once gated on live branch existence ---
    def test_c3_branch_absent_pr_block(self):
        # Canonical branch not in live remote -> first PR BLOCK.
        d = sd.evaluate_execution_pr(
            self.ISSUE, self.PKG, route=self.ROUTE,
            target_branch="chore/agent-assets-2299",
            open_prs_for_canonical=0, existing_branches=())
        self.assertFalse(d.ok)
        self.assertEqual(d.code, "GATE122")

    def test_c3_branch_exists_no_pr_pr_allow(self):
        # Branch exists in live remote + no open PR -> first PR ALLOW.
        d = sd.evaluate_execution_pr(
            self.ISSUE, self.PKG, route=self.ROUTE,
            target_branch="chore/agent-assets-2299",
            open_prs_for_canonical=0,
            existing_branches=["chore/agent-assets-2299"])
        self.assertTrue(d.ok)
        self.assertEqual(d.code, GATE_OK)

    def test_c3_existing_pr_reuse_no_create(self):
        # An open PR for canonical -> reuse existing, never re-create (BLOCK).
        d = sd.evaluate_execution_pr(
            self.ISSUE, self.PKG, route=self.ROUTE,
            target_branch="chore/agent-assets-2299",
            open_prs_for_canonical=1,
            existing_branches=["chore/agent-assets-2299"])
        self.assertFalse(d.ok)
        self.assertEqual(d.code, "GATE122")

    def test_c3_replacement_pr_block(self):
        # A second/other branch PR -> replacement BLOCK.
        d = sd.evaluate_execution_pr(
            self.ISSUE, self.PKG, route=self.ROUTE,
            target_branch="feat/other-2299",
            open_prs_for_canonical=0,
            existing_branches=["chore/agent-assets-2299"])
        self.assertFalse(d.ok)
        self.assertEqual(d.code, "GATE122")

    # --- C4: full pagination of branch / open-PR snapshots (fake transport) ---
    def test_c4_branch_list_pagination(self):
        # Page 1 saturated (>= per_page) so pagination must continue to page 2.
        page1 = [{"name": "b%d" % i} for i in range(100)]
        page1.append({"name": "chore/agent-assets-2299"})
        pages = {1: page1, 2: [{"name": "extra"}]}  # page2 < per_page -> stop
        calls = {"n": 0}
        def _fake_gh(*args):
            calls["n"] += 1
            return pages.get(calls["n"], [])
        orig = sd.gh_json
        sd.gh_json = _fake_gh
        try:
            names = sd.fetch_branch_list("o", "r")
        finally:
            sd.gh_json = orig
        self.assertIn("chore/agent-assets-2299", names)
        self.assertGreaterEqual(len(names), 102)
        self.assertEqual(calls["n"], 2)  # verified more than one page fetched

    def test_c4_open_pr_pagination(self):
        page1 = [{"head": {"ref": "other"}, "number": 11}] + [
            {"head": {"ref": "x"}, "number": i} for i in range(100)]
        pages = {
            1: page1,  # saturated -> continue
            2: [{"head": {"ref": "chore/agent-assets-2299"}, "number": 2300},
                {"head": {"ref": "chore/agent-assets-2299"}, "number": 7}],
            3: [],
        }
        calls = {"n": 0}
        def _fake_gh(*args):
            calls["n"] += 1
            return pages.get(calls["n"], [])
        orig = sd.gh_json
        sd.gh_json = _fake_gh
        try:
            prs = sd.fetch_open_prs_for_branch("o", "r", "chore/agent-assets-2299")
        finally:
            sd.gh_json = orig
        self.assertEqual(sorted(prs), [7, 2300])
        self.assertEqual(calls["n"], 2)  # page1 saturated + page2 last (<per_page)

    # --- P1: real GitHub write channel signature (gh api -X PATCH -f body=) ---
    def test_p1_default_write_uses_real_gh_signature(self):
        calls = []
        orig = sd.gh_json
        def _fake_gh(*args):
            calls.append(args)
            return {"body": "written"}
        sd.gh_json = _fake_gh
        try:
            carrier = sd.MachineStateGitHubCarrier("o", "r", 1)
            carrier._default_write("o", "r", 1, "BODY")
        finally:
            sd.gh_json = orig
        self.assertEqual(calls[0][0],
                         "repos/o/r/issues/1")
        self.assertEqual(calls[0][1], "-X")
        self.assertEqual(calls[0][2], "PATCH")
        self.assertEqual(calls[0][3], "-f")
        self.assertTrue(calls[0][4].startswith("body="))

    # --- P3: GitHub-verified record drives the branch/PR gates ---
    def _verified_record(self, **overrides):
        import dataclasses
        rec = sd.build_machine_state_record(
            self.ISSUE, "WG", self.ROUTE, "chore/agent-assets-2299",
            head_sha="abc", current_round=1, max_rounds=2,
            scope_identity="issue-2299:in-scope-v1",
            dod_identity="issue-2299:dod-v1", active_pr=None,
            active_branch=None)  # fresh task: no active branch until created
        return rec

    def test_p3_verified_record_drives_branch_gate(self):
        rec = self._verified_record()
        d = sd.evaluate_execution_branch(
            self.ISSUE, self.PKG, route=self.ROUTE,
            target_branch="chore/agent-assets-2299",
            existing_branches=(), verified_record=rec)
        self.assertTrue(d.ok)
        self.assertEqual(d.code, GATE_OK)

    def test_p3_verified_record_drives_pr_gate_branch_absent(self):
        # Branch absent in live remote -> first PR BLOCK via verified record.
        rec = self._verified_record()
        d = sd.evaluate_execution_pr(
            self.ISSUE, self.PKG, route=self.ROUTE,
            target_branch="chore/agent-assets-2299",
            open_prs_for_canonical=0, existing_branches=(), verified_record=rec)
        self.assertFalse(d.ok)
        self.assertEqual(d.code, "GATE122")

    def test_p3_verified_record_drives_pr_gate_branch_exists(self):
        # Branch exists + no open PR -> first PR ALLOW via verified record (P2).
        rec = self._verified_record()
        d = sd.evaluate_execution_pr(
            self.ISSUE, self.PKG, route=self.ROUTE,
            target_branch="chore/agent-assets-2299",
            open_prs_for_canonical=0,
            existing_branches=["chore/agent-assets-2299"], verified_record=rec)
        self.assertTrue(d.ok)
        self.assertEqual(d.code, GATE_OK)

    def test_p3_verified_record_drives_pr_gate_existing_pr_reuse(self):
        # Existing open PR -> reuse (BLOCK re-create) via verified record.
        rec = self._verified_record()
        d = sd.evaluate_execution_pr(
            self.ISSUE, self.PKG, route=self.ROUTE,
            target_branch="chore/agent-assets-2299",
            open_prs_for_canonical=1,
            existing_branches=["chore/agent-assets-2299"], verified_record=rec)
        self.assertFalse(d.ok)
        self.assertEqual(d.code, "GATE122")

    # --- F1: verified MachineStateRecord OBJECT continuity through bridge->CLI ---
    def test_f1_bridge_exposes_verified_object(self):
        reg = json.load(open(os.path.join(ROOT, "..", "..", ".agents", "registry.json"),
                             encoding="utf-8"))
        store = {"body": ""}
        carrier = self._fake_carrier(store)
        ctx = sd.bridge_claim_to_execution(
            self.ISSUE, self.PKG, route=self.ROUTE, registry=reg,
            carrier=carrier, work_goal_id="PKG-1", current_round=1, max_rounds=3,
            scope_identity="s", dod_identity="d")
        # ctx["verified_record"] is the OBJECT (has attributes), not a dict.
        v = ctx["verified_record"]
        self.assertTrue(hasattr(v, "active_branch"))
        self.assertEqual(v.work_goal_id, "PKG-1")
        # The gate consumes the object directly (no AttributeError).
        d = sd.evaluate_execution_branch(
            self.ISSUE, self.PKG, route=self.ROUTE,
            target_branch="chore/agent-assets-2299",
            existing_branches=[], verified_record=v)
        self.assertTrue(d.ok)

    # --- F2: Issue body preserved + exactly one machine-state/v1 block ---
    def test_f2_upsert_preserves_issue_body(self):
        original = (
            "## Goal\n\n"
            '{"huayan_execution": {"schema_version": 1, "kind": "execution-package", '
            '"package_id": "EP-1", "state": "ready", "priority": "P1", "queue_order": 1, '
            '"executor_profile": "local-senior-dev", "route": "governance.agent-assets", '
            '"dependencies": {"issues": [], "prs": []}, "base_policy": "remote-main-at-claim", '
            '"owner_gate": "not-required", "max_rounds": 3, "planned_exit": "completed", '
            '"ordered_children": [1]}}\n\n## Scope / Acceptance\n'
        )
        reg = json.load(open(os.path.join(ROOT, "..", "..", ".agents", "registry.json"),
                             encoding="utf-8"))
        store = {"body": original}
        carrier = self._fake_carrier(store)
        ctx = sd.bridge_claim_to_execution(
            self.ISSUE, self.PKG, route=self.ROUTE, registry=reg,
            carrier=carrier, work_goal_id="EP-1", current_round=1, max_rounds=3,
            scope_identity="s", dod_identity="d")
        merged = store["body"]
        # Original prose preserved verbatim.
        self.assertIn('"huayan_execution"', merged)
        self.assertIn("## Scope / Acceptance", merged)
        # Exactly one machine-state/v1 block.
        self.assertEqual(merged.count("<!-- machine-state/v1 -->"), 1)

    # --- F3: selected package identity flows through resolver candidate ---
    def test_f3_candidate_carries_identity_and_max_rounds(self):
        issue = make_issue(1234, make_block(max_rounds=3, package_id="EP-1234"))
        res = ec.resolve([issue], sample_registry())
        cand = res["candidates"][0]
        self.assertEqual(cand["package_id"], "EP-1234")
        self.assertEqual(cand["work_goal_id"], "EP-1234")
        self.assertEqual(cand["max_rounds"], 3)


class RiskProportionalValidationTest(unittest.TestCase):
    def test_same_head_same_env_reuse(self):
        # F10: same-head + same-env -> reuse.
        sel = sd.select_rpv_validation("scope", "abc123", "abc123",
                                       last_env="local", current_env="local")
        self.assertEqual(sel["__mode__"], "reuse")

    def test_same_head_diff_env_not_reuse(self):
        # F10: same head but different env -> NOT reuse (precise/correction).
        sel = sd.select_rpv_validation("scope", "abc123", "abc123",
                                       last_env="local", current_env="ci")
        self.assertNotEqual(sel["__mode__"], "reuse")

    def test_precise_rerun_on_changed_surface(self):
        sel = sd.select_rpv_validation(
            "scope", "old", "new", changed_surfaces=["runtime_gate.py"])
        self.assertEqual(sel["__mode__"], "precise")
        self.assertEqual(sel["surfaces"], ["runtime_gate.py"])

    def test_risk_trigger_forces_full(self):
        # F9/F10: only an explicit risk trigger expands to full relevant suite.
        sel = sd.select_rpv_validation(
            "scope", "old", "new", risk_triggers={"governance-core"})
        self.assertEqual(sel["__mode__"], "full")

    def test_no_current_head_fail_closed_full(self):
        sel = sd.select_rpv_validation("scope", "old", None)
        self.assertEqual(sel["__mode__"], "full")


if __name__ == "__main__":
    unittest.main()
