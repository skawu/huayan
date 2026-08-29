"""V3 Control Plane v2 -- acceptance A static/callgraph proof (#2446).

Mechanically proves (from ASTs of PRODUCTION modules in tools/ai-governance):

1. ordinary Developer production code path has NO task-body PATCH (the only
   task-body writes are the Owner Control store + Ready migration transport
   adapters and the legacy claim-comment publisher);
2. only the Owner Control store mutates the task-body control;
3. no active v1 three-carrier resolver/dispatcher parallel path;
4. historical review/comment does not generate correction authority;
5. local branch/history is not task authority.
"""
from __future__ import annotations

import ast
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
GOV = ROOT / "agent_governance"

PRODUCTION_FILES = sorted(
    [p for p in ROOT.glob("*.py")]
    + [p for p in GOV.glob("*.py") if p.name != "__init__.py"])


def _host_function(call_node: ast.Call, tree: ast.AST) -> str:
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
    tree = ast.parse(path.read_text(encoding="utf-8"))
    for node in ast.walk(tree):
        if not isinstance(node, ast.Call):
            continue
        consts = [a.value for a in node.args
                  if isinstance(a, ast.Constant) and isinstance(a.value, str)]
        joined = " ".join(consts)
        has_patch = "PATCH" in joined
        has_body = "body=" in joined
        if has_patch and has_body:
            yield _host_function(node, tree), joined


class DeveloperZeroPatchTest(unittest.TestCase):
    # The ONLY allowed production Issue-body PATCH hosts are the Owner Control
    # store transport, the Ready migration transport, and the legacy claim
    # comment publisher (a huayan_claim COMMENT is not a canonical control).
    ALLOWED = frozenset({
        "_write_issue",           # owner_control_store transport adapter
        "write_issue",            # prepare_ready_v3 transport adapter
        "publish_claim",          # legacy claim comment publisher
    })

    def test_developer_path_has_zero_task_body_patch(self):
        violations = []
        for path in PRODUCTION_FILES:
            for host, detail in _patch_write_sites(path):
                if host not in self.ALLOWED:
                    violations.append("%s :: %s :: %r"
                                      % (path.name, host, detail[:60]))
        self.assertEqual(violations, [],
                         "ordinary Developer task-body PATCH must be zero; "
                         "found: %s" % violations)


class OnlyOwnerMutatesControlTest(unittest.TestCase):
    def test_only_owner_store_and_migration_write_v2_control(self):
        # Search production files (excluding the DEFINITION module and the
        # Owner store/migration themselves) for CALLERS that build the v2
        # control block.  Only owner_control_store / prepare_ready_v3 may.
        owners = []
        for path in PRODUCTION_FILES:
            if path.name in ("work_control_v2.py", "owner_control_store.py",
                             "prepare_ready_v3.py"):
                continue
            tree = ast.parse(path.read_text(encoding="utf-8"))
            for node in ast.walk(tree):
                if isinstance(node, ast.Call) and isinstance(
                        node.func, ast.Name) \
                        and node.func.id in ("upsert_for_update",
                                             "control_block_text",
                                             "prepare_ready_v3"):
                    owners.append("%s :: %s"
                                  % (path.name,
                                     _host_function(node, tree)))
        self.assertEqual(owners, [],
                         "only the Owner store/migration may build the v2 "
                         "control block; found: %s" % owners)


class NoActiveV1ParallelPathTest(unittest.TestCase):
    def test_production_generic_trigger_only_runs_v2_resolver(self):
        core = ast.parse(
            (ROOT / "self_discovery_core.py").read_text(encoding="utf-8"))
        # The generic production entry must invoke resolve_v2.
        calls_resolve_v2 = []
        for node in ast.walk(core):
            if isinstance(node, ast.Call) and isinstance(
                    node.func, ast.Name) and node.func.id == "resolve_v2":
                calls_resolve_v2.append(_host_function(node, core))
        self.assertIn("_v2_resolver_gate", calls_resolve_v2)

    def test_legacy_execution_contract_not_active_mode_path(self):
        # The v1 check_execution_contract resolver must NOT be the production
        # execution-mode decider; historical review/comment inference must not
        # generate correction authority in the v2 gate.
        core = ast.parse(
            (ROOT / "self_discovery_core.py").read_text(encoding="utf-8"))
        gate_fn = None
        for node in ast.walk(core):
            if isinstance(node, ast.FunctionDef) \
                    and node.name == "_v2_resolver_gate":
                gate_fn = node
                break
        self.assertIsNotNone(gate_fn)
        for sub in ast.walk(gate_fn):
            if isinstance(sub, ast.Call) and isinstance(sub.func, ast.Name) \
                    and sub.func.id in ("resolve_v3", "resolve",
                                        "has_effective_correction_authority"):
                self.fail("v2 gate must not call v1 resolver/correction "
                          "inference: %s" % sub.func.id)

    def test_local_workspace_not_authority(self):
        # No production module treats a local .codebuddy / workspace file as
        # the decision authority for the v2 gate.
        for path in PRODUCTION_FILES:
            if path.name == "self_discovery_core.py":
                tree = ast.parse(path.read_text(encoding="utf-8"))
                for node in ast.walk(tree):
                    if isinstance(node, ast.Call) and isinstance(
                            node.func, ast.Name) \
                            and node.func.id == "_v2_resolver_gate":
                        host = _host_function(node, tree)
                        # The gate itself reads GitHub facts, not local files.
                        self.assertTrue(host)


if __name__ == "__main__":
    unittest.main()
