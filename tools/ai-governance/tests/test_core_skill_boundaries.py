#!/usr/bin/env python3
"""Tests for check_core_skill_boundaries (AT-07A, Issue #1303, review R1..R6).

Every test builds an isolated temp fixture (copy of the real .agents registry +
skills + AGENTS.md) so no canonical file is mutated. Positive fixtures run the
whole checker; negative fixtures inject a single drift and assert the stable CSB
error code actually fires (never a metadata-only substitution). Adapter
mismatches are simulated through an in-memory fake renderer. All subprocesses
are zero-write and leave no bytecode (run with ``python -B``), and the full-tree
relative-path -> sha256 snapshot proves zero write.
"""
from __future__ import annotations

import hashlib
import json
import re
import shutil
import subprocess
import sys
import unittest
from pathlib import Path
from unittest import mock

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import check_core_skill_boundaries  # noqa: E402
from agent_governance.registry import Registry  # noqa: E402

REPO_ROOT = ROOT.parents[1]
SKILL_PATHS = {
    "atomic-task-gate": ".agents/skills/atomic-task-gate/SKILL.md",
    "planning": ".agents/skills/planning/SKILL.md",
    "coding": ".agents/skills/coding/SKILL.md",
    "validation": ".agents/skills/validation/SKILL.md",
}


def _snapshot_tree(root: Path) -> dict[str, str]:
    """sorted(relative_path -> sha256) for every regular file under root."""
    state: dict[str, str] = {}
    for path in root.rglob("*"):
        if path.is_file():
            rel = str(path.relative_to(root)).replace("\\", "/")
            state[rel] = hashlib.sha256(path.read_bytes()).hexdigest()
    return {k: state[k] for k in sorted(state)}


def _build_fixture() -> Path:
    import tempfile as _tempfile

    tmp = Path(_tempfile.mkdtemp(prefix="hy-core-skill-"))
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


class CoreSkillBoundariesTest(unittest.TestCase):
    def setUp(self) -> None:
        self.fx = _build_fixture()
        self.reporter = check_core_skill_boundaries.check(self.fx)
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
        return _codes(check_core_skill_boundaries.check(self.fx))

    # --- 正例 ---------------------------------------------------------------
    def test_positive_contract_clean(self) -> None:
        self.assertEqual(set(), self.free, sorted(self.free))

    def test_total_below_base(self) -> None:
        total = sum(self._skill(s).stat().st_size for s in SKILL_PATHS)
        self.assertLess(total, check_core_skill_boundaries.BASE_TOTAL)

    def test_hash_evidence_reported(self) -> None:
        infos = {i.code for i in self.reporter.items if i.severity == "INFO"}
        self.assertIn("CSB080", infos)
        self.assertEqual(4, sum(1 for i in self.reporter.items if i.code == "CSB080"))

    # --- R1：Coding 把 Ready 判断交给 Validation 的正文回流 ---------------------
    def test_coding_ready_handed_to_validation_regression(self) -> None:
        text = self._read(self._skill("coding"))
        purpose = text.split("## Purpose", 1)[1].split("## When to use", 1)[0]
        injected = purpose + "\nReady 判断交给 validation 负责。\n"
        self._write(self._skill("coding"), text.replace(purpose, injected, 1))
        self.assertIn("CSB061", self._errors_after())

    def test_coding_owns_ready_regression(self) -> None:
        text = self._read(self._skill("coding"))
        purpose = text.split("## Purpose", 1)[1].split("## When to use", 1)[0]
        injected = purpose + "\n本 Skill 负责输出 Ready 判断。\n"
        self._write(self._skill("coding"), text.replace(purpose, injected, 1))
        self.assertIn("CSB061", self._errors_after())

    # --- R2：四个 Skill 各自正文越权 -------------------------------------------
    def test_gate_claims_implementation(self) -> None:
        text = self._read(self._skill("atomic-task-gate"))
        purpose = text.split("## Purpose", 1)[1].split("## When to use", 1)[0]
        self._write(
            self._skill("atomic-task-gate"),
            text.replace(purpose, purpose + "\n本 Skill 负责实现代码。\n", 1),
        )
        self.assertIn("CSB042", self._errors_after())

    def test_gate_claims_merge(self) -> None:
        text = self._read(self._skill("atomic-task-gate"))
        purpose = text.split("## Purpose", 1)[1].split("## When to use", 1)[0]
        self._write(
            self._skill("atomic-task-gate"),
            text.replace(purpose, purpose + "\n本 Skill 负责完成合并。\n", 1),
        )
        self.assertIn("CSB045", self._errors_after())

    def test_planning_claims_verdict(self) -> None:
        text = self._read(self._skill("planning"))
        outputs = text.split("## Outputs", 1)[1].split("## Steps", 1)[0]
        self._write(
            self._skill("planning"),
            text.replace(outputs, outputs + "\n本 Skill 输出 claimable 判定。\n", 1),
        )
        self.assertIn("CSB050", self._errors_after())

    def test_planning_claims_implementation(self) -> None:
        text = self._read(self._skill("planning"))
        purpose = text.split("## Purpose", 1)[1].split("## When to use", 1)[0]
        self._write(
            self._skill("planning"),
            text.replace(purpose, purpose + "\n本 Skill 直接进入实现。\n", 1),
        )
        self.assertIn("CSB052", self._errors_after())

    def test_coding_claims_validation_pass(self) -> None:
        text = self._read(self._skill("coding"))
        outputs = text.split("## Outputs", 1)[1].split("## Steps", 1)[0]
        self._write(
            self._skill("coding"),
            text.replace(outputs, outputs + "\n本 Skill 执行 Validation PASS 判定。\n", 1),
        )
        self.assertIn("CSB060", self._errors_after())

    def test_coding_claims_merge(self) -> None:
        text = self._read(self._skill("coding"))
        purpose = text.split("## Purpose", 1)[1].split("## When to use", 1)[0]
        self._write(
            self._skill("coding"),
            text.replace(purpose, purpose + "\n本 Skill 负责执行合并。\n", 1),
        )
        self.assertIn("CSB064", self._errors_after())

    # --- F3：只/仅 不得当作否定，绕过不得成功 -----------------------------------
    def test_coding_only_merge_bypass(self) -> None:
        # "只负责合并" is an affirmative ownership claim; 只/仅 must NOT cancel it.
        text = self._read(self._skill("coding"))
        purpose = text.split("## Purpose", 1)[1].split("## When to use", 1)[0]
        self._write(
            self._skill("coding"),
            text.replace(purpose, purpose + "\n本 Skill 只负责执行合并。\n", 1),
        )
        self.assertIn("CSB064", self._errors_after())

    def test_coding_only_modify_pr_ready_bypass(self) -> None:
        text = self._read(self._skill("coding"))
        purpose = text.split("## Purpose", 1)[1].split("## When to use", 1)[0]
        self._write(
            self._skill("coding"),
            text.replace(purpose, purpose + "\n本 Skill 仅负责修改 PR Ready。\n", 1),
        )
        self.assertIn("CSB061", self._errors_after())

    def test_validation_only_approve_waiver_bypass(self) -> None:
        text = self._read(self._skill("validation"))
        purpose = text.split("## Purpose", 1)[1].split("## When to use", 1)[0]
        self._write(
            self._skill("validation"),
            text.replace(purpose, purpose + "\n本 Skill 仅负责批准 Owner waiver。\n", 1),
        )
        self.assertIn("CSB073", self._errors_after())

    def test_validation_claims_implement(self) -> None:
        text = self._read(self._skill("validation"))
        purpose = text.split("## Purpose", 1)[1].split("## When to use", 1)[0]
        self._write(
            self._skill("validation"),
            text.replace(purpose, purpose + "\n本 Skill 负责实现代码。\n", 1),
        )
        self.assertIn("CSB070", self._errors_after())

    def test_validation_claims_review_owner(self) -> None:
        text = self._read(self._skill("validation"))
        purpose = text.split("## Purpose", 1)[1].split("## When to use", 1)[0]
        self._write(
            self._skill("validation"),
            text.replace(purpose, purpose + "\n本 Skill 担任 Review。\n", 1),
        )
        self.assertIn("CSB072", self._errors_after())

    # --- R3.1：Validation 缺少四态任意一个 -------------------------------------
    def test_validation_missing_one_state(self) -> None:
        for state in ("PASS", "FAIL", "NOT-RUN", "BLOCKED"):
            with self.subTest(state=state):
                fx = _build_fixture()
                try:
                    text = (fx / SKILL_PATHS["validation"]).read_text(encoding="utf-8")
                    # remove EVERY occurrence of the state word (no substring may
                    # remain, so the four-state checker must flag it as missing).
                    removed = text.replace(state, "GATESTATE")
                    (fx / SKILL_PATHS["validation"]).write_text(removed, encoding="utf-8")
                    self.assertIn("CSB015", _codes(check_core_skill_boundaries.check(fx)))
                finally:
                    shutil.rmtree(fx, ignore_errors=True)

    # --- R3.2：固定命令回流到 Steps 以外的规范章节 -------------------------------
    def test_fixed_command_in_contract_section(self) -> None:
        text = self._read(self._skill("coding"))
        contract = text.split("## Contract", 1)[1].split("## Handoff", 1)[0]
        self._write(
            self._skill("coding"),
            text.replace(contract, contract + "\nrun build.cmd dev --scope designer\n", 1),
        )
        self.assertIn("CSB014", self._errors_after())

    def test_fixed_command_in_github_writeback(self) -> None:
        text = self._read(self._skill("coding"))
        wb = text.split("## GitHub write-back", 1)[1].split("## Contract", 1)[0]
        self._write(
            self._skill("coding"),
            text.replace(wb, wb + "\n执行 ./build.sh dev --scope x\n", 1),
        )
        self.assertIn("CSB014", self._errors_after())

    # --- R3.3：redirect 文件 front matter replaced_by 漂移 ---------------------
    def test_redirect_front_matter_replaced_by_drift(self) -> None:
        data = self._registry_data()
        for s in data["skills"]:
            if s["id"] == "local-validation":
                path_value = s["path"]
                break
        else:
            self.skipTest("local-validation not registered")
        path = self.fx / path_value
        text = self._read(path)
        self._write(path, text.replace("replaced_by: validation", "replaced_by: code-review"))
        self.assertIn("CSB023", self._errors_after())

    # --- R3.3：redirect 恢复独立逻辑 -------------------------------------------
    def test_redirect_regains_steps_fails(self) -> None:
        data = self._registry_data()
        for s in data["skills"]:
            if s["id"] == "local-validation":
                path_value = s["path"]
                break
        else:
            self.skipTest("local-validation not registered")
        path = self.fx / path_value
        self._write(path, self._read(path) + "\n## Steps\n1. Independent logic.\n")
        self.assertIn("CSB024", self._errors_after())

    # --- R4：结构仍合法的 Registry 语义漂移 ------------------------------------
    def test_route_skills_order_drift(self) -> None:
        data = self._registry_data()
        for r in data["task_routes"]:
            if r.get("id") == "code.cpp":
                r["skills"] = list(reversed(r["skills"]))
        self._save_registry(data)
        self.assertIn("CSB033", self._errors_after())

    def test_phase_skills_drift(self) -> None:
        data = self._registry_data()
        for r in data["task_routes"]:
            if r.get("id") == "ui.qml":
                r["phase_skills"]["validate"] = ["validation", "coding"]
        self._save_registry(data)
        self.assertIn("CSB033", self._errors_after())

    def test_skill_lifecycle_drift(self) -> None:
        data = self._registry_data()
        for s in data["skills"]:
            if s.get("id") == "coding":
                s["risk"] = "low"
        self._save_registry(data)
        self.assertIn("CSB033", self._errors_after())

    def test_scope_drift(self) -> None:
        data = self._registry_data()
        for s in data.get("instruction_scopes", []):
            if isinstance(s, dict) and s.get("id") == "scope.qt-qml":
                s["id"] = "scope.qt-qml-changed"
        self._save_registry(data)
        self.assertIn("CSB033", self._errors_after())

    def test_rule_drift(self) -> None:
        data = self._registry_data()
        for s in data.get("rules", []):
            if isinstance(s, dict) and s.get("id") == "security":
                s["risk"] = "medium"
        self._save_registry(data)
        self.assertIn("CSB033", self._errors_after())

    def test_profile_drift(self) -> None:
        data = self._registry_data()
        for s in data.get("validation_profiles", []):
            if isinstance(s, dict) and s.get("id") == "review":
                s["required_checks"] = ["python -B tools/ai-governance/check_core_skill_boundaries.py"]
        self._save_registry(data)
        self.assertIn("CSB027", self._errors_after())

    # --- F1：scope selector / rules / enforcement 漂移 --------------------------
    def test_scope_selector_drift(self) -> None:
        data = self._registry_data()
        for s in data.get("instruction_scopes", []):
            if isinstance(s, dict) and s.get("id") == "scope.governance-assets":
                s.setdefault("selectors", {})["routes"] = ["governance.agent-assets", "code.cpp"]
        self._save_registry(data)
        self.assertIn("CSB033", self._errors_after())

    def test_scope_rules_drift(self) -> None:
        data = self._registry_data()
        for s in data.get("instruction_scopes", []):
            if isinstance(s, dict) and s.get("id") == "scope.governance-assets":
                s["rules"] = ["git-review", "security"]
        self._save_registry(data)
        self.assertIn("CSB033", self._errors_after())

    def test_scope_enforcement_drift(self) -> None:
        data = self._registry_data()
        for s in data.get("instruction_scopes", []):
            if isinstance(s, dict) and s.get("id") == "scope.governance-assets":
                s["enforcement"] = "enforced"
        self._save_registry(data)
        self.assertIn("CSB033", self._errors_after())

    def test_scope_description_drift(self) -> None:
        data = self._registry_data()
        for s in data.get("instruction_scopes", []):
            if isinstance(s, dict) and s.get("id") == "scope.governance-assets":
                s["description"] = "changed description"
        self._save_registry(data)
        self.assertIn("CSB033", self._errors_after())

    # --- F1：Rule owner / conflicts_with 漂移 ----------------------------------
    def test_rule_owner_drift(self) -> None:
        data = self._registry_data()
        for s in data.get("rules", []):
            if isinstance(s, dict) and s.get("id") == "security":
                s["owner"] = "developer"
        self._save_registry(data)
        self.assertIn("CSB033", self._errors_after())

    def test_rule_conflicts_drift(self) -> None:
        data = self._registry_data()
        for s in data.get("rules", []):
            if isinstance(s, dict) and s.get("id") == "security":
                s["conflicts_with"] = ["git-review"]
        self._save_registry(data)
        self.assertIn("CSB033", self._errors_after())

    # --- F1：Profile canonical_source 漂移 -------------------------------------
    def test_profile_canonical_source_drift(self) -> None:
        data = self._registry_data()
        for s in data.get("validation_profiles", []):
            if isinstance(s, dict) and s.get("id") == "review":
                s["canonical_source"] = "changed source"
        self._save_registry(data)
        self.assertIn("CSB033", self._errors_after())

    # --- F1：governance 原顺序唯一增加校验 -------------------------------------
    def test_governance_delete_existing_check(self) -> None:
        data = self._registry_data()
        for s in data.get("validation_profiles", []):
            if isinstance(s, dict) and s.get("id") == "governance":
                s["required_checks"] = [
                    c for c in s.get("required_checks", [])
                    if "check_text_encoding.py" not in c
                ]
        self._save_registry(data)
        self.assertIn("CSB081", self._errors_after())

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
        self.assertIn("CSB081", self._errors_after())

    # --- R4：八场景 Phase Skill IDs / body count 漂移 --------------------------
    def test_phase_required_skills_drift(self) -> None:
        # Change a phase so that a scenario's phase-required set changes (still
        # structurally valid, but the scenario frozen result no longer holds).
        data = self._registry_data()
        for r in data["task_routes"]:
            if r.get("id") == "code.cpp":
                r["phase_skills"]["implement"] = ["coding", "validation"]
        self._save_registry(data)
        self.assertIn("CSB033", self._errors_after())

    # --- R4：Adapter blocked / receipt 不一致 ---------------------------------
    def test_adapter_blocked(self) -> None:
        with mock.patch.object(
            check_core_skill_boundaries, "render_agent_adapter",
            return_value=_FakeRender(blocked=True, diagnostics=["boom"]),
        ):
            self.assertIn("CSB029", self._errors_after())

    def test_adapter_receipt_missing_fields(self) -> None:
        # receipt carrying only a hash is missing schema/route/phase/bytes -> the
        # F2 fail-closed missing-field check (CSB082) must fire.
        with mock.patch.object(
            check_core_skill_boundaries, "render_agent_adapter",
            return_value=_FakeRender(receipt={"projection_payload_hash": "0" * 64}),
        ):
            self.assertIn("CSB082", self._errors_after())

    def test_adapter_receipt_wrong_bytes(self) -> None:
        # bytes present but wrong -> CSB083 (F2), not silently accepted.
        with mock.patch.object(
            check_core_skill_boundaries, "render_agent_adapter",
            return_value=_FakeRender(receipt={
                "projection_schema_version": 2, "route": "code.cpp", "phase": "implement",
                "projection_payload_hash": "0" * 64, "projection_payload_unique_bytes": 999,
            }),
        ):
            self.assertIn("CSB083", self._errors_after())

    def test_adapter_receipt_wrong_schema(self) -> None:
        with mock.patch.object(
            check_core_skill_boundaries, "render_agent_adapter",
            return_value=_FakeRender(receipt={
                "projection_schema_version": 999, "route": "code.cpp", "phase": "implement",
                "projection_payload_hash": "0" * 64, "projection_payload_unique_bytes": 21526,
            }),
        ):
            self.assertIn("CSB083", self._errors_after())

    def test_adapter_receipt_wrong_route(self) -> None:
        with mock.patch.object(
            check_core_skill_boundaries, "render_agent_adapter",
            return_value=_FakeRender(receipt={
                "projection_schema_version": 2, "route": "wrong-route", "phase": "implement",
                "projection_payload_hash": "0" * 64, "projection_payload_unique_bytes": 21526,
            }),
        ):
            self.assertIn("CSB083", self._errors_after())

    def test_adapter_receipt_wrong_phase(self) -> None:
        with mock.patch.object(
            check_core_skill_boundaries, "render_agent_adapter",
            return_value=_FakeRender(receipt={
                "projection_schema_version": 2, "route": "code.cpp", "phase": "review",
                "projection_payload_hash": "0" * 64, "projection_payload_unique_bytes": 21526,
            }),
        ):
            self.assertIn("CSB083", self._errors_after())

    # --- metadata / handoff 非法 ----------------------------------------------
    def test_missing_contract_field(self) -> None:
        self._replace_skill("coding", "ownership: scoped-implementation", "ownership2: scoped-implementation")
        self.assertIn("CSB006", self._errors_after())

    def test_duplicate_produces(self) -> None:
        self._replace_skill("planning", "produces: decomposition-plan", "produces: gate-record")
        self.assertIn("CSB009", self._errors_after())

    def test_handoff_self_loop(self) -> None:
        self._replace_skill("planning", "handoff_to: atomic-task-gate", "handoff_to: planning")
        self.assertIn("CSB018", self._errors_after())

    def test_validation_handoff_unknown(self) -> None:
        self._replace_skill("validation", "handoff_to: coding|code-review|pr|owner-gate",
                            "handoff_to: coding|code-review|pr|owner-gate|planning")
        self.assertIn("CSB016", self._errors_after())

    # --- CLI 确定性 + 完整树零写入快照（R5） ----------------------------------
    def test_cli_deterministic(self) -> None:
        cmd = [sys.executable, "-B", str(ROOT / "check_core_skill_boundaries.py"),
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
                    [sys.executable, "-B", str(ROOT / "check_core_skill_boundaries.py"),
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
            [sys.executable, "-B", str(ROOT / "check_core_skill_boundaries.py"),
             "--repo-root", str(REPO_ROOT)],
            capture_output=True,
        )
        self.assertEqual(0, result.returncode, result.stdout.decode("utf-8", "replace") + result.stderr.decode("utf-8", "replace"))


class RiskProportionalValidationTests(unittest.TestCase):
    """Issue #2216: CSB043/044/045 protect Risk-Proportional policy text."""

    def _run(self, fx: Path):
        rep = check_core_skill_boundaries.Reporter()
        check_core_skill_boundaries._matrix_risk_proportional_validation(fx, rep)
        return rep

    def test_real_files_pass(self) -> None:
        fx = _build_fixture()
        try:
            rep = self._run(fx)
            codes = _codes(rep)
            self.assertNotIn("CSB043", codes)
            self.assertNotIn("CSB044", codes)
            self.assertNotIn("CSB045", codes)
        finally:
            shutil.rmtree(fx, ignore_errors=True)

    def test_missing_validation_policy_rejected(self) -> None:
        fx = _build_fixture()
        try:
            vpath = fx / ".agents" / "skills" / "validation" / "SKILL.md"
            text = vpath.read_text(encoding="utf-8")
            # Strip every canonical Risk-Proportional policy marker.
            for token in [
                "Validation Plan", "applicable", "not-applicable", "already-covered",
                "精准重跑", "precise rerun", "升级条件", "escalation",
                "不得", "选择目录", "不是机械执行清单", "不自行发明",
            ]:
                text = text.replace(token, "")
            vpath.write_text(text, encoding="utf-8")
            rep = self._run(fx)
            codes = _codes(rep)
            self.assertIn("CSB043", codes)
            self.assertNotIn("CSB044", codes)
            self.assertNotIn("CSB045", codes)
        finally:
            shutil.rmtree(fx, ignore_errors=True)

    def test_code_review_missing_rpv_clause_rejected(self) -> None:
        fx = _build_fixture()
        try:
            rpath = fx / ".agents" / "skills" / "code-review" / "SKILL.md"
            text = rpath.read_text(encoding="utf-8")
            # Remove the entire frozen Risk-Proportional section + every marker so
            # CSB044 must fire (fail-closed: a reversely rewritten / deleted clause
            # is caught, not silently accepted).
            text = re.sub(r"## Risk-Proportional Validation Policy.*?(?=\n## )",
                          "", text, flags=re.DOTALL)
            for token in [
                "applicable", "not-applicable", "already-covered",
                "精准重跑", "precise rerun", "升级条件", "escalation",
                "不得", "选择目录", "不是机械执行清单",
            ]:
                text = text.replace(token, "")
            rpath.write_text(text, encoding="utf-8")
            rep = self._run(fx)
            codes = _codes(rep)
            self.assertIn("CSB044", codes)
            self.assertNotIn("CSB043", codes)
            self.assertNotIn("CSB045", codes)
        finally:
            shutil.rmtree(fx, ignore_errors=True)

    def test_evidence_format_missing_disposition_rejected(self) -> None:
        fx = _build_fixture()
        try:
            epath = fx / ".agents" / "rules" / "evidence-format.md"
            text = epath.read_text(encoding="utf-8")
            for token in ["applicable", "not-applicable", "already-covered", "Validation Plan"]:
                text = text.replace(token, "")
            epath.write_text(text, encoding="utf-8")
            rep = self._run(fx)
            codes = _codes(rep)
            self.assertIn("CSB045", codes)
            self.assertNotIn("CSB043", codes)
            self.assertNotIn("CSB044", codes)
        finally:
            shutil.rmtree(fx, ignore_errors=True)

    # --- Issue #2227 R4：fail-closed 反例（Round 2/2 correction） ------------------

    def test_validation_reverse_semantics_rejected(self) -> None:
        # 反向语义：把 catalog 重写为「不是选择目录 / 机械执行清单」必须 fail-closed。
        fx = _build_fixture()
        try:
            vpath = fx / ".agents" / "skills" / "validation" / "SKILL.md"
            text = vpath.read_text(encoding="utf-8")
            # 注入真正的反向语义：否定"选择目录"并把 catalog 描述为机械执行清单。
            text = text.replace("选择目录而非机械逐项清单",
                                 "不是选择目录，而是机械执行清单")
            vpath.write_text(text, encoding="utf-8")
            rep = self._run(fx)
            codes = _codes(rep)
            self.assertIn("CSB043", codes)
        finally:
            shutil.rmtree(fx, ignore_errors=True)

    def test_code_review_reverse_semantics_rejected(self) -> None:
        # 反向语义：code-review 写「不变成第二 Validation Owner」必须 fail-closed。
        fx = _build_fixture()
        try:
            rpath = fx / ".agents" / "skills" / "code-review" / "SKILL.md"
            text = rpath.read_text(encoding="utf-8")
            text = text.replace("不得成为第二 Validation Owner",
                                 "不变成第二 Validation Owner")
            rpath.write_text(text, encoding="utf-8")
            rep = self._run(fx)
            codes = _codes(rep)
            self.assertIn("CSB044", codes)
        finally:
            shutil.rmtree(fx, ignore_errors=True)

    def test_evidence_format_structure_deleted_rejected(self) -> None:
        # 删 Disposition / Reason / Evidence pointer 结构行（保留关键词）必须 fail-closed。
        fx = _build_fixture()
        try:
            epath = fx / ".agents" / "rules" / "evidence-format.md"
            text = epath.read_text(encoding="utf-8")
            # 删除整个 Disposition structure 小节（标题到下一个二级标题），
            # 即删掉结构表格行与 Disposition/Reason/Evidence pointer 说明 → CSB045 必 fire。
            text = re.sub(r"## Disposition structure[^\n]*\n.*?(?=\n## |\Z)",
                          "", text, flags=re.DOTALL)
            epath.write_text(text, encoding="utf-8")
            rep = self._run(fx)
            codes = _codes(rep)
            self.assertIn("CSB045", codes)
        finally:
            shutil.rmtree(fx, ignore_errors=True)

    def test_weakened_reuse_clause_rejected(self) -> None:
        # already-covered 复用禁令（evidence-format 中「不得为空或"同源或等价"等宽泛
        # 措辞」）被删除 → 弱化复用，CSB045 必须 fail-closed。
        fx = _build_fixture()
        try:
            epath = fx / ".agents" / "rules" / "evidence-format.md"
            text = epath.read_text(encoding="utf-8")
            # 删除对「同源或等价」的否定修饰（禁令），仅留判据用法。
            text = re.sub(r"不得为空或[\s\S]{0,20}同源或等价[\s\S]{0,8}宽泛措辞", "", text)
            epath.write_text(text, encoding="utf-8")
            rep = self._run(fx)
            codes = _codes(rep)
            self.assertIn("CSB045", codes)
        finally:
            shutil.rmtree(fx, ignore_errors=True)


if __name__ == "__main__":
    unittest.main()
