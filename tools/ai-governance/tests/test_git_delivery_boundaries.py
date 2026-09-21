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

    def test_total_within_f28_contract_baseline(self) -> None:
        # F28 #2812 contract migration: the frozen baseline now tracks the
        # migrated Skill bodies, so the invariant is "no unrelated expansion"
        # (the total must stay within the F28 baseline) instead of "must be
        # shorter than a multi-year-old snapshot".
        total = sum(self._skill(s).stat().st_size for s in SKILL_PATHS)
        self.assertLessEqual(total, check_git_delivery_boundaries.BASE_TOTAL)

    def test_hash_evidence_reported(self) -> None:
        infos = {i.code for i in self.reporter.items if i.severity == "INFO"}
        self.assertIn("GDB090", infos)
        self.assertEqual(5, sum(1 for i in self.reporter.items if i.code == "GDB090"))

    # --- F4: 机械 rebaseline 后 frozen baseline 与当前 head 一致 ------------
    def test_frozen_baseline_matches_current_head(self) -> None:
        # BASE_STRUCT_HASH 必须等于当前 registry 的结构投影。
        data = self._registry_data()
        fp = check_git_delivery_boundaries._struct_fingerprint(data)
        self.assertEqual(
            fp, check_git_delivery_boundaries.BASE_STRUCT_HASH,
            "BASE_STRUCT_HASH 未同步到当前 main + AT-08 lifecycle 终态",
        )
        # BASE_GOVERNANCE_CHECKS 必须等于当前 governance checks 去掉本 checker 自身。
        gov = check_git_delivery_boundaries._governance_checks(data)
        non_checker = [c for c in gov if "check_git_delivery_boundaries.py" not in c]
        self.assertEqual(
            list(non_checker), list(check_git_delivery_boundaries.BASE_GOVERNANCE_CHECKS),
            "BASE_GOVERNANCE_CHECKS 未同步到当前 governance profile 终态",
        )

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
        data["governance_policies"]["git_policy"]["commit_types"] = ["feat", "fix"]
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
        self.assertIn("GDB333", self._errors_after())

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
        self.assertIn("GDB333", self._errors_after())

    # --- Adapter blocked / receipt 不一致 ------------------------------------
    def test_adapter_blocked(self) -> None:
        with mock.patch.object(
            check_git_delivery_boundaries, "render_agent_adapter",
            return_value=_FakeRender(blocked=True, diagnostics=["boom"]),
        ):
            self.assertIn("GDB200", self._errors_after())

    def test_adapter_receipt_missing_fields(self) -> None:
        with mock.patch.object(
            check_git_delivery_boundaries, "render_agent_adapter",
            return_value=_FakeRender(receipt={"projection_payload_hash": "0" * 64}),
        ):
            self.assertIn("GDB209", self._errors_after())

    def test_adapter_receipt_wrong_bytes(self) -> None:
        with mock.patch.object(
            check_git_delivery_boundaries, "render_agent_adapter",
            return_value=_FakeRender(receipt={
                "projection_schema_version": 2, "route": "code.cpp", "phase": "implement",
                "projection_payload_hash": "0" * 64, "projection_payload_unique_bytes": 999,
            }),
        ):
            self.assertIn("GDB210", self._errors_after())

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


# ---------------------------------------------------------------------------
# R2 / R6: pure, fixture-based Git delivery policy evaluator tests. Each test
# asserts on the Decision object (code + ok), not only a presence set, so a
# same-code error elsewhere cannot cause a false pass (R5).
# ---------------------------------------------------------------------------
m = check_git_delivery_boundaries


def _valid_owner(state="approved", **kw) -> m.OwnerRecord:
    base = dict(state=state, maker="po", source="github", applies_to="1307",
                boundary="merge", expires_at=None)
    base.update(kw)
    return m.OwnerRecord(**base)


def _ready_state(**kw) -> m.DeliveryState:
    base = dict(
        issue_id="1307",
        branches=[m.BranchFact(name="governance/1307-git-delivery-boundaries")],
        open_prs=1,
        pr_is_draft=False,
        current_head="abc123",
        validation=m.Evidence(head="abc123", valid=True, blocking_findings=False),
        review=m.Evidence(head="abc123", valid=True, blocking_findings=False),
    )
    base.update(kw)
    return m.DeliveryState(**base)


class GitDeliveryPolicyTest(unittest.TestCase):
    # --- branch name ------------------------------------------------------
    def test_branch_name_valid(self) -> None:
        # F28 (#2812): NEW work uses the declared branch classes only.
        for name in ("feature/1307-git-delivery-boundaries",
                     "hotfix/1307-legacy-carrier-repair",
                     "release/1.2.3.4", "release/ads-v4.0"):
            with self.subTest(name=name):
                st = m.DeliveryState(branches=[m.BranchFact(name=name)])
                d = m.evaluate_branch_name(st)
                self.assertTrue(d.ok, name)
                self.assertEqual("", d.code)

    def test_old_flat_prefix_is_only_grandfathered_legacy(self) -> None:
        name = "governance/2689-V3REF-R4-LEGACY-RETIREMENT"
        flat = m.DeliveryState(branches=[m.BranchFact(name=name)])
        self.assertEqual("GDB300", m.evaluate_branch_name(flat).code)
        legacy = m.DeliveryState(branches=[m.BranchFact(
            name=name, is_legacy=True, grandfathered=True)])
        self.assertTrue(m.evaluate_branch_name(legacy).ok)
        unclassified = m.DeliveryState(branches=[m.BranchFact(
            name=name, is_legacy=True, grandfathered=False)])
        self.assertEqual("GDB300", m.evaluate_branch_name(unclassified).code)

    def test_branch_name_illegal(self) -> None:
        st = m.DeliveryState(branches=[m.BranchFact(name="main")])
        d = m.evaluate_branch_name(st)
        self.assertFalse(d.ok)
        self.assertEqual("GDB300", d.code)

    def test_legacy_grandfathered_allowed(self) -> None:
        st = m.DeliveryState(branches=[m.BranchFact(name="old-branch", is_legacy=True, grandfathered=True)])
        d = m.evaluate_branch_name(st)
        self.assertTrue(d.ok)

    def test_legacy_not_grandfathered_blocked(self) -> None:
        st = m.DeliveryState(branches=[m.BranchFact(name="old-branch", is_legacy=True, grandfathered=False)])
        d = m.evaluate_branch_name(st)
        self.assertFalse(d.ok)
        self.assertEqual("GDB300", d.code)

    # --- one-issue activity ----------------------------------------------
    def test_duplicate_active_branch(self) -> None:
        st = m.DeliveryState(issue_id="1",
                             branches=[m.BranchFact(name="governance/1-a"), m.BranchFact(name="governance/1-b")])
        ds = m.evaluate_one_issue_activity(st)
        self.assertIn("GDB302", [d.code for d in ds])

    def test_duplicate_open_pr(self) -> None:
        st = m.DeliveryState(issue_id="1", open_prs=2,
                             branches=[m.BranchFact(name="governance/1-a")])
        ds = m.evaluate_one_issue_activity(st)
        self.assertIn("GDB303", [d.code for d in ds])

    def test_supersedes_legal(self) -> None:
        st = m.DeliveryState(issue_id="1", open_prs=1, supersedes_clear=True, old_pr_closed=True,
                             branches=[m.BranchFact(name="governance/1-a"), m.BranchFact(name="governance/1-b")])
        ds = m.evaluate_one_issue_activity(st)
        self.assertTrue(all(d.ok for d in ds))

    def test_supersedes_without_old_pr_closed_blocked(self) -> None:
        st = m.DeliveryState(issue_id="1", supersedes_clear=True, old_pr_closed=False,
                             branches=[m.BranchFact(name="governance/1-a"), m.BranchFact(name="governance/1-b")])
        ds = m.evaluate_one_issue_activity(st)
        self.assertIn("GDB304", [d.code for d in ds])

    # --- mergeability ------------------------------------------------------
    def test_behind_main_not_blocking(self) -> None:
        st = m.DeliveryState(behind_main=True)
        d = m.evaluate_mergeability(st)
        self.assertTrue(d.ok)
        self.assertEqual("GDB328", d.code)

    def test_conflict_blocked(self) -> None:
        st = m.DeliveryState(conflict=True)
        d = m.evaluate_mergeability(st)
        self.assertFalse(d.ok)
        self.assertEqual("GDB305", d.code)

    def test_diverged_blocked(self) -> None:
        st = m.DeliveryState(diverged=True)
        d = m.evaluate_mergeability(st)
        self.assertFalse(d.ok)
        self.assertEqual("GDB306", d.code)

    def test_non_fast_forward_blocked(self) -> None:
        st = m.DeliveryState(non_fast_forward=True)
        d = m.evaluate_mergeability(st)
        self.assertFalse(d.ok)
        self.assertEqual("GDB307", d.code)

    # --- force -------------------------------------------------------------
    def test_force_blocked(self) -> None:
        st = m.DeliveryState(force=True)
        d = m.evaluate_force(st)
        self.assertFalse(d.ok)
        self.assertEqual("GDB308", d.code)

    def test_force_with_lease_blocked(self) -> None:
        st = m.DeliveryState(force_with_lease=True)
        d = m.evaluate_force(st)
        self.assertFalse(d.ok)
        self.assertEqual("GDB309", d.code)

    def test_force_with_valid_override_allowed(self) -> None:
        st = m.DeliveryState(force=True, issue_id="1307",
                             force_override=_valid_owner(boundary="force-push"))
        d = m.evaluate_force(st)
        self.assertTrue(d.ok)

    # --- F2: force override must bind the exact issue + operation ----------
    def _force_owner(self, **kw) -> m.OwnerRecord:
        base = dict(state="approved", maker="po", source="github", applies_to="1307",
                    boundary="force-push", expires_at=None)
        base.update(kw)
        return m.OwnerRecord(**base)

    def test_force_wrong_issue(self) -> None:
        st = m.DeliveryState(force=True, issue_id="1307",
                             force_override=self._force_owner(applies_to="9999"))
        d = m.evaluate_force(st)
        self.assertFalse(d.ok)
        self.assertEqual("GDB331", d.code)

    def test_force_with_lease_wrong_issue(self) -> None:
        st = m.DeliveryState(force_with_lease=True, issue_id="1307",
                             force_override=self._force_owner(applies_to="9999"))
        d = m.evaluate_force(st)
        self.assertFalse(d.ok)
        self.assertEqual("GDB331", d.code)

    def test_force_wrong_operation_boundary(self) -> None:
        st = m.DeliveryState(force=True, issue_id="1307",
                             force_override=self._force_owner(boundary="force-with-lease"))
        d = m.evaluate_force(st)
        self.assertFalse(d.ok)
        self.assertEqual("GDB332", d.code)

    def test_force_with_lease_boundary_must_cover_lease(self) -> None:
        st = m.DeliveryState(force_with_lease=True, issue_id="1307",
                             force_override=self._force_owner(boundary="force-push"))
        d = m.evaluate_force(st)
        self.assertFalse(d.ok)
        self.assertEqual("GDB332", d.code)

    def test_force_with_lease_valid_exact_override(self) -> None:
        st = m.DeliveryState(force_with_lease=True, issue_id="1307",
                             force_override=self._force_owner(boundary="force-with-lease"))
        d = m.evaluate_force(st)
        self.assertTrue(d.ok)

    def test_force_expired_override(self) -> None:
        st = m.DeliveryState(force=True, issue_id="1307", now_iso="2026-08-08T00:00:00",
                             force_override=self._force_owner(expires_at="2026-08-07T00:00:00"))
        d = m.evaluate_force(st)
        self.assertFalse(d.ok)
        self.assertEqual("GDB323", d.code)

    def test_force_pending_override(self) -> None:
        st = m.DeliveryState(force=True, issue_id="1307",
                             force_override=self._force_owner(state="pending"))
        d = m.evaluate_force(st)
        self.assertFalse(d.ok)
        self.assertEqual("GDB324", d.code)

    # --- Ready gate --------------------------------------------------------
    def test_draft_allowed_without_validation(self) -> None:
        st = m.DeliveryState(pr_is_draft=True)
        d = m.evaluate_ready_gate(st)
        self.assertTrue(d.ok)

    def test_ready_missing_validation(self) -> None:
        st = _ready_state(validation=m.Evidence(head="abc123", valid=False))
        d = m.evaluate_ready_gate(st)
        self.assertFalse(d.ok)
        self.assertEqual("GDB313", d.code)

    def test_ready_stale_validation(self) -> None:
        st = _ready_state(validation=m.Evidence(head="old", valid=True, blocking_findings=False))
        d = m.evaluate_ready_gate(st)
        self.assertFalse(d.ok)
        self.assertEqual("GDB313", d.code)

    def test_ready_blocking_review(self) -> None:
        st = _ready_state(review=m.Evidence(head="abc123", valid=True, blocking_findings=True))
        d = m.evaluate_ready_gate(st)
        self.assertFalse(d.ok)
        self.assertEqual("GDB312", d.code)

    def test_ready_stale_review(self) -> None:
        st = _ready_state(review=m.Evidence(head="old", valid=True, blocking_findings=False))
        d = m.evaluate_ready_gate(st)
        self.assertFalse(d.ok)
        self.assertEqual("GDB314", d.code)

    def test_ready_satisfied(self) -> None:
        d = m.evaluate_ready_gate(_ready_state())
        self.assertTrue(d.ok)

    # --- merge authorization ----------------------------------------------
    def test_merge_wrong_method(self) -> None:
        # F28 (#2812): the canonical merge method is ``merge``; squash/rebase are
        # forbidden canonical edges and fail closed in the policy evaluator.
        for method in ("squash", "rebase"):
            with self.subTest(method=method):
                st = _ready_state(merge=m.MergeRequest(
                    method=method, expected_head="abc123", current_head="abc123"))
                d = m.evaluate_merge_method(st)
                self.assertFalse(d.ok)
                self.assertEqual("GDB348", d.code)
        ok = _ready_state(merge=m.MergeRequest(
            method="merge", expected_head="abc123", current_head="abc123"))
        self.assertTrue(m.evaluate_merge_method(ok).ok)

    def test_merge_expected_head_missing(self) -> None:
        st = _ready_state(merge=m.MergeRequest(method="squash", expected_head=None, current_head="abc123"))
        d = m.evaluate_merge_authorization(st)
        self.assertFalse(d.ok)
        self.assertEqual("GDB317", d.code)

    def test_merge_expected_head_mismatch(self) -> None:
        st = _ready_state(merge=m.MergeRequest(method="squash", expected_head="xyz", current_head="abc123"))
        d = m.evaluate_merge_authorization(st)
        self.assertFalse(d.ok)
        self.assertEqual("GDB318", d.code)

    def test_merge_no_authorization(self) -> None:
        st = _ready_state(merge=m.MergeRequest(method="squash", expected_head="abc123", current_head="abc123"))
        d = m.evaluate_merge_authorization(st)
        self.assertFalse(d.ok)
        self.assertEqual("GDB319", d.code)

    def test_merge_valid(self) -> None:
        st = _ready_state(merge=m.MergeRequest(
            method="squash", expected_head="abc123", current_head="abc123",
            authorization_record=_valid_owner()))
        d = m.evaluate_merge_authorization(st)
        self.assertTrue(d.ok)

    # --- owner record ------------------------------------------------------
    def test_owner_illegal_state(self) -> None:
        st = m.DeliveryState(issue_id="1307")
        d = m.evaluate_owner_record(_valid_owner(state="PASS"), st)
        self.assertFalse(d.ok)
        self.assertEqual("GDB319", d.code)

    def test_owner_missing_maker(self) -> None:
        st = m.DeliveryState(issue_id="1307")
        d = m.evaluate_owner_record(_valid_owner(maker=""), st)
        self.assertFalse(d.ok)
        self.assertEqual("GDB320", d.code)

    def test_owner_missing_source(self) -> None:
        st = m.DeliveryState(issue_id="1307")
        d = m.evaluate_owner_record(_valid_owner(source=""), st)
        self.assertFalse(d.ok)
        self.assertEqual("GDB321", d.code)

    def test_owner_over_boundary(self) -> None:
        st = m.DeliveryState(issue_id="1307")
        d = m.evaluate_owner_record(_valid_owner(applies_to="9999"), st)
        self.assertFalse(d.ok)
        self.assertEqual("GDB322", d.code)

    def test_owner_expired(self) -> None:
        st = m.DeliveryState(issue_id="1307", now_iso="2026-08-08T00:00:00")
        d = m.evaluate_owner_record(_valid_owner(expires_at="2026-08-07T00:00:00"), st)
        self.assertFalse(d.ok)
        self.assertEqual("GDB323", d.code)

    def test_owner_pending_cannot_authorize(self) -> None:
        st = m.DeliveryState(issue_id="1307")
        d = m.evaluate_owner_record(_valid_owner(state="pending"), st)
        self.assertFalse(d.ok)
        self.assertEqual("GDB324", d.code)

    def test_owner_valid(self) -> None:
        st = m.DeliveryState(issue_id="1307")
        d = m.evaluate_owner_record(_valid_owner(), st)
        self.assertTrue(d.ok)

    def test_owner_blocked_is_valid_state(self) -> None:
        # R1: blocked is a legal Owner Gate six-state conclusion (not an
        # illegal-state error), but it does not grant merge authorization.
        st = m.DeliveryState(issue_id="1307")
        d = m.evaluate_owner_record(_valid_owner(state="blocked"), st)
        self.assertFalse(d.ok)  # blocked does not grant merge
        self.assertEqual("GDB329", d.code)  # legal-but-not-authorizing, distinct from illegal GDB319

    # --- post-merge ---------------------------------------------------------
    def test_post_merge_issue_open(self) -> None:
        st = m.DeliveryState(post_merge=m.PostMergeFact(merged=True, issue_closed=False))
        ds = m.evaluate_post_merge(st)
        self.assertIn("GDB325", [d.code for d in ds])

    def test_post_merge_branch_remains(self) -> None:
        st = m.DeliveryState(post_merge=m.PostMergeFact(merged=True, issue_closed=True, source_branch_exists=True))
        ds = m.evaluate_post_merge(st)
        self.assertIn("GDB326", [d.code for d in ds])

    def test_post_merge_auto_delete_ok(self) -> None:
        st = m.DeliveryState(post_merge=m.PostMergeFact(merged=True, issue_closed=True, source_branch_exists=False))
        ds = m.evaluate_post_merge(st)
        self.assertTrue(all(d.ok for d in ds))


# ---------------------------------------------------------------------------
# F3: error-code uniqueness. Scans the checker source for every Reporter
# emission and every OVERSIGHT_CLAIMS code, and asserts no code is reused for a
# different semantic (cross-matrix collision). Same-code reuse is allowed only
# within one function / one clause with identical meaning (explicit allow-list).
# ---------------------------------------------------------------------------
import re as _re


class ErrorCodeUniquenessTest(unittest.TestCase):
    def test_no_cross_semantic_error_code_reuse(self) -> None:
        src = (ROOT / "check_git_delivery_boundaries.py").read_text(encoding="utf-8")
        # collect OVERSIGHT_CLAIMS codes (body-ownership matrix).
        oversight: dict[str, int] = {}
        for m in _re.finditer(r'"(GDB\d{3})"', src):
            code = m.group(1)
            # codes defined inside OVERSIGHT_CLAIMS tuple literals are line 255..285 block
            line = src[:m.start()].count("\n") + 1
            oversight[code] = oversight.get(code, 0) + 1
        # collect every Reporter.error / Reporter.info emission.
        emissions: dict[str, int] = {}
        for m in _re.finditer(r'reporter\.(?:error|info)\(\s*"(GDB\d{3})"', src):
            emissions[m.group(1)] = emissions.get(m.group(1), 0) + 1
        # codes that legitimately repeat because they appear both as a literal in
        # OVERSIGHT_CLAIMS mapping and as a Decision in the evaluator are only OK
        # if the mapping literal is the sole definition and the evaluator reuse is
        # the intended same-semantic caller. Track collisions explicitly.
        defined_codes = set(oversight)
        # A code is a cross-semantic collision if it is emitted by Reporter in more
        # than one *different* function. We approximate by counting distinct
        # enclosing `def `/method blocks per code.
        blocks: dict[str, set] = {}
        lines = src.splitlines()
        for m in _re.finditer(r'reporter\.(?:error|info)\(\s*"(GDB\d{3})"', src):
            code = m.group(1)
            lineno = src[:m.start()].count("\n")
            # find nearest preceding def/line
            func = "module"
            for i in range(lineno, -1, -1):
                if lines[i].startswith("def ") or (lines[i].strip().startswith("def ")):
                    func = lines[i].strip()
                    break
            blocks.setdefault(code, set()).add(func)
        collisions = [c for c, fns in blocks.items() if len(fns) > 1]
        # GDB325 appears twice inside evaluate_post_merge (same function, same
        # post-merge semantics) -> allowed. GDB319/322 legitimately repeat inside
        # evaluate_owner_record (same function). Allow those known same-semantic.
        allowed_multi = {"GDB325", "GDB319", "GDB322"}
        bad = [c for c in collisions if c not in allowed_multi]
        self.assertEqual([], bad, f"cross-semantic error codes reused: {bad}")
        # F3: GDB081 must NOT be used for governance drift; that is now GDB333.
        self.assertNotIn("GDB081", emissions)

    def test_governance_drift_uses_dedicated_code(self) -> None:
        src = (ROOT / "check_git_delivery_boundaries.py").read_text(encoding="utf-8")
        # governance required_checks drift must emit GDB333, never GDB081.
        self.assertIn('"GDB333"', src)
        # the GDB081 code remains only in OVERSIGHT_CLAIMS (owner-gate PASS claim).
        gdb081_uses = src.count("GDB081")
        self.assertEqual(1, gdb081_uses,
                         "GDB081 must be used exactly once (owner-gate PASS claim)")

    def test_f2_scope_boundary_codes_unique(self) -> None:
        src = (ROOT / "check_git_delivery_boundaries.py").read_text(encoding="utf-8")
        # count only actual emissions (Decision(False, "GDBxxx") / reporter.x("GDBxxx")),
        # excluding docstring/comment mentions.
        emit = _re.findall(r'(?:Decision\([^,]+,\s*"GDB\d{3}"|reporter\.(?:error|info)\(\s*"GDB\d{3}")', src)
        gdb331 = sum(1 for e in emit if "GDB331" in e)
        gdb332 = sum(1 for e in emit if "GDB332" in e)
        self.assertEqual(1, gdb331, "GDB331 must be unique (force scope mismatch)")
        self.assertEqual(1, gdb332, "GDB332 must be unique (force boundary mismatch)")


# --- R1 / R3 / R4 正文契约测试 ------------------------------------------------
class GitDeliveryBodyContractTest(unittest.TestCase):
    def setUp(self) -> None:
        self.fx = _build_fixture()

    def tearDown(self) -> None:
        shutil.rmtree(self.fx, ignore_errors=True)

    def _text(self, skill_id: str) -> str:
        return (self.fx / SKILL_PATHS[skill_id]).read_text(encoding="utf-8")

    def test_owner_gate_blocked_legal_and_pass_illegal(self) -> None:
        og = self._text("owner-gate")
        # blocked must appear as a legal six-state, PASS must be negated.
        self.assertIn("`blocked` 是冻结六态之一", og)
        self.assertIn("`PASS` 不属于", og)
        # no affirmative PASS conclusion in normative text.
        self.assertNotIn("结论：PASS", og)

    def test_pr_no_direct_branch_state_input(self) -> None:
        pr = self._text("pr")
        self.assertIn("本 Skill 不直接读取 `branch-state`", pr)
        # consumes must not list branch-state
        fm = pr.split("---", 2)[1]
        self.assertNotIn("branch-state", fm.split("produces: pr-record", 1)[0])

    def test_pr_phase_based_validation(self) -> None:
        pr = self._text("pr")
        self.assertIn("Draft/Ready", pr)
        self.assertIn("post-merge", pr)
        self.assertIn("MERGED", pr)

    # --- F1: pr Stop conditions must not re-block Draft creation -----------
    def test_pr_stop_conditions_do_not_block_draft(self) -> None:
        pr = self._text("pr")
        # extract the Stop conditions section body.
        stop = pr.split("## Stop conditions", 1)[1].split("## Handoff", 1)[0]
        # the missing-evidence clause must explicitly limit to Ready/merge.
        self.assertIn("只阻断 Ready/merge", stop)
        self.assertIn("不阻断创建或维护 Draft PR", stop)

    def test_code_review_findings_fields_present(self) -> None:
        cr = self._text("code-review")
        for field in ("ID", "Severity", "Object / Path", "Evidence",
                      "Required action", "Blocking", "Validation / Evidence gaps"):
            self.assertIn(field, cr)

    # --- F4: code-review findings table must be a pure placeholder ---------
    def test_code_review_template_is_placeholder_only(self) -> None:
        cr = self._text("code-review")
        # no fictional example rows.
        self.assertNotIn("src/foo.cpp", cr)
        self.assertNotIn("越界写入", cr)
        self.assertNotIn("第 42 行", cr)
        self.assertNotIn("加边界检查", cr)
        # placeholder tokens present.
        self.assertIn("<ID>", cr)
        self.assertIn("<Severity>", cr)
        self.assertIn("<Blocking>", cr)


class F28StrictGitFlowContractTest(unittest.TestCase):
    """F28 (#2812): ONE self-sufficient merge gate, deterministic disposition
    recency, exact tag identity, the real #2807 incident lock, the single
    completion-selector owner and the branch-lifecycle workflow contract."""

    HEAD = "a" * 40
    OLD = "b" * 40
    ISSUE = "2812"
    WORKFLOW = ".github/workflows/ai-branch-lifecycle.yml"

    def _evidence(self, head, blocking=False):
        return check_git_delivery_boundaries.Evidence(
            head=head, valid=True, blocking_findings=blocking)

    def _disp(self, role, state, positive, at, head=None):
        return check_git_delivery_boundaries.AuthorityDisposition(
            role=role, state=state, head=head or self.HEAD, positive=positive,
            recorded_at=at)

    def _merge(self, **over):
        base = dict(
            method="merge", expected_head=self.HEAD, current_head=self.HEAD,
            authorization_record=check_git_delivery_boundaries.OwnerRecord(
                state="approved", maker="HR-04", source="issue#2812",
                applies_to=self.ISSUE, boundary="merge eligible on exact head"),
            required_authority_roles=("HR-04", "HR-05"),
            dispositions=(self._disp("HR-04", "REVIEW_PASS", True,
                                     "2026-09-21T01:00:00Z"),
                          self._disp("HR-05", "ACCEPTED", True,
                                     "2026-09-21T02:00:00Z")),
            acceptance_required=True,
            acceptance=self._disp("HR-05", "ACCEPTED", True,
                                  "2026-09-21T02:00:00Z"),
        )
        base.update(over)
        return check_git_delivery_boundaries.MergeRequest(**base)

    def _state(self, **over):
        base = dict(issue_id=self.ISSUE, current_head=self.HEAD,
                    review=self._evidence(self.HEAD),
                    validation=self._evidence(self.HEAD), mergeable=True,
                    pr_is_draft=False,
                    branches=[self._branch("feature", "develop", "develop")],
                    merge=self._merge())
        base.update(over)
        return check_git_delivery_boundaries.DeliveryState(**base)

    def _branch(self, cls, base, target, method="merge", name="feature/2812-x"):
        return check_git_delivery_boundaries.BranchFact(
            name=name, branch_class=cls, base=base, target=target,
            merge_method=method)

    def _ok(self, state):
        return check_git_delivery_boundaries.evaluate_merge_eligibility(state).ok

    # --- 1..10: positive composition ------------------------------------- #
    def test_positive_merge_matrix(self) -> None:
        cases = {
            "feature->develop": self._branch("feature", "develop", "develop"),
            "release-product->main": self._branch("release", "develop", "main"),
            "release-ads->main": self._branch("release", "develop", "main"),
            "hotfix->main": self._branch("hotfix", "main", "main"),
            "controlled-main->develop": self._branch("main_sync", "main",
                                                     "develop"),
        }
        for label, fact in cases.items():
            with self.subTest(case=label):
                self.assertTrue(self._ok(self._state(branches=[fact])))

    def test_grandfathered_carrier_keeps_modern_topology(self) -> None:
        # F28 (#2812) §12/§46: grandfathering waives the legacy NAME only; the
        # carrier must still declare one modern semantic class and legal
        # base/target/merge method.
        legacy_name = "governance/2689-v3ref-r4-legacy-retirement"
        modern = check_git_delivery_boundaries.BranchFact(
            name=legacy_name, is_legacy=True, grandfathered=True,
            branch_class="feature", base="develop", target="develop",
            merge_method="merge")
        self.assertTrue(self._ok(self._state(branches=[modern])))
        no_class = check_git_delivery_boundaries.BranchFact(
            name=legacy_name, is_legacy=True, grandfathered=True)
        self.assertFalse(self._ok(self._state(branches=[no_class])))
        wrong_base = check_git_delivery_boundaries.BranchFact(
            name=legacy_name, is_legacy=True, grandfathered=True,
            branch_class="feature", base="main", target="develop",
            merge_method="merge")
        self.assertFalse(self._ok(self._state(branches=[wrong_base])))
        wrong_target = check_git_delivery_boundaries.BranchFact(
            name=legacy_name, is_legacy=True, grandfathered=True,
            branch_class="feature", base="develop", target="main",
            merge_method="merge")
        self.assertFalse(self._ok(self._state(branches=[wrong_target])))
        wrong_method = check_git_delivery_boundaries.BranchFact(
            name=legacy_name, is_legacy=True, grandfathered=True,
            branch_class="feature", base="develop", target="develop",
            merge_method="squash")
        self.assertFalse(self._ok(self._state(branches=[wrong_method])))
        implied = check_git_delivery_boundaries.BranchFact(
            name=legacy_name, is_legacy=True, grandfathered=False,
            branch_class="feature", base="develop", target="develop",
            merge_method="merge")
        self.assertFalse(self._ok(self._state(branches=[implied])))
        new_work = check_git_delivery_boundaries.BranchFact(
            name=legacy_name, is_legacy=True, grandfathered=True, new_work=True,
            branch_class="feature", base="develop", target="develop",
            merge_method="merge")
        self.assertFalse(self._ok(self._state(branches=[new_work])))

    # --- F28-004: omitted topology facts fail closed ------------------------ #
    def _edge(self, fact):
        return check_git_delivery_boundaries.evaluate_branch_edge(
            check_git_delivery_boundaries.DeliveryState(branches=[fact]))

    def test_missing_base_fails_closed(self) -> None:
        # GDB382: base is a required machine fact, never inferred from the name
        # and never defaulted from the class rule.
        decision = self._edge(self._branch("feature", "", "develop"))
        self.assertFalse(decision.ok)
        self.assertEqual("GDB382", decision.code)
        self.assertIn("base", decision.reason)

    def test_missing_target_fails_closed(self) -> None:
        decision = self._edge(self._branch("feature", "develop", ""))
        self.assertFalse(decision.ok)
        self.assertEqual("GDB382", decision.code)
        self.assertIn("target", decision.reason)

    def test_missing_branch_merge_method_fails_closed(self) -> None:
        decision = self._edge(self._branch("feature", "develop", "develop",
                                           method=""))
        self.assertFalse(decision.ok)
        self.assertEqual("GDB382", decision.code)
        self.assertIn("merge_method", decision.reason)

    def test_explicit_topology_positive_matrix(self) -> None:
        # Every semantic class passes only with explicit legal topology facts.
        cases = {
            "feature": self._branch("feature", "develop", "develop"),
            "release": self._branch("release", "develop", "main"),
            "hotfix": self._branch("hotfix", "main", "main"),
            "main_sync": self._branch("main_sync", "main", "develop"),
        }
        for label, fact in cases.items():
            with self.subTest(case=label):
                decision = self._edge(fact)
                self.assertTrue(decision.ok, decision.reason)

    def test_merge_gate_requires_explicit_topology_facts(self) -> None:
        # The ONE semantic merge gate is self-sufficient: omitting a topology
        # fact alone must block merge even though GitHub mergeable=true.
        missing = {
            "base": self._branch("feature", "", "develop"),
            "target": self._branch("feature", "develop", ""),
            "merge_method": self._branch("feature", "develop", "develop",
                                         method=""),
        }
        for label, fact in missing.items():
            with self.subTest(missing=label):
                decision = check_git_delivery_boundaries.evaluate_merge_eligibility(
                    self._state(branches=[fact]))
                self.assertFalse(decision.ok)
                self.assertEqual("GDB382", decision.code)

    def test_grandfather_does_not_waive_missing_topology(self) -> None:
        # Grandfathering waives the legacy NAME only: base/target/merge_method
        # stay mandatory for a grandfathered carrier.
        kwargs = dict(name="governance/2689-example", is_legacy=True,
                      grandfathered=True, branch_class="feature",
                      base="develop", target="develop", merge_method="merge")
        name_only = check_git_delivery_boundaries.BranchFact(**kwargs)
        self.assertTrue(self._edge(name_only).ok)
        for field_name in ("base", "target", "merge_method"):
            with self.subTest(missing=field_name):
                over = dict(kwargs)
                over[field_name] = ""
                decision = self._edge(check_git_delivery_boundaries.BranchFact(**over))
                self.assertFalse(decision.ok)
                self.assertEqual("GDB382", decision.code)

    # --- 11..31: negative matrix ------------------------------------------ #
    def test_negative_merge_matrix(self) -> None:
        cases = {
            "feature->main": self._state(branches=[self._branch(
                "feature", "develop", "main")]),
            "release->develop": self._state(branches=[self._branch(
                "release", "develop", "develop")]),
            "hotfix->develop": self._state(branches=[self._branch(
                "hotfix", "main", "develop")]),
            "hotfix-base-develop": self._state(branches=[self._branch(
                "hotfix", "develop", "main")]),
            "squash-method": self._state(merge=self._merge(method="squash")),
            "rebase-method": self._state(merge=self._merge(method="rebase")),
            "expected-head-missing": self._state(
                merge=self._merge(expected_head=None)),
            "expected-head-mismatch": self._state(
                merge=self._merge(expected_head=self.OLD)),
            "stale-validation": self._state(
                validation=self._evidence(self.OLD)),
            "stale-review-head": self._state(review=self._evidence(self.OLD)),
            "blocking-review": self._state(
                review=self._evidence(self.HEAD, blocking=True)),
            "missing-authority": self._state(merge=self._merge(
                dispositions=(self._disp("HR-04", "REVIEW_PASS", True,
                                         "2026-09-21T01:00:00Z"),))),
            "missing-acceptance": self._state(
                merge=self._merge(acceptance=None)),
            "acceptance-wrong-head": self._state(merge=self._merge(
                acceptance=self._disp("HR-05", "ACCEPTED", True,
                                      "2026-09-21T02:00:00Z", head=self.OLD))),
            "later-hold": self._state(merge=self._merge(dispositions=(
                self._disp("HR-04", "REVIEW_PASS", True, "2026-09-21T01:00:00Z"),
                self._disp("HR-04", "ENGINEERING_HOLD", False,
                           "2026-09-21T03:00:00Z"),
                self._disp("HR-05", "ACCEPTED", True,
                           "2026-09-21T02:00:00Z")))),
            "later-hold-reversed-input": self._state(merge=self._merge(
                dispositions=(
                    self._disp("HR-05", "ACCEPTED", True,
                               "2026-09-21T02:00:00Z"),
                    self._disp("HR-04", "ENGINEERING_HOLD", False,
                               "2026-09-21T03:00:00Z"),
                    self._disp("HR-04", "REVIEW_PASS", True,
                               "2026-09-21T01:00:00Z")))),
            "equal-time-ambiguity": self._state(merge=self._merge(dispositions=(
                self._disp("HR-04", "REVIEW_PASS", True, "2026-09-21T01:00:00Z"),
                self._disp("HR-04", "ENGINEERING_HOLD", False,
                           "2026-09-21T01:00:00Z"),
                self._disp("HR-05", "ACCEPTED", True,
                           "2026-09-21T02:00:00Z")))),
            "malformed-timestamp": self._state(merge=self._merge(dispositions=(
                self._disp("HR-04", "REVIEW_PASS", True, "yesterday"),
                self._disp("HR-05", "ACCEPTED", True,
                           "2026-09-21T02:00:00Z")))),
            "owner-blocker": self._state(owner_blocker=True),
            "dependency-blocker": self._state(dependency_blocker=True),
            "scope-blocker": self._state(scope_blocker=True),
            "github-not-mergeable": self._state(mergeable=False),
            "draft-pr": self._state(pr_is_draft=True),
            "zero-branch-facts": self._state(branches=[]),
            "multiple-branch-facts": self._state(branches=[
                self._branch("feature", "develop", "develop"),
                self._branch("feature", "develop", "develop",
                             name="feature/2812-second")]),
            "conflict": self._state(conflict=True),
            "diverged": self._state(diverged=True),
            "non-fast-forward": self._state(non_fast_forward=True),
        }
        for label, state in cases.items():
            with self.subTest(case=label):
                self.assertFalse(self._ok(state))
        # 17/18: direct long-lived writes are rejected by the semantic gate
        # ITSELF (not only by the outer delivery chain).
        for label, state in {
            "direct-main-write": self._state(direct_long_lived_write=True),
            "direct-develop-write": self._state(direct_long_lived_write=True),
        }.items():
            with self.subTest(case=label):
                self.assertFalse(self._ok(state))
                chain = check_git_delivery_boundaries.evaluate_delivery(state)
                self.assertTrue(any(not d.ok for d in chain))

    def test_merge_gate_is_self_sufficient(self) -> None:
        """No caller may need an extra evaluator: the gate composes them."""
        for label, state in {
            "conflict+mergeable": self._state(mergeable=True, conflict=True),
            "diverged+mergeable": self._state(mergeable=True, diverged=True),
            "non-ff+mergeable": self._state(mergeable=True,
                                            non_fast_forward=True),
        }.items():
            with self.subTest(case=label):
                self.assertTrue(state.mergeable)
                self.assertFalse(self._ok(state))

    def test_disposition_recency_uses_real_instants(self) -> None:
        """§17-§19: 08:00+08:00 == 00:00Z, so the later HOLD must win."""
        later_hold = self._disp("HR-04", "ENGINEERING_HOLD", False,
                                "2026-09-21T00:30:00Z")
        earlier_pass = self._disp("HR-04", "REVIEW_PASS", True,
                                  "2026-09-21T08:00:00+08:00")
        accept = self._disp("HR-05", "ACCEPTED", True, "2026-09-21T01:00:00Z")
        for label, dispositions in {
            "chronological": (earlier_pass, later_hold, accept),
            "reversed": (accept, later_hold, earlier_pass),
        }.items():
            with self.subTest(order=label):
                self.assertFalse(self._ok(self._state(merge=self._merge(
                    dispositions=dispositions))))
        # equal absolute instant with conflicting identity => ambiguous
        equal_instant = self._state(merge=self._merge(dispositions=(
            self._disp("HR-04", "REVIEW_PASS", True,
                       "2026-09-21T08:00:00+08:00"),
            self._disp("HR-04", "ENGINEERING_HOLD", False,
                       "2026-09-21T00:00:00Z"),
            accept)))
        latest, failure = check_git_delivery_boundaries.latest_dispositions(
            ("HR-04", "HR-05"), equal_instant.merge.dispositions)
        self.assertEqual((), tuple(latest))
        self.assertEqual("GDB375", failure[0])
        self.assertFalse(self._ok(equal_instant))
        # equal instant with identical identity is duplicate-equivalent
        duplicate = self._state(merge=self._merge(dispositions=(
            self._disp("HR-04", "REVIEW_PASS", True,
                       "2026-09-21T08:00:00+08:00"),
            self._disp("HR-04", "REVIEW_PASS", True,
                       "2026-09-21T00:00:00Z"),
            accept)))
        self.assertTrue(self._ok(duplicate))
        # a naive timestamp can never be ordered
        naive = self._state(merge=self._merge(dispositions=(
            self._disp("HR-04", "REVIEW_PASS", True, "2026-09-21T00:00:00"),
            accept)))
        latest, failure = check_git_delivery_boundaries.latest_dispositions(
            ("HR-04", "HR-05"), naive.merge.dispositions)
        self.assertEqual("GDB374", failure[0])

    def test_workflow_manual_safe_delete_source_contract(self) -> None:
        """§20-§27: the manual path proves terminal PR + exact bindings."""
        text = (REPO_ROOT / self.WORKFLOW).read_text(encoding="utf-8")
        for token in (
            'gh api "repos/${REPO}/pulls/${pr_number}"',
            'pr_state="$(printf',
            '.head.ref // ""',
            '.head.sha // ""',
            '.head.repo.full_name // ""',
            '[ "${pr_state}" != "closed" ]',
            'RESULT=MANUAL_PR_BINDING_MISMATCH',
            'RESULT=MANUAL_INPUT_INVALID',
            "'^[0-9a-f]{40}$'",
            "safe-delete|retain|needs-recovery|owner-only",
            "RESULT=MANUAL_LEGACY_SAFE_DELETE",
            "RESULT=OWNER_CLASSIFICATION_REQUIRED",
            "RESULT=MANUAL_DISPOSITION_HOLD",
        ):
            with self.subTest(token=token):
                self.assertIn(token, text)
        # setting drift is an operational failure, never a green no-op
        drift = text.split("RESULT=SETTING_DRIFT", 1)[1]
        self.assertIn("exit 1", drift.split("fi", 1)[0])
        # protected refs stay untouched in BOTH modes (checked before mode work)
        protected = text.split("PROTECTED_NO_DELETE", 1)[0]
        self.assertIn('case "${head_ref}" in', protected)

    def test_github_mergeable_never_replaces_semantic_eligibility(self) -> None:
        state = self._state(mergeable=True, merge=self._merge(dispositions=(
            self._disp("HR-04", "ENGINEERING_HOLD", False,
                       "2026-09-21T03:00:00Z"),
            self._disp("HR-05", "ACCEPTED", True, "2026-09-21T02:00:00Z"))))
        self.assertTrue(state.mergeable)
        self.assertFalse(self._ok(state))

    # --- 20: real #2807 incident lock ------------------------------------- #
    def test_real_2807_incident_hold_lock(self) -> None:
        incident = self._state(
            mergeable=True,
            merge=self._merge(
                required_authority_roles=("HR-04", "HR-05"),
                dispositions=(
                    self._disp("HR-04", "REVIEW_PASS", True,
                               "2026-09-21T01:00:00Z"),
                    self._disp("HR-04", "ENGINEERING_HOLD", False,
                               "2026-09-21T02:30:00Z")),
                acceptance_required=False, acceptance=None))
        self.assertFalse(self._ok(incident))
        # PASS -> later HOLD with the input tuple reversed stays HOLD.
        reversed_input = self._state(
            merge=self._merge(dispositions=(
                self._disp("HR-04", "ENGINEERING_HOLD", False,
                           "2026-09-21T02:30:00Z"),
                self._disp("HR-04", "REVIEW_PASS", True,
                           "2026-09-21T01:00:00Z"),
                self._disp("HR-05", "ACCEPTED", True,
                           "2026-09-21T03:00:00Z"))))
        self.assertFalse(self._ok(reversed_input))
        # head moved X -> Y after PASS: still not eligible.
        moved = self._state(merge=self._merge(dispositions=(
            self._disp("HR-04", "REVIEW_PASS", True, "2026-09-21T01:00:00Z",
                       head=self.OLD),
            self._disp("HR-05", "ACCEPTED", True, "2026-09-21T02:00:00Z"))))
        self.assertFalse(self._ok(moved))

    # --- 46: tag policy + tag identity ------------------------------------ #
    def test_tag_policy_matrix(self) -> None:
        for name in ("v1.2.3.4", "ads-v4.0", "milestone/ads-v4.0/r1"):
            with self.subTest(tag=name):
                state = self._state(tags=(name,))
                self.assertTrue(
                    check_git_delivery_boundaries.evaluate_tag_policy(state).ok)
        for name in ("v1.2.3", "ads-v4", "milestone//r1", "unknown-tag"):
            with self.subTest(tag=name):
                state = self._state(tags=(name,))
                self.assertFalse(
                    check_git_delivery_boundaries.evaluate_tag_policy(state).ok)
        for label, over in {
            "move-existing": dict(tag_action="move"),
            "delete-immutable": dict(tag_action="delete"),
            "create-without-fresh-absence": dict(tag_action="create",
                                                 tag_absent=False),
        }.items():
            with self.subTest(case=label):
                state = self._state(**over)
                self.assertFalse(
                    check_git_delivery_boundaries.evaluate_tag_policy(state).ok)
        self.assertTrue(check_git_delivery_boundaries.evaluate_tag_policy(
            self._state(tag_action="create", tag_absent=True)).ok)

    def test_tag_identity_must_be_exact(self) -> None:
        release = "c" * 40
        good = dict(
            release_commit=release, tag_claimed=True, tag_name="ads-v4.0",
            tag_ref="refs/tags/ads-v4.0", tag_object_sha="d" * 40,
            tag_object_type="tag", tag_target_commit=release)
        self.assertTrue(check_git_delivery_boundaries.evaluate_tag_identity(
            self._state(**good)).ok)
        for label, over in {
            "lightweight": dict(tag_object_type="commit"),
            "wrong-target": dict(tag_target_commit="e" * 40),
            "missing-name": dict(tag_name=""),
            "missing-ref": dict(tag_ref=""),
            "missing-object-sha": dict(tag_object_sha=""),
            "ref-name-mismatch": dict(tag_ref="refs/tags/v9.9.9.9"),
            "unknown-object-type": dict(tag_object_type="blob"),
        }.items():
            with self.subTest(case=label):
                fields = dict(good)
                fields.update(over)
                self.assertFalse(
                    check_git_delivery_boundaries.evaluate_tag_identity(
                        self._state(**fields)).ok)

    # --- 6: ONE stage-aware completion selector owner --------------------- #
    def test_stage_aware_completion_selector_has_one_owner(self) -> None:
        decision = check_git_delivery_boundaries.evaluate_completion_truth_owner(
            REPO_ROOT)
        self.assertTrue(decision.ok, decision.reason)
        self.assertEqual(
            1, check_git_delivery_boundaries.STAGE_AWARE_SELECTOR_COUNT)
        self.assertEqual(
            ["tools/ai-governance/native_v2_owner.py"],
            check_git_delivery_boundaries.completion_selector_sources(REPO_ROOT))
        # no second completion state machine may live in this checker.
        self.assertFalse(
            hasattr(check_git_delivery_boundaries, "evaluate_completion_truth"))

    # --- 47: branch lifecycle workflow static contract -------------------- #
    def test_branch_lifecycle_workflow_contract(self) -> None:
        text = (REPO_ROOT / self.WORKFLOW).read_text(encoding="utf-8")
        required = (
            "name: AI Branch Lifecycle",
            "pull_request_target:",
            "types: [closed]",
            "workflow_dispatch:",
            "contents: write",
            "pull-requests: read",
            "issues: read",
            "$GITHUB_EVENT_PATH",
            "jq -r '.repository.full_name",
            "jq -r '.pull_request.merged",
            "jq -r '.pull_request.head.sha",
            "jq -r '.pull_request.head.repo.full_name",
            "delete_branch_on_merge",
            "RESULT=SETTING_DRIFT",
            "RESULT=CLOSED_UNMERGED_ZERO_DELETE",
            "RESULT=FORK_NO_DELETE",
            "RESULT=PROTECTED_NO_DELETE",
            "RESULT=ALREADY_DELETED_NOOP_PASS",
            "RESULT=REF_DRIFT_ZERO_DELETE",
            "RESULT=OPEN_PR_ZERO_DELETE",
            "RESULT=SAFE_DELETE_FALLBACK",
            "RESULT=OWNER_CLASSIFICATION_REQUIRED",
            "REMOTE_ABSENCE_READBACK=PASS",
            "DELETE_READBACK_FAIL",
            "safe-delete",
            "feature/*|release/*|hotfix/*",
            "gh api -X DELETE",
        )
        for token in required:
            with self.subTest(token=token):
                self.assertIn(token, text)
        forbidden = (
            "actions: write",
            "checks: write",
            "statuses: write",
            "packages: write",
            "id-token: write",
            "uses: actions/checkout",
            "eval ",
            "bash -c",
            "github.event.pull_request.head.ref }}",
        )
        for token in forbidden:
            with self.subTest(forbidden=token):
                self.assertNotIn(token, text)


if __name__ == "__main__":
    unittest.main()
