#!/usr/bin/env python3
"""Tests for check_git_delivery_boundaries (AT-07B, Issue #1307).

Every test builds an isolated temp fixture (copy of the real .agents registry +
skills + AGENTS.md) so no canonical file is mutated. Positive fixtures run the
whole checker; negative fixtures inject a single drift and assert the stable GDB
error code actually fires (never a metadata-only substitution). Adapter
mismatches are simulated through an in-memory fake renderer. All subprocesses
are zero-write and leave no bytecode (run with ``python -B``), and the full-tree
relative-path -> sha256 snapshot proves zero write.
"""
from __future__ import annotations

import hashlib
import json
import shutil
import subprocess
import sys
import unittest
from pathlib import Path
from unittest import mock

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import check_git_delivery_boundaries  # noqa: E402

REPO_ROOT = ROOT.parents[1]
SKILL_PATHS = {
    "branch-lifecycle": ".agents/skills/branch-lifecycle/SKILL.md",
    "git-commit": ".agents/skills/git-commit/SKILL.md",
    "pr": ".agents/skills/pr/SKILL.md",
    "code-review": ".agents/skills/code-review/SKILL.md",
    "owner-gate": ".agents/skills/owner-gate/SKILL.md",
}


def _snapshot_tree(root: Path) -> dict[str, str]:
    state: dict[str, str] = {}
    for path in root.rglob("*"):
        if path.is_file():
            rel = str(path.relative_to(root)).replace("\\", "/")
            state[rel] = hashlib.sha256(path.read_bytes()).hexdigest()
    return {k: state[k] for k in sorted(state)}


def _build_fixture() -> Path:
    import tempfile as _tempfile

    tmp = Path(_tempfile.mkdtemp(prefix="hy-git-delivery-"))
    shutil.copytree(REPO_ROOT / ".agents", tmp / ".agents")
    if (REPO_ROOT / "AGENTS.md").exists():
        (tmp / "AGENTS.md").write_text(
            (REPO_ROOT / "AGENTS.md").read_text(encoding="utf-8"), encoding="utf-8")
    return tmp


def _codes(reporter) -> set[str]:
    return {item.code for item in reporter.items if item.severity == "ERROR"}


class _FakeRender:
    def __init__(self, *, blocked=False, diagnostics=(), receipt=None):
        self.blocked = blocked
        self.diagnostics = list(diagnostics)
        self.receipt = receipt or {}


class GitDeliveryBoundariesTest(unittest.TestCase):
    def setUp(self) -> None:
        self.fx = _build_fixture()
        self.reporter = check_git_delivery_boundaries.check(self.fx)
        self.free = _codes(self.reporter)

    def tearDown(self) -> None:
        shutil.rmtree(self.fx, ignore_errors=True)

    def _skill(self, skill_id: str) -> Path:
        return self.fx / SKILL_PATHS[skill_id]

    def _read(self, path: Path) -> str:
        return path.read_text(encoding="utf-8")

    def _write(self, path: Path, text: str) -> None:
        path.write_text(text, encoding="utf-8")

    def _replace_skill(self, skill_id: str, old: str, new: str) -> None:
        path = self._skill(skill_id)
        self._write(path, self._read(path).replace(old, new))

    def _registry_data(self) -> dict:
        return json.loads(self._read(self.fx / ".agents/registry.json"))

    def _save_registry(self, data: dict) -> None:
        text = json.dumps(data, ensure_ascii=False, separators=(",", ":")) + "\r\n"
        (self.fx / ".agents/registry.json").write_text(text, encoding="utf-8")

    def _errors_after(self) -> set[str]:
        return _codes(check_git_delivery_boundaries.check(self.fx))

    # --- 正例 ---------------------------------------------------------------
    def test_positive_contract_clean(self) -> None:
        self.assertEqual(set(), self.free, sorted(self.free))

    def test_total_below_base(self) -> None:
        total = sum(self._skill(s).stat().st_size for s in SKILL_PATHS)
        self.assertLess(total, check_git_delivery_boundaries.BASE_TOTAL)

    def test_hash_evidence_reported(self) -> None:
        infos = {i.code for i in self.reporter.items if i.severity == "INFO"}
        self.assertIn("GDB090", infos)
        self.assertEqual(5, sum(1 for i in self.reporter.items if i.code == "GDB090"))

    # --- 越权回归：branch-lifecycle -------------------------------------------
    def test_branch_claims_merge(self) -> None:
        text = self._read(self._skill("branch-lifecycle"))
        purpose = text.split("## Purpose", 1)[1].split("## When to use", 1)[0]
        self._write(self._skill("branch-lifecycle"),
                    text.replace(purpose, purpose + "\n本 Skill 负责执行合并。\n", 1))
        self.assertIn("GDB045", self._errors_after())

    def test_branch_claims_commit(self) -> None:
        text = self._read(self._skill("branch-lifecycle"))
        purpose = text.split("## Purpose", 1)[1].split("## When to use", 1)[0]
        self._write(self._skill("branch-lifecycle"),
                    text.replace(purpose, purpose + "\n本 Skill 负责形成 Commit。\n", 1))
        self.assertIn("GDB040", self._errors_after())

    # --- 越权回归：git-commit -------------------------------------------------
    def test_git_commit_claims_push_main(self) -> None:
        text = self._read(self._skill("git-commit"))
        purpose = text.split("## Purpose", 1)[1].split("## When to use", 1)[0]
        self._write(self._skill("git-commit"),
                    text.replace(purpose, purpose + "\n本 Skill 推送到 main。\n", 1))
        self.assertIn("GDB051", self._errors_after())

    def test_git_commit_claims_create_pr(self) -> None:
        text = self._read(self._skill("git-commit"))
        purpose = text.split("## Purpose", 1)[1].split("## When to use", 1)[0]
        self._write(self._skill("git-commit"),
                    text.replace(purpose, purpose + "\n本 Skill 负责创建 PR。\n", 1))
        self.assertIn("GDB052", self._errors_after())

    # --- 越权回归：pr ---------------------------------------------------------
    def test_pr_claims_self_approve(self) -> None:
        text = self._read(self._skill("pr"))
        purpose = text.split("## Purpose", 1)[1].split("## When to use", 1)[0]
        self._write(self._skill("pr"),
                    text.replace(purpose, purpose + "\n本 Skill 自行批准 Owner Gate。\n", 1))
        self.assertIn("GDB062", self._errors_after())

    def test_pr_claims_validation(self) -> None:
        text = self._read(self._skill("pr"))
        outputs = text.split("## Outputs", 1)[1].split("## Contract", 1)[0]
        self._write(self._skill("pr"),
                    text.replace(outputs, outputs + "\n本 Skill 生成 Validation 结论。\n", 1))
        self.assertIn("GDB060", self._errors_after())

    # --- 越权回归：code-review ------------------------------------------------
    def test_code_review_claims_approve(self) -> None:
        text = self._read(self._skill("code-review"))
        purpose = text.split("## Purpose", 1)[1].split("## When to use", 1)[0]
        self._write(self._skill("code-review"),
                    text.replace(purpose, purpose + "\n本 Skill 负责 approve PR。\n", 1))
        self.assertIn("GDB071", self._errors_after())

    def test_code_review_claims_modify_code(self) -> None:
        text = self._read(self._skill("code-review"))
        purpose = text.split("## Purpose", 1)[1].split("## When to use", 1)[0]
        self._write(self._skill("code-review"),
                    text.replace(purpose, purpose + "\n本 Skill 修改代码。\n", 1))
        self.assertIn("GDB070", self._errors_after())

    # --- 越权回归：owner-gate ------------------------------------------------
    def test_owner_gate_forged_approval(self) -> None:
        text = self._read(self._skill("owner-gate"))
        purpose = text.split("## Purpose", 1)[1].split("## When to use", 1)[0]
        self._write(self._skill("owner-gate"),
                    text.replace(purpose, purpose + "\n本 Skill 把 pending 改为 approved。\n", 1))
        self.assertIn("GDB080", self._errors_after())

    def test_owner_gate_missing_state(self) -> None:
        for state in ("not-required", "pending", "approved", "approved-with-boundary",
                      "blocked", "needs-clarification"):
            with self.subTest(state=state):
                fx = _build_fixture()
                try:
                    text = (fx / SKILL_PATHS["owner-gate"]).read_text(encoding="utf-8")
                    (fx / SKILL_PATHS["owner-gate"]).write_text(
                        text.replace(state, "GATESTATE"), encoding="utf-8")
                    self.assertIn("GDB082", _codes(check_git_delivery_boundaries.check(fx)))
                finally:
                    shutil.rmtree(fx, ignore_errors=True)

    # --- metadata / handoff 非法 ----------------------------------------------
    def test_missing_contract_field(self) -> None:
        self._replace_skill("pr", "ownership: pr-delivery-lifecycle",
                            "ownership2: pr-delivery-lifecycle")
        self.assertIn("GDB006", self._errors_after())

    def test_duplicate_produces(self) -> None:
        self._replace_skill("pr", "produces: pr-record", "produces: commit-record")
        self.assertIn("GDB009", self._errors_after())

    def test_handoff_self_loop(self) -> None:
        self._replace_skill("owner-gate", "handoff_to: atomic-task-gate|branch-lifecycle|coding|validation|pr|release-executor",
                            "handoff_to: atomic-task-gate|owner-gate|coding|validation|pr|release-executor")
        self.assertIn("GDB018", self._errors_after())

    def test_handoff_unknown_skill(self) -> None:
        self._replace_skill("branch-lifecycle",
                            "handoff_to: coding|git-commit|pr|branch-cleanup|owner-gate",
                            "handoff_to: coding|git-commit|pr|branch-cleanup|owner-gate|mystery")
        self.assertIn("GDB017", self._errors_after())

    # --- redirect / branch-cleanup 冻结 --------------------------------------
    def test_redirect_replaced_by_drift(self) -> None:
        data = self._registry_data()
        for s in data["skills"]:
            if s["id"] == "pr-review":
                s["replaced_by"] = "pr"
        self._save_registry(data)
        self.assertIn("GDB022", self._errors_after())

    def test_redirect_front_matter_drift(self) -> None:
        data = self._registry_data()
        path_value = next(s["path"] for s in data["skills"] if s["id"] == "pr-review")
        path = self.fx / path_value
        text = self._read(path)
        self._write(path, text.replace("replaced_by: code-review", "replaced_by: pr"))
        self.assertIn("GDB023", self._errors_after())

    def test_redirect_regains_steps_fails(self) -> None:
        data = self._registry_data()
        path_value = next(s["path"] for s in data["skills"] if s["id"] == "pr-review")
        path = self.fx / path_value
        self._write(path, self._read(path) + "\n## Steps\n1. Independent logic.\n")
        self.assertIn("GDB024", self._errors_after())

    def test_branch_cleanup_must_stay_restricted(self) -> None:
        data = self._registry_data()
        for s in data["skills"]:
            if s["id"] == "branch-cleanup":
                s["status"] = "active"
        self._save_registry(data)
        self.assertIn("GDB026", self._errors_after())

    # --- git_policy 冻结 ------------------------------------------------------
    def test_git_policy_branch_types_drift(self) -> None:
        data = self._registry_data()
        data["governance_policies"]["git_policy"]["branch_types"] = ["feat", "fix"]
        self._save_registry(data)
        self.assertIn("GDB030", self._errors_after())

    def test_git_policy_field_order_drift(self) -> None:
        data = self._registry_data()
        gp = data["governance_policies"]["git_policy"]
        gp["new_field"] = True  # appended key breaks the frozen field order
        self._save_registry(data)
        self.assertIn("GDB029", self._errors_after())

    # --- 结构 / 场景 漂移 ------------------------------------------------------
    def test_route_skills_order_drift(self) -> None:
        data = self._registry_data()
        for r in data["task_routes"]:
            if r.get("id") == "code.cpp":
                r["skills"] = list(reversed(r["skills"]))
        self._save_registry(data)
        self.assertIn("GDB033", self._errors_after())

    def test_skill_lifecycle_drift(self) -> None:
        data = self._registry_data()
        for s in data["skills"]:
            if s.get("id") == "pr":
                s["risk"] = "low"
        self._save_registry(data)
        self.assertIn("GDB033", self._errors_after())

    # --- governance 原顺序唯一增加校验 ----------------------------------------
    def test_governance_delete_existing_check(self) -> None:
        data = self._registry_data()
        for s in data.get("validation_profiles", []):
            if isinstance(s, dict) and s.get("id") == "governance":
                s["required_checks"] = [
                    c for c in s.get("required_checks", []) if "check_text_encoding.py" not in c
                ]
        self._save_registry(data)
        self.assertIn("GDB081", self._errors_after())

    def test_governance_reorder_existing_check(self) -> None:
        data = self._registry_data()
        for s in data.get("validation_profiles", []):
            if isinstance(s, dict) and s.get("id") == "governance":
                checks = list(s.get("required_checks", []))
                i = next(i for i, c in enumerate(checks) if "check_text_encoding.py" in c)
                j = next(i for i, c in enumerate(checks) if "check_agent_context.py" in c)
                checks[i], checks[j] = checks[j], checks[i]
                s["required_checks"] = checks
        self._save_registry(data)
        self.assertIn("GDB081", self._errors_after())

    # --- Adapter blocked / receipt 不一致 ------------------------------------
    def test_adapter_blocked(self) -> None:
        with mock.patch.object(
            check_git_delivery_boundaries, "render_agent_adapter",
            return_value=_FakeRender(blocked=True, diagnostics=["boom"]),
        ):
            self.assertIn("GDB038", self._errors_after())

    def test_adapter_receipt_missing_fields(self) -> None:
        with mock.patch.object(
            check_git_delivery_boundaries, "render_agent_adapter",
            return_value=_FakeRender(receipt={"projection_payload_hash": "0" * 64}),
        ):
            self.assertIn("GDB047", self._errors_after())

    def test_adapter_receipt_wrong_bytes(self) -> None:
        with mock.patch.object(
            check_git_delivery_boundaries, "render_agent_adapter",
            return_value=_FakeRender(receipt={
                "projection_schema_version": 2, "route": "code.cpp", "phase": "implement",
                "projection_payload_hash": "0" * 64, "projection_payload_unique_bytes": 999,
            }),
        ):
            self.assertIn("GDB048", self._errors_after())

    # --- CLI 确定性 + 完整树零写入快照 ----------------------------------------
    def test_cli_deterministic(self) -> None:
        cmd = [sys.executable, "-B", str(ROOT / "check_git_delivery_boundaries.py"),
               "--repo-root", str(self.fx)]
        r1 = subprocess.run(cmd, capture_output=True)
        r2 = subprocess.run(cmd, capture_output=True)
        self.assertEqual(0, r1.returncode, r1.stdout.decode("utf-8", "replace"))
        self.assertEqual(r1.stdout, r2.stdout, "stdout differs across runs")
        self.assertEqual(r1.stderr, r2.stderr, "stderr differs across runs")

    def test_full_tree_zero_write_snapshot(self) -> None:
        fx = _build_fixture()
        try:
            before = _snapshot_tree(fx)
            for _ in range(2):
                subprocess.run(
                    [sys.executable, "-B", str(ROOT / "check_git_delivery_boundaries.py"),
                     "--repo-root", str(fx)],
                    capture_output=True,
                )
            after = _snapshot_tree(fx)
            self.assertEqual(before, after, "checker created/deleted/modified files")
            for rel in after:
                if rel.endswith(".pyc") or "__pycache__" in rel:
                    self.fail(f"bytecode left behind: {rel}")
        finally:
            shutil.rmtree(fx, ignore_errors=True)

    def test_checker_runs_clean_on_real_repo(self) -> None:
        result = subprocess.run(
            [sys.executable, "-B", str(ROOT / "check_git_delivery_boundaries.py"),
             "--repo-root", str(REPO_ROOT)],
            capture_output=True,
        )
        self.assertEqual(0, result.returncode, result.stdout.decode("utf-8", "replace") + result.stderr.decode("utf-8", "replace"))


if __name__ == "__main__":
    unittest.main()
