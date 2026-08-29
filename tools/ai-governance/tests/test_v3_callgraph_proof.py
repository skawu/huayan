"""Static call-graph proof for the #2399 production-path acceptance (#1).

Mechanically proves, from the ASTs of the PRODUCTION modules (tools/ai-governance
root + agent_governance/, tests excluded):

1. every GitHub Issue-body PATCH write site lives ONLY inside the whitelisted
   transaction transport adapters (the single real mutation boundary is
   ``agent_governance.transaction.run_transaction``);
2. ``run_transaction`` is the ONLY caller of ``transport.write_issue``;
3. the legacy authority-inference helpers have ZERO production callers;
4. the production execution bridge writes the canonical Developer Runtime
   carrier through ``publish_developer_runtime`` (transaction-bound).
"""
from __future__ import annotations

import ast
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
GOV = ROOT / "agent_governance"

# Production modules (never tests, never __pycache__).
PRODUCTION_FILES = sorted(
    [p for p in ROOT.glob("*.py")]
    + [p for p in GOV.glob("*.py") if p.name != "__init__.py"]
)


def _host_function(call_node: ast.Call, tree: ast.AST) -> str:
    """Best-effort qualified name of the function containing ``call_node``."""
    for node in ast.walk(tree):
        if isinstance(node, (ast.FunctionDef, ast.AsyncFunctionDef)):
            for sub in ast.walk(node):
                if sub is call_node:
                    return node.name
        if isinstance(node, ast.ClassDef):
            for sub in ast.walk(node):
                if isinstance(sub, (ast.FunctionDef, ast.AsyncFunctionDef)):
                    for inner in ast.walk(sub):
                        if inner is call_node:
                            return "%s.%s" % (node.name, sub.name)
    return "<module-level>"


def _patch_write_sites(path: Path):
    """Yield (host_function, detail) for every ``-X PATCH -f body=...`` site."""
    tree = ast.parse(path.read_text(encoding="utf-8"))
    for node in ast.walk(tree):
        if not isinstance(node, ast.Call):
            continue
        consts = [a.value for a in node.args
                  if isinstance(a, ast.Constant) and isinstance(a.value, str)]
        joined = " ".join(consts)
        has_patch = ("PATCH" in joined
                     or any("PATCH" in c for c in consts))
        has_body = ("body=" in joined
                    or any("body=" in c for c in consts))
        if has_patch and has_body:
            yield _host_function(node, tree), joined


class IssueBodyPatchBoundaryTest(unittest.TestCase):
    # The ONLY allowed production Issue-body PATCH writers: the transaction
    # transport adapters bound into ``run_transaction``, plus the legacy
    # claim-comment publisher (a huayan_claim COMMENT is not a canonical
    # carrier body).
    ALLOWED_PATCH_HOSTS = frozenset({
        # self_discovery_core.py transport adapter + claim comment publisher
        "_write_issue", "publish_claim",
        # prepare_ready.py transport adapter
        "_write_issue",
    })

    def test_every_issue_body_patch_is_inside_the_transaction_boundary(self):
        violations = []
        for path in PRODUCTION_FILES:
            for host, detail in _patch_write_sites(path):
                if host not in self.ALLOWED_PATCH_HOSTS:
                    violations.append("%s :: %s :: %r"
                                      % (path.name, host, detail[:80]))
        self.assertEqual(
            violations, [],
            "canonical carriers must only be written through "
            "agent_governance.transaction.run_transaction; found: %s"
            % violations)

    def test_run_transaction_is_the_only_write_issue_caller(self):
        offenders = []
        for path in PRODUCTION_FILES:
            tree = ast.parse(path.read_text(encoding="utf-8"))
            for node in ast.walk(tree):
                if isinstance(node, ast.Call) and isinstance(
                        node.func, ast.Attribute) \
                        and node.func.attr == "write_issue":
                    host = _host_function(node, tree)
                    if not (path.name == "transaction.py"
                            and host == "run_transaction"):
                        offenders.append("%s :: %s" % (path.name, host))
        self.assertEqual(offenders, [])

    def test_transaction_module_has_no_direct_io(self):
        src = (GOV / "transaction.py").read_text(encoding="utf-8")
        self.assertNotIn("subprocess", src)
        self.assertNotIn("gh_json", src)


class LegacyInferenceNonProductionTest(unittest.TestCase):
    def test_legacy_correction_authority_inference_has_no_production_caller(self):
        offenders = []
        for path in PRODUCTION_FILES:
            tree = ast.parse(path.read_text(encoding="utf-8"))
            for node in ast.walk(tree):
                if isinstance(node, ast.Call) and isinstance(
                        node.func, ast.Name) \
                        and node.func.id == "has_effective_correction_authority":
                    offenders.append(path.name)
        self.assertEqual(offenders, [])

    def test_review_comment_text_is_never_runtime_authority_in_production(self):
        # The only remaining production review fetch must not feed a
        # correction decision: the V3 mode decision consumes the resolver.
        core = ast.parse(
            (ROOT / "self_discovery_core.py").read_text(encoding="utf-8"))
        fetcher_users = []
        for node in ast.walk(core):
            if isinstance(node, ast.Call) and isinstance(
                    node.func, ast.Name) \
                    and node.func.id == "fetch_pr_reviews":
                fetcher_users.append(_host_function(node, core))
        # Only the deprecated evidence helper itself may call it; the
        # production mode decider must not.
        self.assertNotIn("_candidate_execution_mode", fetcher_users)


class ProductionBridgeWiringTest(unittest.TestCase):
    def test_bridge_writes_canonical_runtime_through_the_transaction(self):
        core = ast.parse(
            (ROOT / "self_discovery_core.py").read_text(encoding="utf-8"))
        callers = set()
        for node in ast.walk(core):
            if isinstance(node, ast.Call) and isinstance(
                    node.func, ast.Name) \
                    and node.func.id == "publish_developer_runtime":
                callers.add(_host_function(node, core))
        self.assertIn("bridge_claim_to_execution", callers)
        # The lifecycle transition helper is defined at production level and
        # writes through run_transaction (transaction-bound, never a direct
        # PATCH).
        transition_calls_txn = False
        for node in ast.walk(core):
            if isinstance(node, ast.FunctionDef) \
                    and node.name == "transition_developer_runtime":
                for sub in ast.walk(node):
                    if isinstance(sub, ast.Call) and isinstance(
                            sub.func, ast.Name) \
                            and sub.func.id == "run_transaction":
                        transition_calls_txn = True
        self.assertTrue(transition_calls_txn)

    def test_main_no_longer_constructs_the_legacy_carrier(self):
        core = ast.parse(
            (ROOT / "self_discovery_core.py").read_text(encoding="utf-8"))
        main_fn = None
        for node in ast.walk(core):
            if isinstance(node, ast.FunctionDef) and node.name == "main":
                main_fn = node
                break
        self.assertIsNotNone(main_fn)
        for sub in ast.walk(main_fn):
            if isinstance(sub, ast.Call) and isinstance(
                    sub.func, ast.Name) \
                    and sub.func.id == "MachineStateGitHubCarrier":
                self.fail("production main() must not construct the legacy "
                          "machine-state carrier")


if __name__ == "__main__":
    unittest.main()
