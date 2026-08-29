"""Focused tests for the Self-discovery Mode adapter + GitHub Ready Queue fetch.

V3-AT03 (#2277): dependency-fact key canonicalization, explicit GitHub facts
(closed Issue / merged PR satisfy, open/missing/inaccessible fail-closed), mode
detection (explicit / self-discovery / intake-only), clean exit, and
winner-gated claim enforcement.
"""
from __future__ import annotations

import sys
import types
import importlib
import json
import os
import subprocess
import unittest
from unittest import mock
from datetime import datetime, timedelta, timezone
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import check_execution_contract as ec   # resolver core (#2275)
import self_discovery as sd
from agent_governance.runtime_gate import GATE_OK
from agent_governance import carriers as _carriers_mod
from agent_governance import ready_admission
from agent_governance.carriers import CarrierKind, CarrierPresence
from agent_governance.resolver import Decision, Resolution
from agent_governance.transaction import (
    TxnCode, TxnRequest, WRITER_DEVELOPER, WRITER_OWNER, run_transaction,
)

# Exposed as ``sd.carriers`` so the V3 oracles read the same markers the
# production resolver does (single source of truth for carrier markers).
sd.carriers = _carriers_mod

#: Frozen FRESH_EXECUTION resolution used by the V3-AT04 resume-loop oracles.
_FRESH_RESOLUTION = Resolution(
    decision=Decision.FRESH_EXECUTION,
    reason="oracle: fresh execution",
    side_effects={"may_claim": True, "may_branch": True,
                  "may_mutate_source": True},
    observed_at="2026-01-01T00:00:00+00:00",
)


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
    # #2305 C1: a real execution package carries the canonical HTML marker
    # ``<!-- huayan-execution:v1 -->`` wrapping the fenced JSON block.  Package
    # presence is decided by that marker, never a loose JSON-key substring.
    return {"number": number, "title": "task %d" % number, "state": "open",
            "body": (sd.CANONICAL_EXECUTION_MARKER + "\n```json\n"
                     + json.dumps({"huayan_execution": block}) + "\n```\n")}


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

    def setUp(self):
        self._saved = sd.gh_json

    def tearDown(self):
        sd.gh_json = self._saved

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

    def setUp(self):
        # Restore transport mocks after each test to avoid cross-test pollution
        # (pre-existing bug: FetchRemoteMainShaTest failed in full-suite runs
        # because this class leaked sd.fetch_remote_main_sha / sd.gh_json).
        self._saved = (sd.gh_json, sd.fetch_remote_main_sha)

    def tearDown(self):
        sd.gh_json, sd.fetch_remote_main_sha = self._saved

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


class ClaimFailureTypingTest(unittest.TestCase):
    """#2305 F3: lost-race and base-fact/transport failures are TYPED.

    Only a DETERMINISTIC arbitration loss (``LostArbitrationError``) may let a
    loser ``continue next Ready``; remote-main moved / read-back / transport
    failures remain generic ``SelfDiscoveryError`` (fail-closed; never continue
    a stale Ready snapshot)."""

    def _claim(self, sha, agent_id="agent-aaa"):
        return sd.prepare_claim("EP-1", sha, agent_id=agent_id)

    def _comment_body(self, claim):
        return json.dumps({"huayan_claim": claim})

    def setUp(self):
        # Restore transport mocks to avoid cross-test pollution.
        self._saved = (sd.gh_json, sd.fetch_remote_main_sha)

    def tearDown(self):
        sd.gh_json, sd.fetch_remote_main_sha = self._saved

    def test_remote_main_moved_is_not_lost_arbitration(self):
        # remote-main moved between claim write and reread -> generic
        # SelfDiscoveryError (NOT a recoverable LostArbitrationError).
        claim = self._claim("8a0f0b3c0a3cffd710b449e3a77f26ca539cd61c")
        sd.gh_json = lambda p: [{"body": self._comment_body(claim)}]
        sd.fetch_remote_main_sha = lambda o, r: "f" * 40
        with self.assertRaises(sd.SelfDiscoveryError):
            sd.confirm_winner("o", "r", 2285, claim)

    def test_roundtrip_transport_failure_is_not_lost_arbitration(self):
        # GitHub read-back/transport failure (claim not found) -> generic
        # SelfDiscoveryError, never a recoverable LostArbitrationError.
        claim = self._claim("8a0f0b3c0a3cffd710b449e3a77f26ca539cd61c")
        sd.gh_json = lambda p: [{"body": "unrelated comment"}]
        sd.fetch_remote_main_sha = lambda o, r: claim["remote_main_sha"]
        with self.assertRaises(sd.SelfDiscoveryError):
            sd.confirm_winner("o", "r", 2285, claim)

    def test_deterministic_arbitration_loss_is_lost_arbitration(self):
        # Another agent's EARLIER claim wins -> LostArbitrationError (the only
        # recoverable failure the loser may continue from).  The earlier claim is
        # kept ACTIVE (lease in the future) but claimed_at is strictly earlier.
        import copy
        mine = self._claim("8a0f0b3c0a3cffd710b449e3a77f26ca539cd61c")
        earlier = sd.prepare_claim("EP-1", "8a0f0b3c0a3cffd710b449e3a77f26ca539cd61c",
                                   agent_id="agent-bbb", lease_hours=2)
        now = datetime.now(timezone.utc)
        earlier_early = copy.deepcopy(earlier)
        earlier_early["claimed_at"] = (now - timedelta(hours=1)).isoformat()
        earlier_early["lease_until"] = (now + timedelta(hours=1)).isoformat()
        sd.gh_json = lambda p: [{"body": self._comment_body(mine)},
                                {"body": self._comment_body(earlier_early)}]
        sd.fetch_remote_main_sha = lambda o, r: mine["remote_main_sha"]
        with self.assertRaises(sd.LostArbitrationError):
            sd.confirm_winner("o", "r", 2285, mine)


class AgentInstanceIdentityTest(unittest.TestCase):
    """#2305 C2.1 (Owner Amendment 5423770142): Agent-instance identity.

    ``agent_id`` must identify an Agent INSTANCE (never a role-only executor
    profile such as ``local-senior-dev``); otherwise every high-level agent would
    claim as the same instance and could resume another's work.
    """

    def test_explicit_env_override(self):
        self.assertEqual(
            sd.resolve_agent_instance_id(env={"HUAYAN_AGENT_ID": "my-host-7"}),
            "my-host-7")

    def test_missing_env_fail_closed_no_shared_fallback(self):
        # F1 oracle: same-host + same-repo two agents WITHOUT explicit instance
        # IDs must BOTH fail closed (never enter Claim with the same fallback
        # identity).  host+repo is diagnostic only, never a concurrency-lock id.
        for env in ({}, None, {"HUAYAN_AGENT_ID": "   "}):
            with self.assertRaises(sd.SelfDiscoveryError):
                sd.resolve_agent_instance_id(env=env)

    def test_distinct_explicit_ids_split(self):
        # F1 oracle: configuring different explicit IDs lets same-host+same-repo
        # agents correctly split (distinguishable instances).
        a = sd.resolve_agent_instance_id(env={"HUAYAN_AGENT_ID": "agent-A"})
        b = sd.resolve_agent_instance_id(env={"HUAYAN_AGENT_ID": "agent-B"})
        self.assertNotEqual(a, b)
        self.assertEqual(a, "agent-A")
        self.assertEqual(b, "agent-B")

    def test_diagnostic_origin_not_a_claim_identity(self):
        # F1: host+repo is surfaced only as diagnostic info, never an identity.
        origin = sd.diagnostic_origin(host="box-a", repo_path="f:/ws/huayan")
        self.assertIn("host=", origin)
        self.assertIn("repo=", origin)
        # Two distinct hosts produce distinct diagnostic origin, but neither is a
        # claim identity (resolve_agent_instance_id never uses host/repo).
        self.assertNotEqual(
            sd.diagnostic_origin(host="box-a", repo_path="f:/ws/huayan"),
            sd.diagnostic_origin(host="box-b", repo_path="f:/ws/huayan"))

    def test_role_only_profile_fail_closed(self):
        # A role-only executor profile must never become an instance identity.
        with self.assertRaises(sd.SelfDiscoveryError):
            sd.resolve_agent_instance_id(env={"HUAYAN_AGENT_ID": "local-senior-dev"})

    def test_empty_override_fail_closed(self):
        with self.assertRaises(sd.SelfDiscoveryError):
            sd.validate_agent_instance_id("   ")

    def test_validate_rejects_role_profile(self):
        with self.assertRaises(sd.SelfDiscoveryError):
            sd.validate_agent_instance_id("local-assistant")


class ClaimOccupancyTest(unittest.TestCase):
    """#2305 C2.2 (Owner Amendment 5423770142): multi-Agent Claim Occupancy."""

    SHA = "8a0f0b3c0a3cffd710b449e3a77f26ca539cd61c"

    def _claim(self, agent_id, package_id="EP-1", lease_hours=2):
        return sd.prepare_claim(package_id, self.SHA, agent_id=agent_id,
                                lease_hours=lease_hours)

    def test_no_claims_free(self):
        self.assertEqual(sd.claim_occupancy([], "agent-aaa", "EP-1"), "free")

    def test_own_active_claim_resume(self):
        c = self._claim("agent-aaa")
        # The winner is the current agent -> own (RESUME, no second claim).
        self.assertEqual(sd.claim_occupancy([c], "agent-aaa", "EP-1"), "own")

    def test_other_active_claim_skip(self):
        c = self._claim("agent-bbb")
        # Active winner belongs to another instance -> claimed-by-other.
        self.assertEqual(sd.claim_occupancy([c], "agent-aaa", "EP-1"), "other")

    def test_expired_lease_reclaimable(self):
        # A normally-leased claim that has since EXPIRED becomes reclaimable by
        # a new executor (Owner Amendment C2.2: lease expiry -> reclaimable).
        c = sd.prepare_claim("EP-1", self.SHA, agent_id="agent-bbb", lease_hours=2)
        now = datetime.now(timezone.utc) + timedelta(hours=3)
        self.assertEqual(sd.claim_occupancy([c], "agent-aaa", "EP-1", now=now),
                         "reclaimable")

    def test_malformed_claim_not_a_lock(self):
        # A malformed claim comment is never a valid lock -> free.
        bad = {"agent_id": "agent-bbb"}  # missing required fields
        self.assertEqual(sd.claim_occupancy([bad], "agent-aaa", "EP-1"), "free")

    def test_foreign_package_claim_does_not_erase_active_lock(self):
        # F2 oracle: the expected package's legitimate active lock + a
        # foreign-package legitimate claim coexist -> the active lock STILL
        # holds (never returns free just because a foreign claim is present).
        own_active = self._claim("agent-aaa", package_id="EP-1")  # expected pkg
        foreign = self._claim("agent-zzz", package_id="EP-OTHER")  # foreign pkg
        self.assertEqual(sd.claim_occupancy([foreign, own_active], "agent-aaa",
                                            "EP-1"),
                         "own")

    def test_expected_package_lock_facts_unreliable_fail_closed(self):
        # F2: if the expected package has claim comments but its lock facts
        # cannot be reliably determined, it must NOT return free.
        claim = {"huayan_claim": {
            "schema_version": 1, "claim_id": "c1", "agent_id": "agent-bbb",
            "package_id": "EP-1", "claimed_at": "not-a-time",
            "lease_until": "also-not-a-time",
            "remote_main_sha": self.SHA, "round": 1}}
        with self.assertRaises(sd.SelfDiscoveryError):
            sd.claim_occupancy([claim], "agent-aaa", "EP-1")

    def test_foreign_only_claims_yield_free(self):
        # Foreign-package claims alone never lock the expected package.
        foreign = self._claim("agent-zzz", package_id="EP-OTHER")
        self.assertEqual(sd.claim_occupancy([foreign], "agent-aaa", "EP-1"),
                         "free")

    def test_two_ready_two_agents_select_distinct(self):
        # #2305 C2 acceptance: Agent-B skips Ready-1 (claimed by Agent-A) and
        # selects Ready-2.  Simulates the production multi-candidate loop.
        ready1 = make_issue(1, make_block(state="ready", priority="P1",
                                          package_id="EP-1"))
        ready2 = make_issue(2, make_block(state="ready", priority="P2",
                                          package_id="EP-2"))
        # Agent-A already claimed Ready-1.
        claimed_by_a = self._claim("agent-aaa", package_id="EP-1")
        seen = []
        # Replay the occupancy loop from main() for Agent-B.
        for cand in ec.resolve([ready1, ready2], sample_registry())["candidates"]:
            if cand["issue"] == 1:
                status = sd.claim_occupancy([claimed_by_a], "agent-bbb", "EP-1")
                if status == "other":
                    seen.append(("skip", cand["issue"]))
                    continue
            if cand["issue"] == 2:
                status = sd.claim_occupancy([], "agent-bbb", "EP-2")
                self.assertEqual(status, "free")
                seen.append(("claim", cand["issue"]))
                break
        self.assertEqual(seen, [("skip", 1), ("claim", 2)])


def _carrier_block(marker, envelope, payload):
    return "%s\n```json\n%s\n```" % (
        marker, json.dumps({envelope: payload}, indent=2))


def _owner_block(state="ready", **overrides):
    payload = {
        "schema_version": 1, "kind": "execution-package",
        "package_id": "EP-5", "work_goal_id": "EP-5", "state": state,
        "priority": "P0", "queue_order": 1,
        "executor_profile": "local-senior-dev",
        "route": "governance.agent-assets",
        "dependencies": {"issues": [], "prs": []},
        "base_policy": "remote-main-at-claim", "owner_gate": "approved",
        "max_rounds": 1, "planned_exit": "completed",
    }
    payload.update(overrides)
    return _carrier_block(sd.carriers.OWNER_DISPATCH_ALIAS_MARKER,
                          "huayan_execution", payload)


def _runtime_block(**overrides):
    payload = {"schema_version": 1, "work_goal_id": "EP-5", "status": "claimed"}
    payload.update(overrides)
    return _carrier_block(sd.carriers.DEVELOPER_RUNTIME_ALIAS_MARKER,
                          "machine_state", payload)


def _authority_block(**overrides):
    payload = {
        "schema_version": 1, "work_goal_id": "EP-5", "issue": 5,
        "dispatch_epoch": None, "correction_round": 1,
        "canonical_branch": sd.derive_canonical_branch(
            5, "EP-5", "governance.agent-assets"),
        "pr": 2317, "reviewed_head": V3_PR_HEAD, "authority_state": "active",
        "published_from_review": "5048241622", "supersedes_authority_id": None,
        "issued_at": "2026-08-29T00:00:00Z",
    }
    payload.update(overrides)
    return _carrier_block(sd.carriers.CORRECTION_AUTHORITY_MARKER,
                          "correction_authority", payload)


#: Canonical PR head used by the production-shaped oracles. Remote ``main``
#: deliberately differs (remote main is a Claim/base-safety fact only).
V3_PR_HEAD = "015c998e3b1ff4c02dbae7112a1e776d8ec5e39f"
V3_MAIN = "bea0612452058384d1127d5bcc848043b84b2175"


class V3ResolverDecisionTest(unittest.TestCase):
    """#2374: the resolver is the SOLE production decision path.

    These oracles replace the removed ``evaluate_execution_mode`` /
    ``has_effective_correction_authority`` tests.  Those asserted that
    correction intent may be inferred from PR review bodies and Issue comment
    text -- precisely the #2344 failure class the frozen architecture forbids.
    Authority now comes only from the canonical Correction Authority carrier.
    """

    def _cand(self):
        return {"issue": 5, "package_id": "EP-5",
                "route": "governance.agent-assets", "work_goal_id": "EP-5"}

    def _resolve(self, body, prs=None, occupancy="free", admission="PASS"):
        if admission == "PASS":
            receipt = {"ok": True, "code": "GATE0"}
        elif admission is None:
            receipt = None
        else:
            receipt = admission
        with mock.patch.object(sd, "fetch_open_prs_for_branch",
                               return_value=prs or []):
            with mock.patch.object(sd, "fetch_issue_body",
                                   return_value={"body": body}):
                with mock.patch.object(sd, "collect_admission_receipt",
                                       return_value=receipt):
                    return sd.resolve_candidate_decision(
                        "o", "r", self._cand(), "agent-aaa", V3_MAIN, None,
                        claim_occupancy=occupancy)

    def _pr(self, number=2317, head=V3_PR_HEAD, base="main", head_ref=None):
        return {"number": number, "head_sha": head, "base": base,
                "head_ref": head_ref or sd.derive_canonical_branch(
                    5, "EP-5", "governance.agent-assets")}

    def test_fresh_execution_when_no_canonical_pr(self):
        res = self._resolve(_owner_block())
        self.assertEqual(res.decision, Decision.FRESH_EXECUTION)
        self.assertTrue(res.may_mutate_source)

    def test_waiting_review_when_pr_open_without_authority(self):
        res = self._resolve(_owner_block(), prs=[self._pr()])
        self.assertEqual(res.decision, Decision.WAITING_REVIEW)
        self.assertFalse(res.may_claim)
        self.assertFalse(res.may_mutate_source)

    def test_correction_resume_when_authority_matches_live_head(self):
        res = self._resolve(_owner_block() + "\n\n" + _authority_block(),
                            prs=[self._pr()])
        self.assertEqual(res.decision, Decision.CORRECTION_RESUME)
        self.assertTrue(res.may_mutate_source)

    def test_authority_head_mismatch_is_block_authority_invalid(self):
        body = _owner_block() + "\n\n" + _authority_block(
            reviewed_head="0" * 40)
        res = self._resolve(body, prs=[self._pr()])
        self.assertEqual(res.decision, Decision.BLOCK_AUTHORITY_INVALID)
        self.assertFalse(res.may_claim)

    def test_authority_pr_mismatch_is_block_authority_invalid(self):
        body = _owner_block() + "\n\n" + _authority_block(pr=9999)
        res = self._resolve(body, prs=[self._pr(number=2317)])
        self.assertEqual(res.decision, Decision.BLOCK_AUTHORITY_INVALID)

    def test_authority_round_over_max_is_block_authority_invalid(self):
        body = _owner_block(max_rounds=1) + "\n\n" + _authority_block(
            correction_round=3)
        res = self._resolve(body, prs=[self._pr()])
        self.assertEqual(res.decision, Decision.BLOCK_AUTHORITY_INVALID)

    def test_round_equal_to_max_is_allowed(self):
        body = _owner_block(max_rounds=2) + "\n\n" + _authority_block(
            correction_round=2)
        res = self._resolve(body, prs=[self._pr()])
        self.assertEqual(res.decision, Decision.CORRECTION_RESUME)

    def test_duplicate_prs_is_block_pr_binding(self):
        res = self._resolve(_owner_block(),
                            prs=[self._pr(number=1), self._pr(number=2)])
        self.assertEqual(res.decision, Decision.BLOCK_PR_BINDING)

    def test_wrong_base_pr_is_block_pr_binding(self):
        res = self._resolve(_owner_block(),
                            prs=[self._pr(base="chore/other-branch")])
        self.assertEqual(res.decision, Decision.BLOCK_PR_BINDING)

    def test_owner_not_ready_is_block_owner_state(self):
        res = self._resolve(_owner_block(state="defined"))
        self.assertEqual(res.decision, Decision.BLOCK_OWNER_STATE)

    def test_owner_carrier_absent_is_block_owner_state(self):
        res = self._resolve("no carrier here")
        self.assertEqual(res.decision, Decision.BLOCK_OWNER_STATE)

    def test_malformed_owner_carrier_is_block_carrier_invalid(self):
        # marker present, JSON broken -> PRESENT_INVALID, never fresh/absent.
        body = sd.carriers.OWNER_DISPATCH_ALIAS_MARKER + "\n```json\n{not json\n```"
        res = self._resolve(body)
        self.assertEqual(res.decision, Decision.BLOCK_CARRIER_INVALID)

    def test_duplicate_owner_carrier_is_block_carrier_invalid(self):
        body = (_owner_block() + "\n\n"
                + _carrier_block(sd.carriers.OWNER_DISPATCH_MARKER,
                                 "huayan_execution",
                                 {"schema_version": 1, "package_id": "EP-5",
                                  "work_goal_id": "EP-5", "state": "ready",
                                  "route": "governance.agent-assets",
                                  "owner_gate": "approved", "max_rounds": 1}))
        res = self._resolve(body)
        self.assertEqual(res.decision, Decision.BLOCK_CARRIER_INVALID)

    def test_runtime_suppression_is_block_runtime_suppressed(self):
        body = _owner_block() + "\n\n" + _runtime_block(
            dispatch_suppression="needs-decision",
            suppression_reason="no-op breaker")
        res = self._resolve(body)
        self.assertEqual(res.decision, Decision.BLOCK_RUNTIME_SUPPRESSED)

    def test_admission_not_pass_is_block_admission(self):
        res = self._resolve(_owner_block(),
                            admission={"ok": False, "code": "GATE162",
                                       "reason": "not admitted"})
        self.assertEqual(res.decision, Decision.BLOCK_ADMISSION)

    def test_admission_missing_is_block_admission(self):
        res = self._resolve(_owner_block(), admission=None)
        self.assertEqual(res.decision, Decision.BLOCK_ADMISSION)

    def test_foreign_occupancy_is_skip_occupied(self):
        res = self._resolve(_owner_block(), occupancy="other")
        self.assertEqual(res.decision, Decision.SKIP_OCCUPIED)
        self.assertFalse(res.may_claim)

    def test_admission_receipt_injects_gh_adapter(self):
        """#2373: the #2338 collector performs no implicit network I/O.

        Without an explicit ``gh_cmd`` every real package reports
        ``ADMISSION_UNREADABLE`` and the resolver blocks on a missing transport
        instead of a real admission fact (caught by the #2376 production probe).
        """
        captured = {}

        def fake_collect(issue, project, parent_issue=None, repo=None,
                         gh_cmd=None):
            captured["gh_cmd"] = gh_cmd
            return None

        fake_expected = types.SimpleNamespace(parent_wbs_number=None)
        with mock.patch.object(ready_admission, "collect_project_admission",
                               fake_collect):
            with mock.patch.object(ready_admission, "parse_expected_from_issue",
                                   return_value=fake_expected):
                with mock.patch.object(ready_admission,
                                       "evaluate_ready_admission",
                                       return_value={"ok": True,
                                                     "code": "GATE0"}):
                    receipt = sd.collect_admission_receipt(
                        "o", "r", 5, {"body": "prose"})
        self.assertIsNotNone(
            captured.get("gh_cmd"),
            "admission collector requires an explicit gh adapter")
        self.assertTrue(receipt["ok"])

    def test_historical_comment_never_grants_correction_authority(self):
        """#2344 regression: comment/review text is EVIDENCE, never authority.

        A body full of directive-looking prose must not produce
        CORRECTION_RESUME without a canonical Correction Authority carrier.
        """
        body = (_owner_block() + "\n\n"
                + "Convergence decision: continue, correction required, "
                  "reuse branch/PR for Work Goal EP-5.")
        res = self._resolve(body, prs=[self._pr()])
        self.assertEqual(res.decision, Decision.WAITING_REVIEW)

    def test_legacy_authority_helpers_are_removed(self):
        for name in ("has_effective_correction_authority",
                     "evaluate_execution_mode", "_review_is_blocking",
                     "_comment_bound"):
            self.assertFalse(hasattr(sd, name),
                             "legacy authority path %s must not exist" % name)


class V3CarrierClassificationTest(unittest.TestCase):
    """#2372/#2375: the parser returns an explicit classification; ``None`` never
    means both absent and invalid."""

    def test_absent_is_explicit(self):
        state = sd.carriers.classify("nothing", CarrierKind.OWNER_DISPATCH)
        self.assertEqual(state.presence, CarrierPresence.ABSENT)
        self.assertIsNone(state.data)

    def test_valid_carries_payload(self):
        state = sd.carriers.classify(_owner_block(), CarrierKind.OWNER_DISPATCH)
        self.assertEqual(state.presence, CarrierPresence.VALID)
        self.assertEqual(state.data["state"], "ready")

    def test_malformed_is_present_invalid_not_absent(self):
        body = (sd.carriers.OWNER_DISPATCH_ALIAS_MARKER
                + "\n```json\n{broken\n```")
        state = sd.carriers.classify(body, CarrierKind.OWNER_DISPATCH)
        self.assertEqual(state.presence, CarrierPresence.PRESENT_INVALID)
        self.assertTrue(state.blocks)

    def test_missing_identity_keys_is_present_invalid(self):
        body = _carrier_block(sd.carriers.OWNER_DISPATCH_ALIAS_MARKER,
                              "huayan_execution", {"state": "ready"})
        state = sd.carriers.classify(body, CarrierKind.OWNER_DISPATCH)
        self.assertEqual(state.presence, CarrierPresence.PRESENT_INVALID)

    def test_both_markers_is_duplicate(self):
        payload = {"schema_version": 1, "package_id": "EP-5",
                   "work_goal_id": "EP-5", "state": "ready",
                   "route": "governance.agent-assets",
                   "owner_gate": "approved", "max_rounds": 1}
        body = (_carrier_block(sd.carriers.OWNER_DISPATCH_ALIAS_MARKER,
                               "huayan_execution", payload) + "\n\n"
                + _carrier_block(sd.carriers.OWNER_DISPATCH_MARKER,
                                 "huayan_execution", payload))
        state = sd.carriers.classify(body, CarrierKind.OWNER_DISPATCH)
        self.assertEqual(state.presence, CarrierPresence.DUPLICATE)

    def test_epoch_drift_is_stale(self):
        body = _owner_block(dispatch_epoch="epoch-1")
        state = sd.carriers.classify(body, CarrierKind.OWNER_DISPATCH,
                                     binding={"dispatch_epoch": "epoch-2"})
        self.assertEqual(state.presence, CarrierPresence.STALE)
        self.assertTrue(state.blocks)


class V3TransactionBoundaryTest(unittest.TestCase):
    """#2373: cross-domain writes are rejected BEFORE any GitHub mutation."""

    def test_developer_cannot_write_owner_dispatch(self):
        req = TxnRequest(repo="o/r", issue=5, kind=CarrierKind.OWNER_DISPATCH,
                         writer_role=WRITER_DEVELOPER, desired={})
        result = run_transaction(req, gh_cmd=lambda cmd: (0, "{}", ""))
        self.assertFalse(result.ok)
        self.assertEqual(result.code, TxnCode.BLOCK_WRITER_DOMAIN)
        self.assertIsNotNone(result.receipt)

    def test_owner_can_write_owner_dispatch(self):
        # A real GitHub-shaped double: the write mutates the stored body and the
        # read-back observes exactly what was written (not a stubbed constant).
        store = {"body": "prose"}

        def gh(cmd):
            if "-X" in cmd:
                for arg in cmd:
                    if arg.startswith("body="):
                        store["body"] = arg[len("body="):]
            return (0, json.dumps({"body": store["body"]}), "")

        desired = {"schema_version": 1, "kind": "execution-package",
                   "package_id": "EP-5", "work_goal_id": "EP-5",
                   "state": "ready", "priority": "P0", "queue_order": 1,
                   "executor_profile": "local-senior-dev",
                   "route": "governance.agent-assets",
                   "dependencies": {"issues": [], "prs": []},
                   "base_policy": "remote-main-at-claim",
                   "owner_gate": "approved", "max_rounds": 1,
                   "planned_exit": "completed"}
        req = TxnRequest(
            repo="o/r", issue=5, kind=CarrierKind.OWNER_DISPATCH,
            writer_role=WRITER_OWNER, desired=desired)
        result = run_transaction(req, gh_cmd=gh)
        self.assertTrue(result.ok, result.error)
        self.assertEqual(result.code, TxnCode.APPLIED)
        self.assertEqual(result.receipt.writer_role, WRITER_OWNER)
        # The carrier was ABSENT before the write, so there is no "before"
        # fingerprint (ABSENT is explicit, never a silent empty record).
        self.assertIsNone(result.receipt.before_fingerprint)
        self.assertEqual(result.receipt.after_fingerprint,
                         sd.carriers.fingerprint_of(desired))
        # Prose outside the carrier block survives the write (zero unrelated
        # delta is enforced by the transaction, not assumed).
        self.assertIn("prose", store["body"])

    def test_idempotent_write_is_already_applied(self):
        desired = {"schema_version": 1, "package_id": "EP-5",
                   "work_goal_id": "EP-5", "state": "ready",
                   "route": "governance.agent-assets",
                   "owner_gate": "approved", "max_rounds": 1}
        store = {"body": _carrier_block(
            sd.carriers.OWNER_DISPATCH_ALIAS_MARKER, "huayan_execution",
            desired)}
        writes = []

        def gh(cmd):
            if "-X" in cmd:
                writes.append(cmd)
            return (0, json.dumps({"body": store["body"]}), "")

        req = TxnRequest(repo="o/r", issue=5,
                         kind=CarrierKind.OWNER_DISPATCH,
                         writer_role=WRITER_OWNER, desired=desired)
        result = run_transaction(req, gh_cmd=gh)
        self.assertTrue(result.ok, result.error)
        self.assertEqual(result.code, TxnCode.ALREADY_APPLIED)
        self.assertEqual(writes, [], "idempotent write must not rewrite")

    def test_readback_mismatch_is_blocked(self):
        # A GitHub double whose write silently loses the payload must fail the
        # transaction rather than be reported as applied.
        def gh(cmd):
            if "-X" in cmd:
                return (0, json.dumps({"body": "write claimed ok"}), "")
            return (0, json.dumps({"body": "prose"}), "")

        req = TxnRequest(repo="o/r", issue=5, kind=CarrierKind.OWNER_DISPATCH,
                         writer_role=WRITER_OWNER,
                         desired={"schema_version": 1, "package_id": "EP-5",
                                  "work_goal_id": "EP-5", "state": "ready",
                                  "route": "governance.agent-assets",
                                  "owner_gate": "approved", "max_rounds": 1})
        result = run_transaction(req, gh_cmd=gh)
        self.assertFalse(result.ok)
        self.assertEqual(result.code, TxnCode.BLOCK_READBACK)

    def test_developer_runtime_write_requires_claim(self):
        req = TxnRequest(repo="o/r", issue=5,
                         kind=CarrierKind.DEVELOPER_RUNTIME,
                         writer_role=WRITER_DEVELOPER,
                         desired={"schema_version": 1, "work_goal_id": "EP-5"})
        result = run_transaction(req, gh_cmd=lambda cmd: (0, "{}", ""))
        self.assertEqual(result.code, TxnCode.BLOCK_CLAIM)

    def test_present_invalid_blocks_before_write(self):
        body = (sd.carriers.OWNER_DISPATCH_ALIAS_MARKER
                + "\n```json\n{broken\n```")
        writes = []

        def gh(cmd):
            if "-X" in cmd:
                writes.append(cmd)
            return (0, json.dumps({"body": body}), "")

        req = TxnRequest(repo="o/r", issue=5, kind=CarrierKind.OWNER_DISPATCH,
                         writer_role=WRITER_OWNER, desired={})
        result = run_transaction(req, gh_cmd=gh)
        self.assertEqual(result.code, TxnCode.BLOCK_CARRIER_INVALID)
        self.assertEqual(writes, [], "no GitHub write on an invalid carrier")


class CollectDependencyNumbersTest(unittest.TestCase):
    """Correction 4: fail-closed dependency adapter schema/type handling."""

    def test_string_to_int_canonicalization(self):
        issues = [make_issue(1, make_block(
            dependencies={"issues": ["123", 124], "prs": ["456"]}))]
        i_set, p_set, excluded = sd._collect_dependency_numbers(issues)
        self.assertEqual(i_set, {123, 124})
        self.assertEqual(p_set, {456})
        self.assertEqual(excluded, [])

    def test_plain_open_issue_ignored(self):
        # #2305: an ordinary Open Issue WITHOUT the canonical execution marker is
        # NOT an execution package -- it must be IGNORED for dependency collection
        # (never DoS the Ready Queue), not raise.
        plain = {"number": 1, "state": "open", "body": "no execution block here"}
        i_set, p_set, excluded = sd._collect_dependency_numbers([plain])
        self.assertEqual(i_set, set())
        self.assertEqual(p_set, set())
        self.assertEqual(excluded, [])

    def test_mixed_issues_collect_valid_only(self):
        # #2305: a valid execution package's dependencies are collected even when
        # ordinary Open Issues (no marker) coexist; the ordinary Issues are ignored.
        plain1 = {"number": 1, "state": "open", "body": "ordinary issue, no block"}
        plain2 = {"number": 2, "state": "open", "body": ""}
        valid = make_issue(3, make_block(
            dependencies={"issues": ["123", 124], "prs": ["456"]}))
        i_set, p_set, excluded = sd._collect_dependency_numbers([plain1, valid, plain2])
        self.assertEqual(i_set, {123, 124})
        self.assertEqual(p_set, {456})
        self.assertEqual(excluded, [])

    def test_loose_json_key_prose_ignored(self):
        # #2305 C1 (Final Review 5029053826): package-ness is decided by the
        # canonical execution MARKER, not a loose "huayan_execution" substring that
        # can appear in prose.  Prose mentioning the key but lacking the marker is
        # an ordinary Issue and is ignored (never parsed, never a hard error).
        prose = {"number": 7, "state": "open",
                 "body": "This mentions \"huayan_execution\" in prose but is "
                         "not an execution package."}
        i_set, p_set, excluded = sd._collect_dependency_numbers([prose])
        self.assertEqual(i_set, set())
        self.assertEqual(p_set, set())
        self.assertEqual(excluded, [])

    def test_malformed_marker_excluded_not_abort(self):
        # #2305 C1 (Final Review 5029053826): an Issue that DOES carry the
        # canonical marker but is schema-invalid / unparseable is EXCLUDED
        # per-Issue with an actionable diagnostic -- it must NOT abort the Ready
        # Queue.  (A marker-present package whose JSON fails to parse is a
        # malformed package; a valid package with a bad dependency VALUE remains
        # fail-closed -- those are different, see test_non_int_string_rejected.)
        malformed = {"number": 9, "state": "open",
                     "body": sd.CANONICAL_EXECUTION_MARKER +
                             "\n```json\n{\"huayan_execution\": {\n"
                             "  \"schema_version\": 1,\"kind\": \"execution-"
                             "\"package_id\": \"EP-MALFORMED\"\n```\n"}
        i_set, p_set, excluded = sd._collect_dependency_numbers([malformed])
        self.assertEqual(i_set, set())
        self.assertEqual(p_set, set())
        self.assertEqual(len(excluded), 1)
        self.assertEqual(excluded[0]["issue"], 9)
        self.assertIn("excluded per-Issue", excluded[0]["diagnosis"])

    def test_malformed_marker_does_not_block_valid_ready(self):
        # #2305 C1 production shape [ordinary, malformed-marked, valid-ready]:
        # the malformed package is excluded while the valid Ready package's
        # dependencies are still collected.
        ordinary = {"number": 1, "state": "open", "body": "no marker here"}
        malformed = {"number": 2, "state": "open",
                     "body": sd.CANONICAL_EXECUTION_MARKER +
                             "\n```json\n{\"huayan_execution\": {\n"
                             "  \"schema_version\": 1,\"kind\": \"execution-\n```\n"}
        valid = make_issue(3, make_block(
            dependencies={"issues": [123], "prs": [456]}))
        i_set, p_set, excluded = sd._collect_dependency_numbers(
            [ordinary, malformed, valid])
        self.assertEqual(i_set, {123})
        self.assertEqual(p_set, {456})
        self.assertEqual(len(excluded), 1)
        self.assertEqual(excluded[0]["issue"], 2)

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
            2: [{"head": {"ref": "chore/agent-assets-2299",
                          "sha": "a" * 40}, "number": 2300},
               {"head": {"ref": "chore/agent-assets-2299",
                         "sha": "b" * 40}, "number": 7}],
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
        # #2305 B1-PROD: each PR carries {number, head_sha} (PR head SHA, not main).
        self.assertEqual(
            sorted([p["number"] for p in prs]), [7, 2300])
        self.assertEqual(
            {p["head_sha"] for p in prs}, {"a" * 40, "b" * 40})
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


# ---------------------------------------------------------------------------
# V3-AT04 (AUTONOMOUS-RUN-LOOP-01, Issue #2278): the Claim winner must wire into
# the REAL execution loop in the SAME session -- no control-plane stop, no mode
# flip to Explicit, and an open-task dirty tree must BLOCK the task switch.
# ---------------------------------------------------------------------------
class V3At04ResumeLoopTest(unittest.TestCase):
    ISSUE = 2278
    ROUTE = "governance.agent-assets"

    def _nxt(self):
        return {
            "issue": self.ISSUE,
            "package_id": "EP-2278",
            "work_goal_id": "EP-2278",
            "route": self.ROUTE,
            "max_rounds": 2,
            "priority": "P1",
            "queue_order": 10,
        }

    def _admission_pass(self, evaluate_result=None):
        """B1 stub: mechanically 'admitted' Project facts (no network).

        Returns ONE combined context manager (ExitStack) so callers can drop
        it straight into an existing ``with`` chain. ``evaluate_result``
        overrides the evaluator return (e.g. a BLOCK decision).
        """
        from contextlib import ExitStack
        ra = importlib.import_module("agent_governance.ready_admission")
        facts = ra.ProjectAdmissionFacts(
            issue=self.ISSUE, project_number=2, item_count=1,
            work_type="AtomicTask", product_stage="V0.0",
            product_version="V0.0.0.0", parent_issue=1449,
            parent_item_count=1, github_parent_number=1449)
        expected = ra.ExpectedAdmission(
            issue=self.ISSUE, work_type="AtomicTask", product_stage="V0.0",
            product_version="V0.0.0.0", parent_wbs_number=1449,
            owner_gate="approved", package_state="ready")
        stack = ExitStack()
        stack.enter_context(mock.patch.object(
            ra, "collect_project_admission", return_value=facts))
        stack.enter_context(mock.patch.object(
            ra, "evaluate_ready_admission",
            return_value=evaluate_result or {
                "ok": True, "code": "GATE0", "reason": "stub",
                "evidence": {}}))
        stack.enter_context(mock.patch.object(
            ra, "parse_expected_from_issue", return_value=expected))
        return stack

    def test_execute_ready_package_returns_machine_context_b3(self):
        # B3: with a clean tree and a parseable contract, the resume glue returns a
        # machine-readable SelectedExecutionContext (NOT a bare control-plane 0),
        # carrying a stable JSON schema the Agent must consume and continue.
        nxt = self._nxt()
        with mock.patch.object(sd, "assert_workspace_clean_for_task_switch",
                               return_value=True), \
                mock.patch.object(sd, "_fetch_issue_body",
                                  return_value=sd.CANONICAL_EXECUTION_MARKER
                                  + "\n```json\n" + json.dumps(
                                      {"huayan_execution": make_block(
                                          package_id="EP-2278",
                                          route=self.ROUTE)}) + "\n```\n"), \
                self._admission_pass(), \
                mock.patch.dict(os.environ, {}, clear=False):
            import io
            import contextlib
            out = io.StringIO()
            with contextlib.redirect_stdout(out):
                ctx = sd.execute_ready_package(
                    nxt, sample_registry(), self.ROUTE, "fix/2278-ep",
                    "governance.agent-assets:v1", "agent-unit-test")
            text = out.getvalue()
        self.assertIsInstance(ctx, sd.SelectedExecutionContext)
        self.assertEqual(ctx.issue, self.ISSUE)
        self.assertEqual(ctx.package_id, "EP-2278")
        self.assertEqual(ctx.decision, "PASS-RESUME")
        self.assertTrue(ctx.must_continue)  # canonical: Agent MUST NOT stop here
        # B1: the context carries the admission evidence code (GATE0).
        self.assertEqual(ctx.ready_admission_code, "GATE0")
        # stable machine-readable JSON is emitted, not only free stdout text
        self.assertIn("selected_execution_context=", text)
        payload = json.loads(
            text.split("selected_execution_context=", 1)[1].splitlines()[0])
        self.assertEqual(payload["schema"], "huayan.selected_execution_context/v1")
        self.assertEqual(payload["issue"], self.ISSUE)
        self.assertEqual(payload["ready_admission_code"], "GATE0")
        self.assertTrue(payload["must_continue"])

    def test_b1_admission_block_prevents_context_emission(self):
        # #2338 B1: an admission BLOCK (e.g. GATE162 missing Project item)
        # must prevent the SelectedExecutionContext from EVER being emitted --
        # no context = no execution authorization (fail-closed).
        nxt = self._nxt()
        with mock.patch.object(sd, "assert_workspace_clean_for_task_switch",
                               return_value=True), \
                mock.patch.object(sd, "_fetch_issue_body",
                                  return_value=sd.CANONICAL_EXECUTION_MARKER
                                  + "\n```json\n" + json.dumps(
                                      {"huayan_execution": make_block(
                                          package_id="EP-2278",
                                          route=self.ROUTE)}) + "\n```\n"), \
                self._admission_pass(evaluate_result={
                    "ok": False, "code": "GATE162",
                    "reason": "missing from canonical Project",
                    "evidence": {}}):
            import io
            import contextlib
            out = io.StringIO()
            with contextlib.redirect_stdout(out):
                rc = sd.execute_ready_package(
                    nxt, sample_registry(), self.ROUTE, "fix/2278-ep",
                    "governance.agent-assets:v1", "agent-unit-test")
            text = out.getvalue()
        self.assertIsNone(rc)
        self.assertIn("GATE ADMISSION BLOCK", text)
        self.assertIn("GATE162", text)
        self.assertNotIn("PASS-RESUME", text)
        self.assertNotIn("selected_execution_context=", text)

    def test_b1_admission_read_failure_blocks(self):
        # #2338 B1: unreadable admission facts (GATE161 path) fail closed --
        # the loop never continues on an unprovable scene.
        nxt = self._nxt()
        ra = importlib.import_module("agent_governance.ready_admission")
        with mock.patch.object(sd, "assert_workspace_clean_for_task_switch",
                               return_value=True), \
                mock.patch.object(sd, "_fetch_issue_body",
                                  return_value=sd.CANONICAL_EXECUTION_MARKER
                                  + "\n```json\n" + json.dumps(
                                      {"huayan_execution": make_block(
                                          package_id="EP-2278",
                                          route=self.ROUTE)}) + "\n```\n"), \
                self._admission_pass(evaluate_result={
                    "ok": False, "code": "GATE161"}), \
                mock.patch.object(
                    ra, "collect_project_admission",
                    side_effect=ra.ReadyAdmissionError("graphql down")):
            import io
            import contextlib
            out = io.StringIO()
            with contextlib.redirect_stdout(out):
                rc = sd.execute_ready_package(
                    nxt, sample_registry(), self.ROUTE, "fix/2278-ep",
                    "governance.agent-assets:v1", "agent-unit-test")
            text = out.getvalue()
        self.assertIsNone(rc)
        self.assertIn("GATE ADMISSION BLOCK", text)
        self.assertNotIn("PASS-RESUME", text)

    def test_dirty_tree_blocks_task_switch_g4(self):
        # B2/G4: a dirty workspace (tracked OR untracked, OLD task uncommitted)
        # must BLOCK the switch into the NEW task -- the resume glue returns None
        # and emits GATE G4 BLOCK (fail-closed, no broad exemption).
        nxt = self._nxt()
        err = sd.SelfDiscoveryError("dirty tree")
        with mock.patch.object(sd, "assert_workspace_clean_for_task_switch",
                               side_effect=err):
            import io
            import contextlib
            out = io.StringIO()
            with contextlib.redirect_stdout(out):
                rc = sd.execute_ready_package(
                    nxt, sample_registry(), self.ROUTE, "fix/2278-ep",
                    "governance.agent-assets:v1", "agent-unit-test")
            text = out.getvalue()
        self.assertIsNone(rc)
        self.assertIn("GATE G4 BLOCK", text)

    def test_self_discovery_mode_not_flipped_to_explicit(self):
        # G1: a self-discovery request with no issue pointer stays self-discovery,
        # even when an OLD clean branch exists (no Explicit flip).
        self.assertEqual(
            sd.detect_mode("执行当前 Ready 工作", has_issue_pointer=False),
            sd.MODE_SELF_DISCOVERY)
        self.assertNotEqual(
            sd.detect_mode("执行当前 Ready 工作", has_issue_pointer=False),
            sd.MODE_EXPLICIT)

    def test_integration_selects_ready_package_emits_context_b3(self):
        # B3 (integration fixture): request has NO Issue pointer, the checkout is a
        # stale/closed OLD-task branch, and a Ready package exists in the queue ->
        # Self-discovery selects it and emits a SelectedExecutionContext (NOT an
        # explicit-mode run and NOT merely a clean control-plane exit).
        import types
        import io
        import contextlib
        from unittest.mock import mock_open

        nxt = self._nxt()
        decision = types.SimpleNamespace(ok=True, code="ALLOW", reason="test")
        gate_ok = {"decision": decision, "open_prs": []}

        # T1 (#2278): NO detect_mode stub here -- mode must come from the REAL
        # detect_mode via the canonical Ready trigger (no --issue-pointer).
        with mock.patch.multiple(
                sd,
                remote_actual_main_sha=lambda: "abc1234",
                fetch_open_issues=lambda *a, **k: [],
                _collect_dependency_numbers=lambda *a, **k: (set(), set(), []),
                fetch_issue_facts=lambda *a, **k: {},
                fetch_pr_facts=lambda *a, **k: {},
                select_next_package=lambda *a, **k: (
                    nxt, {"candidates": [nxt], "excluded": []}),
                resolve_agent_instance_id=lambda: "agent-unit-test",
                read_claim_comments=lambda *a, **k: [],
                claim_occupancy=lambda *a, **k: "free",
                resolve_candidate_decision=lambda *a, **k: _FRESH_RESOLUTION,
                prepare_claim=lambda *a, **k: {"id": 1},
                publish_claim=lambda *a, **k: {"id": 1},
                confirm_winner=lambda *a, **k: True,
                derive_canonical_branch=lambda *a, **k: "fix/2278-ep",
                fetch_branch_list=lambda *a, **k: [],
                fetch_open_prs_for_branch=lambda *a, **k: [],
                bridge_claim_to_execution=lambda *a, **k: {
                    "canonical_branch": "fix/2278-ep",
                    "canonical_branch_exists": False,
                    "validation_profile": "governance.agent-assets:v1",
                    "verified_record": {"id": "ms-1"}},
                fresh_mutation_gate=lambda *a, **k: dict(gate_ok),
                select_rpv_validation=lambda *a, **k: {"__mode__": "skip",
                                                       "reason": "test"},
            ), \
                mock.patch.object(sd, "assert_workspace_clean_for_task_switch",
                                  return_value=True), \
                mock.patch.object(sd, "_fetch_issue_body",
                                  return_value=sd.CANONICAL_EXECUTION_MARKER
                                  + "\n```json\n" + json.dumps(
                                      {"huayan_execution": make_block(
                                          package_id="EP-2278",
                                          route=self.ROUTE)}) + "\n```\n"), \
                self._admission_pass(), \
                mock.patch("builtins.open",
                           mock_open(read_data=json.dumps(sample_registry()))), \
                mock.patch.dict(os.environ, {}, clear=False):
            out = io.StringIO()
            with contextlib.redirect_stdout(out):
                rc = sd.main([
                    "--request", "run current ready work",
                    "--registry", "registry.json",
                    "--owner", "skawu", "--repo", "huayan",
                    "--profile", "local-senior-dev",
                ])
            text = out.getvalue()
        # T1: the CLI success path exits with a real int 0 -- main() must NEVER
        # return the SelectedExecutionContext object (sys.exit(<object>) would be
        # a non-zero failure at the process boundary).
        self.assertEqual(rc, 0)
        # Real detect_mode classified the canonical trigger as self-discovery
        # (no --issue-pointer passed; nothing forced the mode).
        self.assertIn("mode: %s" % sd.MODE_SELF_DISCOVERY, text.splitlines()[0])
        # B3: the stable machine-readable context is still emitted on stdout.
        self.assertIn("selected_execution_context=", text)
        payload = json.loads(
            text.split("selected_execution_context=", 1)[1].splitlines()[0])
        self.assertEqual(payload["schema"],
                         "huayan.selected_execution_context/v1")
        self.assertTrue(payload["must_continue"])
        # It was NOT an explicit run and NOT merely a clean control-plane exit.
        head = text.split("selected_execution_context=", 1)[0]
        self.assertNotIn("explicit task mode", head)
        self.assertNotIn("clean-exit", head)

    def test_cli_subprocess_exit_zero_on_selected_context(self):
        # T1 (#2278): true entrypoint-shaped regression.  A CHILD PROCESS runs the
        # exact module-level bridge statement ``sys.exit(main(argv))`` with:
        #   * no --issue-pointer,
        #   * the canonical Ready trigger "run current ready work" as --request,
        #   * the REAL detect_mode (never stubbed),
        # and proves the whole process terminates 0 while emitting the stable
        # selected-execution-context JSON (instead of the sys.exit(<object>)
        # non-zero failure).  All GitHub/network seams are replaced by inert
        # in-child lambdas so no external call is ever made.
        import io
        import contextlib

        tools_dir = os.path.dirname(os.path.abspath(sd.__file__))
        repo_root = os.path.dirname(os.path.dirname(tools_dir))
        reg_path = os.path.join(repo_root, "build", ".tmp_reg_t1.json")
        with io.open(reg_path, "w", encoding="utf-8") as fh:
            fh.write(json.dumps(sample_registry()))

        child_code = "\n".join([
            "import json as _json, os as _os, sys as _sys",
            "_sys.path.insert(0, r'%s')" % tools_dir,
            "import self_discovery as _sd",
            # Inert replaces for every GitHub/network seam ONLY (detect_mode is
            # deliberately NOT touched -- the trigger must be really classified).
            "_sd.remote_actual_main_sha = lambda *a, **k: 'abc1234'",
            "_sd.fetch_open_issues = lambda *a, **k: []",
            "_sd._collect_dependency_numbers = lambda *a, **k: "
            "(set(), set(), [])",
            "_sd.fetch_issue_facts = lambda *a, **k: {}",
            "_sd.fetch_pr_facts = lambda *a, **k: {}",
            "_nxt = %r" % self._nxt(),
            "_sd.select_next_package = lambda *a, **k: (_nxt, "
            "{'candidates': [_nxt], 'excluded': []})",
            "_sd.resolve_agent_instance_id = lambda: 'agent-subprocess'",
            "_sd.read_claim_comments = lambda *a, **k: []",
            "_sd.claim_occupancy = lambda *a, **k: 'free'",
            "from agent_governance.resolver import Resolution, Decision",
            "_FRESH_RESOLUTION = Resolution(",
            "    decision=Decision.FRESH_EXECUTION, reason='oracle',",
            "    side_effects={'may_claim': True, 'may_branch': True,",
            "                 'may_mutate_source': True},",
            "    observed_at='2026-01-01T00:00:00+00:00')",
            "_sd.resolve_candidate_decision = lambda *a, **k: _FRESH_RESOLUTION",
            "_sd.prepare_claim = lambda *a, **k: {'id': 1}",
            "_sd.publish_claim = lambda *a, **k: {'id': 1}",
            "_sd.confirm_winner = lambda *a, **k: True",
            "_sd.derive_canonical_branch = lambda *a, **k: 'fix/2278-ep'",
            "_sd.fetch_branch_list = lambda *a, **k: []",
            "_sd.fetch_open_prs_for_branch = lambda *a, **k: []",
            "_bridge_ctx = {'canonical_branch': 'fix/2278-ep',"
            "'canonical_branch_exists': False,"
            "'validation_profile': 'governance.agent-assets:v1',"
            "'verified_record': {'id': 'ms-1'}}",
            "_sd.bridge_claim_to_execution = lambda *a, **k: dict(_bridge_ctx)",
            "_ns_ok = type('D', (), {'ok': True, 'code': 'ALLOW',"
            "'reason': 'subprocess'})()",
            "_sd.fresh_mutation_gate = lambda *a, **k: "
            "{'decision': _ns_ok, 'open_prs': []}",
            "_sd.select_rpv_validation = lambda *a, **k: "
            "{'__mode__': 'skip', 'reason': 'subprocess'}",
            "_sd.assert_workspace_clean_for_task_switch = lambda: True",
            "# #2338 B1: inert Ready Admission seam (no network in child).",
            "import agent_governance.ready_admission as _ra",
            "_ra.parse_expected_from_issue = lambda *a, **k: "
            "_ra.ExpectedAdmission(issue=_nxt['issue'], "
            "work_type='AtomicTask', product_stage='V0.0', "
            "product_version='V0.0.0.0', parent_wbs_number=1449, "
            "owner_gate='approved', package_state='ready')",
            "_ra.collect_project_admission = lambda *a, **k: "
            "_ra.ProjectAdmissionFacts(issue=_nxt['issue'], "
            "project_number=2, item_count=1, work_type='AtomicTask', "
            "product_stage='V0.0', product_version='V0.0.0.0', "
            "parent_issue=1449, parent_item_count=1, "
            "github_parent_number=1449)",
            "_ra.evaluate_ready_admission = lambda *a, **k: "
            "{'ok': True, 'code': 'GATE0', 'reason': 'subprocess-stub', "
            "'evidence': {}}",
            "_exec_body = _sd.CANONICAL_EXECUTION_MARKER + '\\n```json\\n' + "
            "_json.dumps({'huayan_execution': %r}) + '\\n```\\n'"
            % make_block(package_id="EP-2278", route=self.ROUTE),
            "_sd._fetch_issue_body = lambda n: _exec_body",
            "# Exact module-level entrypoint bridge statement:",
            "_rc = _sd.main(['--request', 'run current ready work',"
            " '--registry', r'%s', '--owner', 'skawu', '--repo', 'huayan',"
            " '--profile', 'local-senior-dev'])" % reg_path,
            "_sys.stderr.write('CHILD_RC=%d\\n' % (_rc if isinstance(_rc, int)"
            " else -1))",
            "_sys.exit(_rc)",
        ])
        try:
            env = dict(os.environ)
            # Force UTF-8 child IO: the Windows console default (cp936) would
            # corrupt/misdecode the captured pipes under text mode.
            env["PYTHONIOENCODING"] = "utf-8"
            res = subprocess.run(
                [sys.executable, "-c", child_code], capture_output=True,
                timeout=60, env=env)
        finally:
            if os.path.exists(reg_path):
                os.remove(reg_path)

        stderr = (res.stderr or b"").decode("utf-8", "replace")
        stdout = (res.stdout or b"").decode("utf-8", "replace")
        combined = stdout + stderr
        # The WHOLE PROCESS must terminate 0 for a successful handoff: before T1,
        # main returned SelectedExecutionContext -> sys.exit(<object>) raised ->
        # non-zero exit + traceback on stderr (this assertion fails there).
        self.assertEqual(res.returncode, 0, msg=stderr[-800:])
        self.assertIn("CHILD_RC=0", combined)
        # The stable machine-readable context was really emitted to stdout.
        self.assertIn("selected_execution_context=", stdout)
        self.assertIn("huayan.selected_execution_context/v1", stdout)
        # Real detect_mode (NOT stubbed) classified the canonical trigger.
        self.assertTrue(stdout.startswith("mode: self-discovery"),
                        msg=stdout[:200])


if __name__ == "__main__":
    unittest.main()
