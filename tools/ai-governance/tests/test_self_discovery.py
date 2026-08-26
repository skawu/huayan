"""Focused tests for the Self-discovery Mode adapter + GitHub Ready Queue fetch.

V3-AT03 (#2277): dependency-fact key canonicalization, explicit GitHub facts
(closed Issue / merged PR satisfy, open/missing/inaccessible fail-closed), mode
detection (explicit / self-discovery / intake-only), clean exit, and
winner-gated claim enforcement.
"""
from __future__ import annotations

import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import check_execution_contract as ec   # resolver core (#2275)
import self_discovery as sd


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


if __name__ == "__main__":
    unittest.main()
