#!/usr/bin/env python3
"""Tests for check_agent_skill_lifecycle (AT-08, Issue #1309).

Each test builds an isolated temp fixture (copy of the real .agents registry +
skills + AGENTS.md) so no canonical file is mutated. Positive fixtures run the
whole checker; negative fixtures inject a single lifecycle drift and assert the
stable SLC error code fires. Subprocess determinism and zero-write are asserted
through byte-identical stdout and a full-tree sha256 snapshot; no bytecode.
"""
from __future__ import annotations

import hashlib
import json
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import check_agent_skill_lifecycle as mod  # noqa: E402

REPO_ROOT = ROOT.parents[1]


def _sha256(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def _snapshot_tree(root: Path) -> dict[str, str]:
    state: dict[str, str] = {}
    for path in root.rglob("*"):
        if path.is_file():
            rel = str(path.relative_to(root)).replace("\\", "/")
            state[rel] = _sha256(path.read_bytes())
    return {k: state[k] for k in sorted(state)}


def _build_fixture() -> Path:
    tmp = Path(tempfile.mkdtemp(prefix="hy-skill-lifecycle-"))
    shutil.copytree(REPO_ROOT / ".agents", tmp / ".agents")
    if (REPO_ROOT / "AGENTS.md").exists():
        (tmp / "AGENTS.md").write_text(
            (REPO_ROOT / "AGENTS.md").read_text(encoding="utf-8"), encoding="utf-8")
    return tmp


def _read(path: Path) -> str:
    return path.read_text(encoding="utf-8")


def _write(path: Path, text: str) -> None:
    path.write_text(text, encoding="utf-8")


def _registry_path(fx: Path) -> Path:
    return fx / ".agents/registry.json"


def _load_registry_data(fx: Path) -> dict:
    return json.loads(_read(_registry_path(fx)))


def _save_registry_data(fx: Path, data: dict) -> None:
    _write(_registry_path(fx), json.dumps(data, ensure_ascii=False, separators=(",", ":")) + "\r\n")


def _codes(reporter) -> set[str]:
    return {item.code for item in reporter.items if item.severity == "ERROR"}


def _skill(data: dict, skill_id: str) -> dict:
    return next(s for s in data["skills"] if s["id"] == skill_id)


class SkillLifecycleTests(unittest.TestCase):
    def setUp(self) -> None:
        self.fx = _build_fixture()

    def tearDown(self) -> None:
        shutil.rmtree(self.fx, ignore_errors=True)

    def _check(self):
        return mod.check(self.fx)

    def _errors(self) -> set[str]:
        return _codes(self._check())

    # -- main 正例 ----------------------------------------------------------
    def test_positive_frozen_repo_passes(self) -> None:
        reporter = self._check()
        self.assertEqual(reporter.error_count, 0, [d.render() for d in reporter.items])

    # -- F28 #2812: ONE exact governance scope migration, freeze not relaxed --
    def _governance_scope_paths(self, data: dict) -> list:
        for s in data.get("instruction_scopes", []):
            if isinstance(s, dict) and s.get("id") == "scope.governance-assets":
                return s.setdefault("selectors", {})["paths"]
        raise AssertionError("scope.governance-assets missing")

    def test_f28_governance_scope_path_removal_fails_closed(self) -> None:
        # F28 added exactly .github/workflows/ai-branch-lifecycle.yml; removing
        # it must fail the frozen structure projection.
        data = _load_registry_data(self.fx)
        paths = self._governance_scope_paths(data)
        self.assertIn(".github/workflows/ai-branch-lifecycle.yml", paths)
        paths.remove(".github/workflows/ai-branch-lifecycle.yml")
        _save_registry_data(self.fx, data)
        self.assertIn("SLC011", self._errors())

    def test_f28_governance_scope_extra_wildcard_fails_closed(self) -> None:
        data = _load_registry_data(self.fx)
        self._governance_scope_paths(data).append(".github/workflows/**")
        _save_registry_data(self.fx, data)
        self.assertIn("SLC011", self._errors())

    def test_f28_other_scope_path_drift_fails_closed(self) -> None:
        data = _load_registry_data(self.fx)
        target = next(s for s in data.get("instruction_scopes", [])
                      if isinstance(s, dict)
                      and s.get("id") != "scope.governance-assets")
        target.setdefault("selectors", {})["paths"].append(
            ".github/workflows/extra.yml")
        _save_registry_data(self.fx, data)
        self.assertIn("SLC011", self._errors())

    # -- Machine gate 1: needs-review must be zero (resurrection fails).
    def test_needs_review_resurrection_fails(self) -> None:
        data = _load_registry_data(self.fx)
        _skill(data, "industry-suite")["status"] = "needs-review"
        _save_registry_data(self.fx, data)
        self.assertIn("SLC001", self._errors())

    def test_illegal_status_fails(self) -> None:
        data = _load_registry_data(self.fx)
        _skill(data, "audit")["status"] = "archived"
        _save_registry_data(self.fx, data)
        self.assertIn("SLC002", self._errors())

    # -- Machine gate 3/7: new Skill ID fails.
    def test_new_skill_id_fails(self) -> None:
        data = _load_registry_data(self.fx)
        data["skills"].append({
            "id": "brand-new-skill",
            "path": ".agents/skills/brand-new-skill/SKILL.md",
            "status": "manual-only",
            "category": "utility",
            "risk": "low",
            "owner_gate": False,
        })
        _save_registry_data(self.fx, data)
        self.assertIn("SLC003", self._errors())

    def test_frozen_skill_removed_fails(self) -> None:
        data = _load_registry_data(self.fx)
        data["skills"] = [s for s in data["skills"] if s["id"] != "spec-aligner"]
        _save_registry_data(self.fx, data)
        self.assertIn("SLC003", self._errors())

    def test_status_drift_fails(self) -> None:
        data = _load_registry_data(self.fx)
        _skill(data, "debug-radar")["status"] = "redirected"
        _save_registry_data(self.fx, data)
        self.assertIn("SLC004", self._errors())

    # -- Machine gate 8: Core Skill status drift fails.
    def test_core_skill_status_drift_fails(self) -> None:
        data = _load_registry_data(self.fx)
        _skill(data, "validation")["status"] = "manual-only"
        _save_registry_data(self.fx, data)
        self.assertIn("SLC005", self._errors())

    # -- Machine gate 4: redirect legality.
    def test_redirect_missing_replaced_by_fails(self) -> None:
        data = _load_registry_data(self.fx)
        _skill(data, "pr-review").pop("replaced_by")
        _save_registry_data(self.fx, data)
        self.assertIn("SLC006", self._errors())

    def test_redirect_unknown_replacement_fails(self) -> None:
        data = _load_registry_data(self.fx)
        _skill(data, "pr-review")["replaced_by"] = "nonexistent-skill"
        _save_registry_data(self.fx, data)
        self.assertIn("SLC007", self._errors())

    def test_redirect_illegal_replacement_lifecycle_fails(self) -> None:
        data = _load_registry_data(self.fx)
        _skill(data, "pr-review")["replaced_by"] = "ci-workflow-review"  # itself redirected
        _save_registry_data(self.fx, data)
        self.assertIn("SLC008", self._errors())

    # -- Machine gate 5: retired referenced by a Route fails.
    def test_retired_skill_route_referenced_fails(self) -> None:
        data = _load_registry_data(self.fx)
        # Add a retired Skill then reference it from a route's required skills.
        data["skills"].append({
            "id": "retired-probe",
            "path": ".agents/skills/retired-probe/SKILL.md",
            "status": "retired",
            "category": "utility",
            "risk": "low",
            "owner_gate": False,
        })
        for route in data["task_routes"]:
            if route["id"] == "governance.agent-assets":
                route["skills"] = route["skills"] + ["retired-probe"]
        _save_registry_data(self.fx, data)
        self.assertIn("SLC009", self._errors())

    # -- R3: retired 经 conditional_skills[].id 引用触发 SLC009 ----------
    def test_retired_via_conditional_skills_fails(self) -> None:
        data = _load_registry_data(self.fx)
        data["skills"].append({
            "id": "retired-probe",
            "path": ".agents/skills/retired-probe/SKILL.md",
            "status": "retired",
            "category": "utility",
            "risk": "low",
            "owner_gate": False,
        })
        for route in data["task_routes"]:
            if route["id"] == "governance.agent-assets":
                route.setdefault("conditional_skills", []).append({"id": "retired-probe", "when": "always"})
        _save_registry_data(self.fx, data)
        self.assertIn("SLC009", self._errors())

    # -- R3: retired 经 phase_skills 某 phase value 引用触发 SLC009 ------
    def test_retired_via_phase_skills_fails(self) -> None:
        data = _load_registry_data(self.fx)
        data["skills"].append({
            "id": "retired-probe",
            "path": ".agents/skills/retired-probe/SKILL.md",
            "status": "retired",
            "category": "utility",
            "risk": "low",
            "owner_gate": False,
        })
        for route in data["task_routes"]:
            if route["id"] == "governance.agent-assets":
                route.setdefault("phase_skills", {})["implement"] = ["retired-probe"]
        _save_registry_data(self.fx, data)
        self.assertIn("SLC009", self._errors())

    # -- Machine gate 6: manual-only in default phase_skills fails.
    def test_manual_only_default_phase_skills_fails(self) -> None:
        data = _load_registry_data(self.fx)
        for route in data["task_routes"]:
            if route["id"] == "governance.agent-assets":
                route["phase_skills"]["implement"] = ["audit"]  # manual-only
        _save_registry_data(self.fx, data)
        self.assertIn("SLC010", self._errors())

    # -- Machine gate 9: Registry structure drift fails.
    def test_route_structure_drift_fails(self) -> None:
        data = _load_registry_data(self.fx)
        for route in data["task_routes"]:
            if route["id"] == "review.pr":
                route["skills"] = ["code-review", "coding"]
        _save_registry_data(self.fx, data)
        self.assertIn("SLC011", self._errors())

    # -- Machine gate 10: governance checks delete / reorder fails.
    def test_governance_check_deleted_fails(self) -> None:
        data = _load_registry_data(self.fx)
        for profile in data["validation_profiles"]:
            if profile["id"] == "governance":
                profile["required_checks"] = [
                    c for c in profile["required_checks"]
                    if "check_text_encoding.py" not in c
                ]
        _save_registry_data(self.fx, data)
        self.assertIn("SLC013", self._errors())

    def test_governance_check_duplicate_lifecycle_fails(self) -> None:
        data = _load_registry_data(self.fx)
        for profile in data["validation_profiles"]:
            if profile["id"] == "governance":
                profile["required_checks"].append(mod.CHECKER_CMD)
        _save_registry_data(self.fx, data)
        self.assertIn("SLC012", self._errors())

    def test_lifecycle_checker_in_other_profile_fails(self) -> None:
        data = _load_registry_data(self.fx)
        for profile in data["validation_profiles"]:
            if profile["id"] != "governance":
                profile["required_checks"] = profile["required_checks"] + [mod.CHECKER_CMD]
        _save_registry_data(self.fx, data)
        self.assertIn("SLC014", self._errors())

    # -- Determinism: two CLI runs produce byte-identical stdout/stderr.
    def test_cli_deterministic_output(self) -> None:
        cli = ROOT / "check_agent_skill_lifecycle.py"
        r1 = subprocess.run(
            [sys.executable, "-B", str(cli), "--repo-root", str(self.fx)],
            capture_output=True,
        )
        r2 = subprocess.run(
            [sys.executable, "-B", str(cli), "--repo-root", str(self.fx)],
            capture_output=True,
        )
        self.assertEqual(r1.stdout, r2.stdout)
        self.assertEqual(r1.stderr, r2.stderr)
        self.assertEqual(r1.returncode, r2.returncode)

    # -- R5: Zero-write + no bytecode over the FULL fixture tree.
    def test_subprocess_zero_write_and_no_bytecode(self) -> None:
        gov = self.fx / "tools" / "ai-governance"
        gov.mkdir(parents=True, exist_ok=True)
        shutil.copytree(
            ROOT / "agent_governance", gov / "agent_governance",
            ignore=shutil.ignore_patterns("__pycache__", "*.pyc"),
        )
        shutil.copy2(ROOT / "check_agent_skill_lifecycle.py", gov / "check_agent_skill_lifecycle.py")
        cli_fx = gov / "check_agent_skill_lifecycle.py"

        def snapshot():
            # 排序后的相对路径 + 内容 sha256 快照（整个 fixture root）。
            state = {
                str(p.relative_to(self.fx)).replace("\\", "/"): _sha256(p.read_bytes())
                for p in self.fx.rglob("*") if p.is_file()
            }
            return {k: state[k] for k in sorted(state)}

        def bytecode_dirs():
            return sorted(
                str(p.relative_to(self.fx)).replace("\\", "/")
                for p in self.fx.rglob("__pycache__") if p.is_dir()
            ) + sorted(
                str(p.relative_to(self.fx)).replace("\\", "/")
                for p in self.fx.rglob("*.pyc") if p.is_file()
            )

        before = snapshot()
        before_bc = bytecode_dirs()
        subprocess.run(
            [sys.executable, "-B", str(cli_fx), "--repo-root", str(self.fx)],
            capture_output=True,
            check=False,
            env={**os.environ, "PYTHONDONTWRITEBYTECODE": "1"},
        )
        after = snapshot()
        after_bc = bytecode_dirs()
        self.assertEqual(after, before, "子进程不得写入/修改 fixture tree 任何文件")
        self.assertEqual(after_bc, before_bc, "子进程不得生成 __pycache__ / .pyc")
        self.assertEqual(after_bc, [], "fixture tree 必须无 bytecode 缓存")

    # -- R1: adapter 结构漂移触发 SLC011 ---------------------------------
    def test_adapter_drift_fails(self) -> None:
        data = _load_registry_data(self.fx)
        adapters = data.get("adapters", [])
        self.assertTrue(adapters, "fixture 必须含 adapters")
        adapters[0]["status"] = "archived" if adapters[0].get("status") != "archived" else "active"
        _save_registry_data(self.fx, data)
        self.assertIn("SLC011", self._errors())

    # -- R1: governance canonical_source 漂移触发 SLC011 -----------------
    def test_governance_canonical_source_drift_fails(self) -> None:
        data = _load_registry_data(self.fx)
        for p in data["validation_profiles"]:
            if p["id"] == "governance":
                p["canonical_source"] = "TAMPERED canonical_source"
        _save_registry_data(self.fx, data)
        self.assertIn("SLC011", self._errors())

    # -- F2 收口: 完整 adapter object 内字段（canonical / required）漂移触发 SLC011 -
    def test_adapter_full_object_drift_fails(self) -> None:
        data = _load_registry_data(self.fx)
        adapters = data.get("adapters", [])
        self.assertTrue(adapters, "fixture 必须含 adapters")
        # 篡改 F2 才纳入冻结投影的 canonical / required 字段之一。
        target = next((a for a in adapters if "canonical" in a), adapters[0])
        target["canonical"] = not bool(target.get("canonical"))
        if "required" in target:
            target["required"] = not bool(target.get("required"))
        _save_registry_data(self.fx, data)
        self.assertIn("SLC011", self._errors())

    # -- G1 收口: 新增当前 Registry 不存在的未知 adapter 字段也触发 SLC011 -----
    def test_adapter_unknown_field_drift_fails(self) -> None:
        data = _load_registry_data(self.fx)
        adapters = data.get("adapters", [])
        self.assertTrue(adapters, "fixture 必须含 adapters")
        # 完整 object 投影后，任何非当前白名单/非当前 schema 的字段都改变快照。
        adapters[0]["future_field"] = "tampered"
        _save_registry_data(self.fx, data)
        self.assertIn("SLC011", self._errors())

    # -- R2: AT-07A Core Skill contract 漂移触发 SLC015 ------------------
    def test_core_contract_at07a_drift_fails(self) -> None:
        md = self.fx / ".agents" / "skills" / "atomic-task-gate" / "SKILL.md"
        text = _read(md).replace("ownership: execution-eligibility", "ownership: TAMPERED", 1)
        _write(md, text)
        self.assertIn("SLC015", self._errors())

    # -- R2: AT-07B delivery Skill contract 漂移触发 SLC015 -------------
    def test_core_contract_at07b_drift_fails(self) -> None:
        md = self.fx / ".agents" / "skills" / "git-commit" / "SKILL.md"
        text = _read(md).replace("handoff_to: pr|coding|owner-gate", "handoff_to: TAMPERED", 1)
        _write(md, text)
        self.assertIn("SLC015", self._errors())

    # -- R4: restricted 唯一例外之外越界触发 SLC010 ----------------------
    def test_restricted_outside_exception_fails(self) -> None:
        data = _load_registry_data(self.fx)
        for route in data["task_routes"]:
            # 越界：release-executor (restricted) 出现在 release.delivery 的非 deliver phase。
            if route["id"] == "release.delivery":
                route.setdefault("phase_skills", {}).setdefault("review", []).append("release-executor")
        _save_registry_data(self.fx, data)
        self.assertIn("SLC010", self._errors())

    # -- G2 收口: restricted 非例外 Skill (branch-cleanup) 进入默认 phase_skills
    #    触发 SLC010（即使在 deliver phase 也禁止，唯一例外仅 release-executor）---
    def test_restricted_non_exception_default_phase_fails(self) -> None:
        data = _load_registry_data(self.fx)
        for route in data["task_routes"]:
            # branch-cleanup 是 restricted 但非 (release.delivery, deliver, release-executor)
            # 唯一例外；放入默认 phase_skills 必须 fail-closed。
            if route["id"] == "release.delivery":
                route.setdefault("phase_skills", {}).setdefault("deliver", []).append("branch-cleanup")
        _save_registry_data(self.fx, data)
        self.assertIn("SLC010", self._errors())

    # -- R4: 唯一正例 (release.delivery, deliver, release-executor) 不触发 SLC010
    def test_restricted_precise_exception_passes(self) -> None:
        # 基线已含该精确例外，整个 checker 在不动 fixture 时应零错误。
        reporter = self._check()
        self.assertNotIn("SLC010", _codes(reporter))


if __name__ == "__main__":
    unittest.main()
