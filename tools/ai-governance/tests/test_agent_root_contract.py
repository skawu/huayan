#!/usr/bin/env python3
"""Tests for check_agent_root_contract (AT-05, Issue #1296).

Each test builds a temp fixture by copying the real repo's root + .agents +
docs, then mutates the copy for negative cases. No test writes to the real
repo; subprocesses are zero-write.
"""
from __future__ import annotations

import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import check_agent_root_contract as mod

REPO_ROOT = ROOT.parents[1]
DESIGNATED = list(mod.DESIGNATED_RULES)


def _build_fixture() -> Path:
    """Copy real repo root contract + .agents + docs into a temp root."""
    tmp = Path(tempfile.mkdtemp(prefix="hy-root-contract-"))
    shutil.copytree(REPO_ROOT / ".agents", tmp / ".agents")
    if (REPO_ROOT / "docs").exists():
        shutil.copytree(REPO_ROOT / "docs", tmp / "docs")
    (tmp / "AGENTS.md").write_text(
        (REPO_ROOT / "AGENTS.md").read_text(encoding="utf-8"), encoding="utf-8")
    return tmp


def _read(path: Path) -> str:
    return path.read_text(encoding="utf-8")


def _write(path: Path, text: str) -> None:
    path.write_text(text, encoding="utf-8")


class RootContractTests(unittest.TestCase):
    def setUp(self) -> None:
        self.fx = _build_fixture()

    def tearDown(self) -> None:
        shutil.rmtree(self.fx, ignore_errors=True)

    def _check(self):
        return mod.check(self.fx)

    # -- positive: real frozen snapshot must pass.
    def test_positive_frozen_repo_passes(self) -> None:
        reporter = self._check()
        self.assertEqual(reporter.error_count, 0, [d.render() for d in reporter.items])

    def test_bytes_volume_positive(self) -> None:
        text = _read(self.fx / "AGENTS.md")
        self.assertLessEqual(len(text.encode("utf-8")), mod.BYTES_TARGET)
        self.assertGreaterEqual(
            1.0 - len(text.encode("utf-8")) / mod.BASELINE_BYTES, mod.MIN_REDUCTION_RATIO)

    # -- bytes threshold negatives.
    def test_bytes_over_target_fails(self) -> None:
        (self.fx / "AGENTS.md").write_text("x" * (mod.BYTES_TARGET + 1), encoding="utf-8")
        reporter = self._check()
        self.assertIn("R002", {d.code for d in reporter.items})

    def test_bytes_below_reduction_fails(self) -> None:
        target_size = int(mod.BASELINE_BYTES * (1 - mod.MIN_REDUCTION_RATIO) + 100)
        (self.fx / "AGENTS.md").write_text("y" * target_size, encoding="utf-8")
        reporter = self._check()
        self.assertIn("R003", {d.code for d in reporter.items})

    # -- missing anchors fail-closed.
    def test_missing_anchor_fails(self) -> None:
        text = _read(self.fx / "AGENTS.md")
        for label, needle in mod.ROOT_ANCHORS:
            with self.subTest(label=label):
                modified = text.replace(needle, "")
                if modified == text:
                    continue
                _write(self.fx / "AGENTS.md", modified)
                reporter = self._check()
                self.assertIn("R004", {d.code for d in reporter.items})
                _write(self.fx / "AGENTS.md", text)

    # -- forbidden detail re-entering root fail-closed.
    def test_route_table_reentering_root_fails(self) -> None:
        text = _read(self.fx / "AGENTS.md")
        _write(self.fx / "AGENTS.md", text + "\n| 任务类型 | Route ID |\n|---|---|\n")
        reporter = self._check()
        self.assertIn("R005", {d.code for d in reporter.items})

    def test_bare_build_command_reentering_root_fails(self) -> None:
        text = _read(self.fx / "AGENTS.md")
        _write(self.fx / "AGENTS.md", text + "\npython -B tools/ai-governance/check_agent_routes.py\n")
        reporter = self._check()
        self.assertIn("R005", {d.code for d in reporter.items})

    def test_dev_guide_path_reentering_root_fails(self) -> None:
        text = _read(self.fx / "AGENTS.md")
        _write(self.fx / "AGENTS.md", text + "\ndocs/zh-CN/07-开发指南/统一构建使用指南.md\n")
        reporter = self._check()
        self.assertIn("R005", {d.code for d in reporter.items})

    # -- migration hosting.
    def test_migration_marker_reentering_root_fails(self) -> None:
        text = _read(self.fx / "AGENTS.md")
        _write(self.fx / "AGENTS.md", text + "\nresources.qrc\n")
        reporter = self._check()
        self.assertIn("R006", {d.code for d in reporter.items})

    def test_migration_missing_host_fails(self) -> None:
        marker = "retired_roots"
        host = mod.MIGRATION_HOSTS[marker]
        rule_text = _read(self.fx / host).replace(marker, "xxx")
        _write(self.fx / host, rule_text)
        self.assertNotIn(marker, _read(self.fx / host))
        reporter = self._check()
        self.assertIn("R007", {d.code for d in reporter.items})

    def test_migration_duplicate_host_fails(self) -> None:
        marker = "feature/"
        host = mod.MIGRATION_HOSTS[marker]
        other = next(p for p in DESIGNATED if p != host)
        _write(self.fx / other, _read(self.fx / other) + f"\n{marker}\n")
        reporter = self._check()
        self.assertIn("R008", {d.code for d in reporter.items})

    # -- route / profile / scope frozen.
    def test_route_changed_fails(self) -> None:
        reg = self.fx / ".agents/registry.json"
        data = _read(reg).replace('"stop_conditions":["main branch"', '"stop_conditions":["tampered"')
        self.assertNotEqual(data, _read(reg))
        _write(reg, data)
        reporter = self._check()
        self.assertTrue(any(d.code.startswith("R0") for d in reporter.items))

    def test_scope_changed_fails(self) -> None:
        reg = self.fx / ".agents/registry.json"
        data = _read(reg).replace('"enforcement":"shadow"', '"enforcement":"active"', 1)
        self.assertNotEqual(data, _read(reg))
        _write(reg, data)
        reporter = self._check()
        self.assertTrue(any(d.code.startswith("R02") for d in reporter.items))

    def test_rule_identity_changed_fails(self) -> None:
        reg = self.fx / ".agents/registry.json"
        data = _read(reg).replace('"risk":"critical"', '"risk":"low"', 1)
        self.assertNotEqual(data, _read(reg))
        _write(reg, data)
        reporter = self._check()
        self.assertTrue(any(d.code.startswith("R01") for d in reporter.items))

    # -- eight-scenario smoke.
    def test_eight_scenarios_not_blocked(self) -> None:
        from agent_governance.context import resolve_agent_context
        from agent_governance.registry import Registry
        registry = Registry.load(self.fx)
        for index, (route_id, phase, paths) in enumerate(mod.EIGHT_SCENARIOS, start=1):
            with self.subTest(index=index):
                ctx = resolve_agent_context(
                    registry, route_id=route_id, phase=phase,
                    changed_paths=paths, include_shadow=True)
                self.assertFalse(ctx.blocked, (route_id, phase, ctx.diagnostics))

    # -- determinism.
    def test_deterministic_output(self) -> None:
        r1 = self._check()
        r2 = self._check()
        self.assertEqual([d.render() for d in r1.items], [d.render() for d in r2.items])
        self.assertEqual(_read(self.fx / "AGENTS.md"), _read(self.fx / "AGENTS.md"))

    # -- zero-write subprocess and no bytecode.
    def test_subprocess_zero_write_and_no_bytecode(self) -> None:
        cli = ROOT / "check_agent_root_contract.py"
        # copy the real tools/ai-governance (including the checker) into fixture so
        # the subprocess has an importable package in a throwaway tree.
        shutil.copytree(ROOT / "agent_governance", self.fx / "tools/ai-governance/agent_governance")
        shutil.copy2(cli, self.fx / "tools/ai-governance/check_agent_root_contract.py")
        cli_fx = self.fx / "tools/ai-governance/check_agent_root_contract.py"
        snap_root = self.fx / "tools" / "ai-governance"
        before = {str(p.relative_to(snap_root)) for p in snap_root.rglob("*") if p.is_file()}
        sub = subprocess.run(
            [sys.executable, "-B", str(cli_fx), "--repo-root", str(self.fx)],
            capture_output=True,
        )
        after = {str(p.relative_to(snap_root)) for p in snap_root.rglob("*") if p.is_file()}
        self.assertIn(sub.returncode, (0, 1))
        self.assertEqual(before, after, "subprocess created/modified files in fixture tools/")
        pycache = [p for p in snap_root.rglob("__pycache__") if p.is_dir()]
        self.assertEqual(pycache, [])


if __name__ == "__main__":
    unittest.main()
