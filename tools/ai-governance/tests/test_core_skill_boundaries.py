#!/usr/bin/env python3
"""Tests for check_core_skill_boundaries (AT-07A, Issue #1303).

Every test builds an isolated temp fixture (copy of the real .agents registry +
skills) so no canonical file is mutated. The fixture copies the real repository
assets so the four-Skill contract, the three redirects and the eight-route
Registry are complete; negative fixtures then inject a single drift and assert
the stable CSB error code. All checks run through ``check_core_skill_boundaries``
and never re-implement a contract rule. All subprocesses are zero-write and leave
no bytecode (run with ``python -B``).
"""
from __future__ import annotations

import json
import shutil
import subprocess
import sys
import unittest
from pathlib import Path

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
        return json.loads((self.fx / ".agents/registry.json").read_text(encoding="utf-8"))

    def _save_registry(self, data: dict) -> None:
        text = json.dumps(data, ensure_ascii=False, separators=(",", ":")) + "\r\n"
        (self.fx / ".agents/registry.json").write_text(text, encoding="utf-8")

    def _errors_after(self) -> set[str]:
        return _codes(check_core_skill_boundaries.check(self.fx))

    # --- 正例 ---------------------------------------------------------------
    def test_positive_contract_clean(self) -> None:
        self.assertEqual(set(), self.free, sorted(self.free))

    def test_each_skill_owns_its_produce(self) -> None:
        for skill_id, produce in (
            ("atomic-task-gate", "gate-record"),
            ("planning", "decomposition-plan"),
            ("coding", "change-set-handoff"),
            ("validation", "validation-evidence"),
        ):
            self.assertIn(produce, self._read(self._skill(skill_id)))

    # --- 字段缺失 / 漂移 -----------------------------------------------------
    def test_missing_contract_field(self) -> None:
        self._replace_skill("coding", "ownership: scoped-implementation", "ownership2: scoped-implementation")
        self.assertIn("CSB006", self._errors_after())

    def test_wrong_ownership(self) -> None:
        self._replace_skill("coding", "ownership: scoped-implementation", "ownership: task-decomposition")
        self.assertIn("CSB007", self._errors_after())

    def test_wrong_contract_version(self) -> None:
        self._replace_skill("atomic-task-gate", 'contract_version: "1"', 'contract_version: "2"')
        self.assertIn("CSB007", self._errors_after())

    # --- duplicate ownership / produces --------------------------------------
    def test_duplicate_produces(self) -> None:
        self._replace_skill("planning", "produces: decomposition-plan", "produces: gate-record")
        self.assertIn("CSB009", self._errors_after())

    def test_duplicate_ownership(self) -> None:
        self._replace_skill("validation", "ownership: final-verification", "ownership: execution-eligibility")
        self.assertIn("CSB008", self._errors_after())

    # --- handoff 非法 --------------------------------------------------------
    def test_handoff_unknown(self) -> None:
        self._replace_skill("coding", "handoff_to: validation", "handoff_to: not-a-skill")
        self.assertIn("CSB016", self._errors_after())

    def test_handoff_self_loop(self) -> None:
        self._replace_skill("planning", "handoff_to: atomic-task-gate", "handoff_to: planning")
        self.assertIn("CSB018", self._errors_after())

    # --- 越权负向 fixture -----------------------------------------------------
    def test_gate_cross_produce_blocked(self) -> None:
        # Gate must only produce gate-record; owning decomposition-plan is a
        # duplicate produces with planning.
        self._replace_skill("atomic-task-gate", "produces: gate-record", "produces: decomposition-plan")
        self.assertIn("CSB009", self._errors_after())

    def test_validation_cross_handoff_blocked(self) -> None:
        # Validation must not hand off to planning (not in its frozen edges).
        self._replace_skill("validation", "handoff_to: coding|code-review|pr|owner-gate",
                            "handoff_to: coding|planning")
        self.assertIn("CSB016", self._errors_after())

    # --- Coding 固定命令回流 ---------------------------------------------------
    def test_coding_fixed_command_regression(self) -> None:
        text = self._read(self._skill("coding"))
        steps = text.split("## Steps", 1)[1].split("## Validation", 1)[0]
        self._write(
            self._skill("coding"),
            text.replace(steps, steps + "\nrun: build.cmd dev --scope designer\n", 1),
        )
        self.assertIn("CSB014", self._errors_after())

    # --- redirect 恢复独立逻辑 ------------------------------------------------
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

    def test_redirect_replaced_by_drift(self) -> None:
        data = self._registry_data()
        for s in data["skills"]:
            if s["id"] == "issue-splitter":
                s["replaced_by"] = "code-review"
        self._save_registry(data)
        self.assertIn("CSB022", self._errors_after())

    # --- Registry 漂移 --------------------------------------------------------
    def test_registry_schema_drift(self) -> None:
        data = self._registry_data()
        data["schema_version"] = 3
        self._save_registry(data)
        self.assertIn("CSB025", self._errors_after())

    def test_profile_uniqueness(self) -> None:
        # Remove the boundary checker from governance -> CSB026.
        data = self._registry_data()
        for vp in data["validation_profiles"]:
            if vp.get("id") == "governance":
                vp["required_checks"] = [
                    c for c in vp.get("required_checks", [])
                    if "check_core_skill_boundaries.py" not in c
                ]
        self._save_registry(data)
        self.assertIn("CSB026", self._errors_after())

    # --- bytes / hash 对比 ------------------------------------------------------
    def test_total_below_base(self) -> None:
        total = sum(self._skill(s).stat().st_size for s in SKILL_PATHS)
        self.assertLess(total, check_core_skill_boundaries.BASE_TOTAL)

    def test_delta_reported_for_each_skill(self) -> None:
        # Matrix 15 reports a per-file delta even when a single file may grow;
        # only the four-Skill total is a hard bound.
        infos = {i.code for i in self.reporter.items if i.severity == "INFO"}
        self.assertIn("CSB032", infos)
        self.assertEqual(4, sum(1 for i in self.reporter.items if i.code == "CSB032"))

    # --- 八代表场景 Context/Projection 兼容 -----------------------------------
    def test_eight_scenarios_context_projection_unblocked(self) -> None:
        registry = Registry.load(self.fx)
        scenarios = [
            ("governance.agent-assets", "implement", "AGENTS.md"),
            ("code.cpp", "implement", "apps/designer/src/main.cpp"),
            ("ui.qml", "implement", "apps/designer/qml/Test.qml"),
            ("build.cmake", "validate", "cmake/HuayanMacros.cmake"),
            ("docs.formal", "validate", "docs/README.md"),
            ("architecture.design", "plan", "docs/adr/HY-013.md"),
            ("review.pr", "review", ".agents/README.md"),
            ("release.delivery", "deliver", "deploy/values.yaml"),
        ]
        for route_id, phase, changed in scenarios:
            ctx = _resolve_context(registry, route_id, phase, changed)
            self.assertFalse(ctx.blocked, f"{route_id}/{phase}: {ctx.diagnostics}")

    # --- CLI 确定性 + 零写入 + 零 bytecode -----------------------------------
    def test_cli_deterministic_and_zero_write(self) -> None:
        cmd = [sys.executable, "-B", str(ROOT / "check_core_skill_boundaries.py"),
               "--repo-root", str(self.fx)]
        r1 = subprocess.run(cmd, capture_output=True, text=True)
        r2 = subprocess.run(cmd, capture_output=True, text=True)
        self.assertEqual(0, r1.returncode, r1.stdout + r1.stderr)
        self.assertEqual(r1.stdout, r2.stdout, "stdout differs across runs")
        self.assertEqual(r1.stderr, r2.stderr, "stderr differs across runs")
        for pycache in (ROOT / "__pycache__", ROOT / "agent_governance/__pycache__",
                        ROOT / "tests/__pycache__"):
            self.assertFalse(pycache.exists(), f"bytecode left behind: {pycache}")

    def test_checker_runs_clean_on_real_repo(self) -> None:
        result = subprocess.run(
            [sys.executable, "-B", str(ROOT / "check_core_skill_boundaries.py"),
             "--repo-root", str(REPO_ROOT)],
            capture_output=True, text=True,
        )
        self.assertEqual(0, result.returncode, result.stdout + result.stderr)
        self.assertFalse((ROOT / "__pycache__").exists())


def _resolve_context(registry, route_id, phase, changed):
    from agent_governance.context import resolve_agent_context
    return resolve_agent_context(registry, route_id=route_id, phase=phase, changed_paths=[changed])


if __name__ == "__main__":
    unittest.main()
