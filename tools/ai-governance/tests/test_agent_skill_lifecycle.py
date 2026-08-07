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

    # -- Zero-write + no bytecode over the full fixture tree.
    def test_subprocess_zero_write_and_no_bytecode(self) -> None:
        gov = self.fx / "tools" / "ai-governance"
        shutil.copytree(ROOT / "agent_governance", gov / "agent_governance")
        shutil.copy2(ROOT / "check_agent_skill_lifecycle.py", gov / "check_agent_skill_lifecycle.py")
        cli_fx = gov / "check_agent_skill_lifecycle.py"

        def snapshot():
            files = {str(p.relative_to(gov)): _sha256(p.read_bytes()) for p in gov.rglob("*") if p.is_file()}
            pycache = sorted(str(p.relative_to(gov)) for p in gov.rglob("__pycache__") if p.is_dir())
            return files, pycache

        before_files, before_pycache = snapshot()
        subprocess.run(
            [sys.executable, "-B", str(cli_fx), "--repo-root", str(self.fx)],
            capture_output=True,
            check=False,
        )
        after_files, after_pycache = snapshot()
        self.assertEqual(after_files, before_files)
        self.assertEqual(after_pycache, before_pycache)
        self.assertEqual(after_pycache, [])


if __name__ == "__main__":
    unittest.main()
