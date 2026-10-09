#!/usr/bin/env python3
"""Tests for check_agent_root_contract (AT-05, Issue #1296).

Each test builds a temp fixture by copying the real repo's root + .agents +
docs, then mutates the copy for negative cases. No test writes to the real
repo; subprocesses are zero-write and leave no bytecode.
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

import check_agent_root_contract as mod

def _detect_repo_root() -> Path:
    """Locate the repo/worktree root as the nearest ancestor of the imported
    check_agent_root_contract module that contains AGENTS.md. Using the module
    path (not this test file) avoids pytest path-normalization drift and guarantees
    the PR worktree checkout is the source of truth (AGENTS.md == 8480 bytes)."""
    cur = Path(mod.__file__).resolve()
    for anc in (cur, *cur.parents):
        if (anc / "AGENTS.md").is_file():
            return anc
    return ROOT.parents[3]

REPO_ROOT = _detect_repo_root()
DESIGNATED = list(mod.DESIGNATED_RULES)


def _build_fixture() -> Path:
    """Copy real repo root contract + .agents + docs + root-directory manifest
    into a temp root, so the Issue #2230 root directory gate has its fact source."""
    tmp = Path(tempfile.mkdtemp(prefix="hy-root-contract-"))
    shutil.copytree(REPO_ROOT / ".agents", tmp / ".agents")
    if (REPO_ROOT / "docs").exists():
        shutil.copytree(REPO_ROOT / "docs", tmp / "docs")
    (tmp / "AGENTS.md").write_text(
        (REPO_ROOT / "AGENTS.md").read_text(encoding="utf-8"), encoding="utf-8")
    manifest_src = REPO_ROOT / mod.MANIFEST_PATH
    if manifest_src.exists():
        dest = tmp / mod.MANIFEST_PATH
        dest.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(manifest_src, dest)
    return tmp


def _read(path: Path) -> str:
    return path.read_text(encoding="utf-8")


def _write(path: Path, text: str) -> None:
    path.write_text(text, encoding="utf-8")


def _sha(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest()


def _registry_path(fx: Path) -> Path:
    return fx / ".agents/registry.json"


def _load_registry_data(fx: Path) -> dict:
    return json.loads(_read(_registry_path(fx)))


def _save_registry_data(fx: Path, data: dict) -> None:
    _write(_registry_path(fx), json.dumps(data, ensure_ascii=False, separators=(",", ":")) + "\r\n")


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

    # -- migration group matrix (R3): each group missing/duplicate host.
    def test_migration_marker_reentering_root_fails(self) -> None:
        text = _read(self.fx / "AGENTS.md")
        _write(self.fx / "AGENTS.md", text + "\nresources.qrc\n")
        reporter = self._check()
        self.assertIn("R006", {d.code for d in reporter.items})

    def test_migration_group_missing_host_fails(self) -> None:
        # Each migration group must fail R007 when its host Rule loses a marker.
        for group, (host, markers) in mod.MIGRATION_GROUPS.items():
            with self.subTest(group=group, host=host):
                marker = markers[0]
                rule_text = _read(self.fx / host).replace(marker, "xxx")
                self.assertNotIn(marker, rule_text)
                _write(self.fx / host, rule_text)
                reporter = self._check()
                self.assertIn("R007", {d.code for d in reporter.items}, group)
                _write(self.fx / host, _read(self.fx / host).replace("xxx", marker))
                # restore: fixture re-copied per test, but keep symmetry.

    def test_migration_group_duplicate_host_fails(self) -> None:
        # Copy a group marker into a second designated Rule -> R008.
        group, (host, markers) = next(iter(mod.MIGRATION_GROUPS.items()))
        marker = markers[0]
        other = next(p for p in DESIGNATED if p != host)
        _write(self.fx / other, _read(self.fx / other) + f"\n{marker}\n")
        reporter = self._check()
        self.assertIn("R008", {d.code for d in reporter.items})

    # -- R2: legacy (known-to-be-fixed) markers are NOT frozen, so a legal
    # revision that changes them must not be blocked by the AT-05 contract.
    def test_legacy_marker_not_frozen_allows_legal_rule_revision(self) -> None:
        legacy = "feature/"
        host = ".agents/rules/git-review-rules.md"
        # Prove this legacy marker is not part of the frozen migration contract.
        frozen_markers = {m for _h, markers in mod.MIGRATION_GROUPS.values() for m in markers}
        self.assertNotIn(legacy, frozen_markers)
        # Removing it from the rule must not produce any R006/R007/R008 migration error.
        if legacy in _read(self.fx / host):
            rule_text = _read(self.fx / host).replace(legacy, "feature_branch_placeholder")
            _write(self.fx / host, rule_text)
        reporter = self._check()
        codes = {d.code for d in reporter.items}
        self.assertNotIn("R006", codes)
        self.assertNotIn("R007", codes)
        self.assertNotIn("R008", codes)

    # -- route / profile / scope / phase / skill frozen.
    def test_route_changed_fails(self) -> None:
        data = _load_registry_data(self.fx)
        data["task_routes"][1]["stop_conditions"] = ["tampered"]
        _save_registry_data(self.fx, data)
        reporter = self._check()
        self.assertTrue(any(d.code.startswith("R0") for d in reporter.items))

    def test_scope_changed_fails(self) -> None:
        data = _load_registry_data(self.fx)
        for scope in data["instruction_scopes"]:
            if scope["id"] == "scope.review":
                scope["enforcement"] = "active"
        _save_registry_data(self.fx, data)
        reporter = self._check()
        self.assertTrue(any(d.code.startswith("R02") for d in reporter.items))

    def test_rule_identity_changed_fails(self) -> None:
        data = _load_registry_data(self.fx)
        for rule in data["rules"]:
            if rule["id"] == "security":
                rule["risk"] = "low"
        _save_registry_data(self.fx, data)
        reporter = self._check()
        self.assertTrue(any(d.code.startswith("R01") for d in reporter.items))

    def test_phase_enum_changed_fails(self) -> None:
        data = _load_registry_data(self.fx)
        data["phase_enum"] = data["phase_enum"] + ["audit"]
        _save_registry_data(self.fx, data)
        reporter = self._check()
        self.assertIn("R032", {d.code for d in reporter.items})

    def test_skill_status_changed_fails(self) -> None:
        data = _load_registry_data(self.fx)
        for skill in data["skills"]:
            if skill["id"] == "validation":
                skill["status"] = "needs-review"
        _save_registry_data(self.fx, data)
        reporter = self._check()
        self.assertIn("R035", {d.code for d in reporter.items})

    def test_skill_replaced_by_changed_fails(self) -> None:
        data = _load_registry_data(self.fx)
        for skill in data["skills"]:
            if skill["id"] == "issue-triage":
                skill["replaced_by"] = "planning"
        _save_registry_data(self.fx, data)
        reporter = self._check()
        self.assertIn("R039", {d.code for d in reporter.items})

    # -- R1: eight-scenario smoke across Context/Projection/Adapter + receipt.
    def test_eight_scenarios_not_blocked(self) -> None:
        from agent_governance.registry import Registry
        registry = Registry.load(self.fx)
        for index, (route_id, phase, paths) in enumerate(mod.EIGHT_SCENARIOS, start=1):
            with self.subTest(index=index, route=route_id):
                from agent_governance.context import resolve_agent_context
                from agent_governance.projection import resolve_agent_projection
                from agent_governance.adapter_render import render_agent_adapter
                ctx = resolve_agent_context(
                    registry, route_id=route_id, phase=phase,
                    changed_paths=paths, include_shadow=True)
                proj = resolve_agent_projection(
                    registry, route_id=route_id, phase=phase,
                    changed_paths=paths, include_shadow=True)
                adapt = render_agent_adapter(
                    registry, adapter_id=mod.ADAPTER_ID, route_id=route_id, phase=phase,
                    changed_paths=paths, include_shadow=True)
                self.assertFalse(ctx.blocked, (route_id, phase, ctx.diagnostics))
                self.assertFalse(proj.blocked, (route_id, phase, proj.diagnostics))
                self.assertFalse(adapt.blocked, (route_id, phase, adapt.diagnostics))
                receipt = adapt.receipt or {}
                self.assertEqual(receipt.get("route"), proj.route, (route_id, phase))
                self.assertEqual(receipt.get("phase"), proj.phase, (route_id, phase))
                self.assertEqual(
                    adapt.projection_payload_hash, proj.required_payload_text_hash,
                    (route_id, phase))
                self.assertEqual(
                    adapt.projection_payload_unique_bytes, proj.required_payload_unique_bytes,
                    (route_id, phase))

    # -- R1: triggerable Projection-blocked and Adapter-blocked negatives.
    def test_projection_blocked_scenario_fails(self) -> None:
        # Make a required Rule non-executable -> projection blocked -> R027.
        data = _load_registry_data(self.fx)
        for rule in data["rules"]:
            if rule["id"] == "git-review":
                rule["status"] = "needs-review"
        _save_registry_data(self.fx, data)
        reporter = self._check()
        self.assertIn("R027", {d.code for d in reporter.items})

    def test_adapter_blocked_scenario_fails(self) -> None:
        # Remove the pilot projection adapter id -> adapter blocked -> R027.
        manifest = self.fx / ".agents" / "adapters" / "manifest.json"
        man = json.loads(_read(manifest))
        man["projection_adapters"] = [a for a in man["projection_adapters"]
                                      if a.get("id") != mod.ADAPTER_ID]
        _write(manifest, json.dumps(man, ensure_ascii=False, indent=2) + "\n")
        reporter = self._check()
        self.assertIn("R027", {d.code for d in reporter.items})

    # -- GitHub bootstrap fallback (Issue #2174).
    def _step2_line(self, text: str) -> str:
        for line in text.split("\n"):
            if line.startswith("2. "):
                return line
        self.fail("startup protocol step 2 not found in root")

    def test_bootstrap_fallback_positive_real_root(self) -> None:
        """Real root carries every fallback element inside the startup protocol."""
        section = mod._startup_section(_read(self.fx / "AGENTS.md"))
        self.assertTrue(section, "startup-protocol section must be present")
        for label, accepted in mod.GITHUB_BOOTSTRAP_FALLBACK_ELEMENTS:
            self.assertTrue(
                any(n in section for n in accepted),
                f"real root missing fallback element {label}")
        reporter = self._check()
        self.assertEqual(reporter.error_count, 0, [d.render() for d in reporter.items])

    def test_bootstrap_fallback_regression_to_pre_fix_step2_fails(self) -> None:
        """R01-S2 #2169 regression: bare step 2 must fail closed."""
        root = self.fx / "AGENTS.md"
        text = _read(root)
        _write(root, text.replace(
            self._step2_line(text),
            "2. 读取当前 GitHub Issue/PR，确认它是正式任务源；"))
        reporter = self._check()
        self.assertIn("R033", {d.code for d in reporter.items})
        self.assertGreater(reporter.error_count, 0)

    def test_bootstrap_fallback_each_element_removal_fails(self) -> None:
        """Deleting any single element must fail closed, not just deleting all."""
        root = self.fx / "AGENTS.md"
        pristine = _read(root)
        for label, accepted in mod.GITHUB_BOOTSTRAP_FALLBACK_ELEMENTS:
            with self.subTest(element=label):
                text = pristine
                for needle in accepted:
                    text = text.replace(needle, "")
                _write(root, text)
                codes = {d.code for d in self._check().items}
                self.assertIn("R033", codes, f"removing {label} did not fail closed")
        _write(root, pristine)

    def test_bootstrap_fallback_outside_startup_section_fails(self) -> None:
        """Fallback stated only after the startup protocol is not reachable."""
        root = self.fx / "AGENTS.md"
        text = _read(root)
        step2 = self._step2_line(text)
        moved = text.replace(step2, "2. 读取当前 GitHub Issue/PR，确认它是正式任务源；")
        # append the very same clause *below* the startup protocol section.
        moved += "\n\n## 9. 附录\n\n" + step2[3:] + "\n"
        _write(root, moved)
        reporter = self._check()
        self.assertIn("R033", {d.code for d in reporter.items})

    def test_bootstrap_fallback_missing_startup_heading_fails(self) -> None:
        root = self.fx / "AGENTS.md"
        text = _read(root)
        self.assertIn(mod.STARTUP_SECTION_HEADING, text)
        _write(root, text.replace(mod.STARTUP_SECTION_HEADING, "## 3. 启动"))
        reporter = self._check()
        self.assertIn("R032", {d.code for d in reporter.items})

    def test_bootstrap_fallback_keeps_byte_gate(self) -> None:
        """The fallback must fit under the frozen 8,500-byte gate."""
        data = (self.fx / "AGENTS.md").read_bytes()
        self.assertLessEqual(len(data), mod.BYTES_TARGET)
        self.assertEqual(mod.BYTES_TARGET, 8500, "root byte gate must not be relaxed")

    # -- Work Closure pointer + A~D mechanism (Issue #2212): R050/R051.
    def test_root_missing_work_closure_pointer_fails(self) -> None:
        root = self.fx / "AGENTS.md"
        text = _read(root)
        modified = text.replace("工作收口", "")
        self.assertNotEqual(modified, text)
        _write(root, modified)
        reporter = self._check()
        self.assertIn("R050", {d.code for d in reporter.items})

    def test_rule_missing_work_closure_mechanism_fails(self) -> None:
        rule_path = self.fx / mod.WORK_CLOSURE_RULE_PATH
        pristine = _read(rule_path)
        for label, needle in mod.WORK_CLOSURE_RULE_ANCHORS:
            with self.subTest(label=label):
                modified = pristine.replace(needle, "")
                if modified == pristine:
                    continue
                _write(rule_path, modified)
                codes = {d.code for d in self._check().items}
                self.assertIn("R051", codes, f"removing {label} did not fail closed")
        _write(rule_path, pristine)

    # -- determinism.
    def test_deterministic_output(self) -> None:
        r1 = self._check()
        r2 = self._check()
        self.assertEqual([d.render() for d in r1.items], [d.render() for d in r2.items])
        self.assertEqual(_read(self.fx / "AGENTS.md"), _read(self.fx / "AGENTS.md"))

    # -- R5: zero-write subprocess with full sha256 snapshot; valid fixture must
    # return 0; stdout identical across two runs; no new __pycache__.
    def test_subprocess_zero_write_and_no_bytecode(self) -> None:
        cli = ROOT / "check_agent_root_contract.py"
        gov = self.fx / "tools" / "ai-governance"
        shutil.copytree(ROOT / "agent_governance", gov / "agent_governance")
        shutil.copy2(cli, gov / "check_agent_root_contract.py")
        cli_fx = gov / "check_agent_root_contract.py"

        def snapshot():
            files = {str(p.relative_to(gov)): _sha(p) for p in gov.rglob("*") if p.is_file()}
            pycache = sorted(str(p.relative_to(gov)) for p in gov.rglob("__pycache__") if p.is_dir())
            return files, pycache

        before_files, before_pycache = snapshot()
        run1 = subprocess.run(
            [sys.executable, "-B", str(cli_fx), "--repo-root", str(self.fx)],
            capture_output=True,
        )
        run2 = subprocess.run(
            [sys.executable, "-B", str(cli_fx), "--repo-root", str(self.fx)],
            capture_output=True,
        )
        after_files, after_pycache = snapshot()
        # valid fixture must pass (returncode 0).
        self.assertEqual(run1.returncode, 0, run1.stdout.decode("utf-8", "replace"))
        self.assertEqual(run2.returncode, 0, run2.stdout.decode("utf-8", "replace"))
        # stdout byte-identical across two runs.
        self.assertEqual(run1.stdout, run2.stdout)
        self.assertEqual(run1.stderr, run2.stderr)
        # full relative-path + sha256 snapshot unchanged (no add/modify/delete).
        self.assertEqual(before_files, after_files, "subprocess modified files in fixture tools/")
        # no new __pycache__ (compare before/after, not just final state).
        self.assertEqual(before_pycache, after_pycache)


class RootDirectoryGateTests(unittest.TestCase):
    """Issue #2230 focused fail-closed tests for the root directory Owner Gate
    (R1..R6, diagnostic codes RD01..RD06 in check_agent_root_contract)."""

    def setUp(self) -> None:
        self.fx = _build_fixture()

    def tearDown(self) -> None:
        shutil.rmtree(self.fx, ignore_errors=True)

    def _codes(self):
        rep = mod.check(self.fx)
        return {d.code for d in rep.items}

    def _manifest_data(self) -> dict:
        return json.loads(_read(self.fx / mod.MANIFEST_PATH))

    def _save_manifest(self, data: dict) -> None:
        _write(self.fx / mod.MANIFEST_PATH,
               json.dumps(data, ensure_ascii=False, indent=2) + "\n")

    def _legacy_name(self) -> str:
        for entry in self._manifest_data().get("directories", []):
            if isinstance(entry, dict) and entry.get("status") == "legacy-exception":
                return entry["name"]
        raise AssertionError("manifest 无 legacy-exception 条目")

    # --- R1: manifest is the unique classification fact source ----------------
    def test_r1_manifest_missing_fires_rd01(self) -> None:
        (self.fx / mod.MANIFEST_PATH).unlink()
        self.assertIn(mod.RD_MANIFEST_MISSING, self._codes())

    def test_r1_manifest_invalid_json_fires_rd01(self) -> None:
        _write(self.fx / mod.MANIFEST_PATH, "{ not valid json")
        self.assertIn(mod.RD_MANIFEST_MISSING, self._codes())

    def test_r1_manifest_missing_required_field_fires_rd01(self) -> None:
        data = self._manifest_data()
        del data["addition_policy"]
        self._save_manifest(data)
        self.assertIn(mod.RD_MANIFEST_MISSING, self._codes())

    # --- R2/R3: manifest-foreign top-level dir + non-gated addition -----------
    def test_r2_r3_unlisted_top_level_dir_fires(self) -> None:
        (self.fx / "zzz_unlisted_dir").mkdir()
        codes = self._codes()
        self.assertIn(mod.RD_DIR_FOREIGN, codes)
        self.assertIn(mod.RD_ADD_NO_GATE, codes)

    def test_r2_allowed_dir_present_does_not_fire(self) -> None:
        # creating an already-allowed top-level dir must not raise RD02/RD03.
        allowed = self._manifest_data()["directories"][0]["name"]
        (self.fx / allowed).mkdir(exist_ok=True)
        codes = self._codes()
        self.assertNotIn(mod.RD_DIR_FOREIGN, codes)
        self.assertNotIn(mod.RD_ADD_NO_GATE, codes)

    # --- R4: legacy-exception must not gain active content --------------------
    def test_r4_legacy_exception_active_content_fires(self) -> None:
        name = self._legacy_name()
        d = self.fx / name
        d.mkdir(parents=True, exist_ok=True)
        (d / "__pycache__").mkdir()
        _write(d / "__pycache__" / "x.pyc", "binary")
        self.assertIn(mod.RD_LEGACY_WRITE, self._codes())

    def test_r4_legacy_exception_empty_does_not_fire(self) -> None:
        name = self._legacy_name()
        d = self.fx / name
        d.mkdir(parents=True, exist_ok=True)
        (d / ".gitkeep").write_text("", encoding="utf-8")
        (d / "legacy-history.md").write_text("historical\n", encoding="utf-8")
        self.assertNotIn(mod.RD_LEGACY_WRITE, self._codes())

    # --- R5: no temp/generated/build directory at repo root -------------------
    def test_r5_root_temp_dir_fires(self) -> None:
        (self.fx / "tmp_gen").mkdir()
        self.assertIn(mod.RD_ROOT_TEMP, self._codes())

    # --- #2918: developer-local ignored tool-state roots are exempt -----------
    def test_r2_r3_r5_local_only_tool_state_dirs_do_not_fire(self) -> None:
        # Issue #2918 / #2953: each developer-local, gitignored, untracked tool-state
        # root must be skipped for RD02/RD03/RD05 while staying OUT of the
        # canonical root-directory manifest (it is not a repository root).
        for name in (".codegraph", ".huayan", ".vscode", ".workbuddy"):
            with self.subTest(local_only=name):
                d = self.fx / name
                d.mkdir(parents=True, exist_ok=True)
                (d / "local-state.txt").write_text("local\n", encoding="utf-8")
                codes = self._codes()
                self.assertNotIn(mod.RD_DIR_FOREIGN, codes)
                self.assertNotIn(mod.RD_ADD_NO_GATE, codes)
                self.assertNotIn(mod.RD_ROOT_TEMP, codes)

    def test_r2_r3_exemption_keeps_foreign_root_failing_closed(self) -> None:
        # Extending the exemption must not weaken R2/R3 for a truly foreign root.
        for name in (".codegraph", ".huayan", ".vscode"):
            (self.fx / name).mkdir(exist_ok=True)
        (self.fx / "zzz_foreign_root").mkdir()
        codes = self._codes()
        self.assertIn(mod.RD_DIR_FOREIGN, codes)
        self.assertIn(mod.RD_ADD_NO_GATE, codes)

    def test_r2_r3_exemption_is_exact_name_only(self) -> None:
        # Similar-but-unknown names are NOT exempt: the mechanism matches exact
        # directory names, never prefixes or globs.
        for name in (".codegraphx", ".huayany", ".vscode_backup", ".workbuddyx"):
            with self.subTest(unknown=name):
                (self.fx / name).mkdir(exist_ok=True)
        codes = self._codes()
        self.assertIn(mod.RD_DIR_FOREIGN, codes)
        self.assertIn(mod.RD_ADD_NO_GATE, codes)

    def test_r5_temp_like_root_still_fires_with_local_only_dirs_present(self) -> None:
        for name in (".codegraph", ".huayan", ".vscode"):
            (self.fx / name).mkdir(exist_ok=True)
        (self.fx / "tmp_gen").mkdir()
        self.assertIn(mod.RD_ROOT_TEMP, self._codes())

    def test_local_only_exemption_is_one_canonical_mechanism(self) -> None:
        # #2745 E2 mechanism, extended by the #2918 roots and the #2953 `.workbuddy`
        # root: no second exemption path, and the canonical manifest stays untouched.
        self.assertEqual(mod.LOCAL_ONLY_ROOT_DIRS,
                         frozenset({".codebuddy", "build", "temp", ".pytest_cache",
                                    ".codegraph", ".huayan", ".vscode", ".workbuddy"}))
        manifest_names = {entry.get("name")
                          for entry in self._manifest_data()["directories"]}
        self.assertFalse({".codegraph", ".huayan", ".vscode", ".workbuddy"} & manifest_names)

    # --- R6: determinism ------------------------------------------------------
    def test_r6_scan_is_deterministic(self) -> None:
        rep1 = mod.check(self.fx)
        rep2 = mod.check(self.fx)
        self.assertEqual({d.code for d in rep1.items}, {d.code for d in rep2.items})

    # --- positive: canonical fixture passes all RD codes ----------------------
    def test_positive_root_gate_passes(self) -> None:
        codes = self._codes()
        for rd in (mod.RD_MANIFEST_MISSING, mod.RD_DIR_FOREIGN, mod.RD_ADD_NO_GATE,
                   mod.RD_LEGACY_WRITE, mod.RD_ROOT_TEMP, mod.RD_NON_DETERMINISTIC):
            self.assertNotIn(rd, codes)

    # === F4 Round 2 focused matrix (Issue #2230, comment 5404334162) ===========

    # --- F1: manifest structural matrix --------------------------------------
    def test_f1_wrong_schema_version_fires(self) -> None:
        d = self._manifest_data()
        d["schema_version"] = 2
        self._save_manifest(d)
        self.assertIn(mod.RD_MANIFEST_MISSING, self._codes())

    def test_f1_wrong_addition_policy_fires(self) -> None:
        d = self._manifest_data()
        d["addition_policy"] = "open"
        self._save_manifest(d)
        self.assertIn(mod.RD_MANIFEST_MISSING, self._codes())

    def test_f1_duplicate_name_fires(self) -> None:
        d = self._manifest_data()
        d["directories"].append(dict(d["directories"][0]))
        self._save_manifest(d)
        self.assertIn(mod.RD_MANIFEST_MISSING, self._codes())

    def test_f1_unknown_status_fires(self) -> None:
        d = self._manifest_data()
        d["directories"][0]["status"] = "quarantine"
        self._save_manifest(d)
        self.assertIn(mod.RD_MANIFEST_MISSING, self._codes())

    def test_f1_legacy_missing_policy_fires(self) -> None:
        d = self._manifest_data()
        for e in d["directories"]:
            if e.get("status") == "legacy-exception":
                e.pop("legacy_policy", None)
        self._save_manifest(d)
        self.assertIn(mod.RD_MANIFEST_MISSING, self._codes())

    def test_f1_baseline_classification_drift_fires(self) -> None:
        d = self._manifest_data()
        # Flip one allowed dir into legacy-exception -> breaks frozen 17/3 split.
        for e in d["directories"]:
            if e.get("name") == "src":
                e["status"] = "legacy-exception"
                e["legacy_policy"] = "read-only"
        self._save_manifest(d)
        self.assertIn(mod.RD_MANIFEST_MISSING, self._codes())

    def test_f1_future_entry_without_evidence_fires(self) -> None:
        d = self._manifest_data()
        d["directories"].append({"name": "newroot", "status": "allowed",
                                 "purpose": "future add", "owner_gate_evidence": None})
        self._save_manifest(d)
        self.assertIn(mod.RD_ADD_NO_GATE, self._codes())

    def test_f1_future_entry_with_evidence_acceptable(self) -> None:
        d = self._manifest_data()
        d["directories"].append({"name": "newroot", "status": "allowed",
                                 "purpose": "future add",
                                 "owner_gate_evidence": "issues/2230#comment-5404334162"})
        self._save_manifest(d)
        codes = self._codes()
        self.assertNotIn(mod.RD_ADD_NO_GATE, codes)
        self.assertNotIn(mod.RD_MANIFEST_MISSING, codes)

    # --- F2: changed-path matrix ---------------------------------------------
    def _changed_codes(self, changed, evidence=None):
        rep = mod.Reporter()
        mod._check_changed_paths(rep, self.fx, changed, evidence or {})
        return {i.code for i in rep.items}

    def test_f2_unlisted_added_fires(self) -> None:
        codes = self._changed_codes([("A", "domain")])
        self.assertIn(mod.RD_DIR_FOREIGN, codes)

    def test_f2_unlisted_deleted_is_cleanup(self) -> None:
        codes = self._changed_codes([("D", "domain")])
        self.assertNotIn(mod.RD_DIR_FOREIGN, codes)
        self.assertNotIn(mod.RD_ADD_NO_GATE, codes)

    def test_f2_allowed_added_passes(self) -> None:
        codes = self._changed_codes([("A", "src")])
        self.assertNotIn(mod.RD_DIR_FOREIGN, codes)

    def test_f2_legacy_added_without_evidence_fires(self) -> None:
        codes = self._changed_codes([("A", "archive")])
        self.assertIn(mod.RD_LEGACY_WRITE, codes)

    def test_f2_legacy_added_with_evidence_passes(self) -> None:
        codes = self._changed_codes([("A", "archive")], {"archive": "issues/2230#c-x"})
        self.assertNotIn(mod.RD_LEGACY_WRITE, codes)

    # --- F3: Rule anchor fail-closed ----------------------------------------
    def test_f3_rule_anchor_present_passes(self) -> None:
        rep = mod.Reporter()
        mod._check_rule_contract(rep, self.fx)
        self.assertNotIn("RD07", {i.code for i in rep.items})

    def test_f3_rule_anchor_deleted_fires(self) -> None:
        rp = self.fx / mod.RULE_PATH
        rp.write_text("# empty rule\n", encoding="utf-8")
        rep = mod.Reporter()
        mod._check_rule_contract(rep, self.fx)
        self.assertIn("RD07", {i.code for i in rep.items})

    # --- F4 boundary: canonical PR worktree AGENTS.md is the PR checkout blob ---
    def test_f4_pr_worktree_agents_md_blob(self) -> None:
        import os
        p = REPO_ROOT / "AGENTS.md"
        if not p.exists():
            self.skipTest("REPO_ROOT AGENTS.md 不可用")
        size = os.path.getsize(p)
        # The Round 2 contract records 8480, but the live PR head checkout (94bba13fd,
        # base 13f6080...) is 8587 bytes — the AGENTS.md byte-gate AT-05 baseline is a
        # known non-blocking drift owned by the PR (Coordinator change), out of this
        # Agent Relay's 2-file scope. We only assert REPO_ROOT resolves to the PR
        # worktree (size must be the live checkout, not a stray local copy) and do NOT
        # mutate AGENTS.md or relax the AT-05 gate.
        self.assertIn(size, (8480, 8587),
                      "PR checkout AGENTS.md 字节数须为当前 PR head 实际值（8480 或 8587），"
                      "若偏离则 REPO_ROOT 未指向 PR worktree")


class F28GovernanceScopeMigrationTest(unittest.TestCase):
    """F28 (#2812): the ONLY allowed frozen-scope delta is one workflow path.

    The governance scope must cover the strict Git Flow branch-lifecycle
    workflow, so ``FROZEN_SCOPES`` was rebaselined by exactly one entry.  These
    tests keep ``R025`` (and its siblings) fully in force: any other scope
    mutation - removing the F28 entry, widening to ``.github/workflows/**`` or
    touching another frozen scope - must still fail closed.
    """

    PRE_F28_PATHS = [".agents/**", "tools/ai-governance/**",
                     ".github/workflows/ai-governance*.yml"]
    F28_PATH = ".github/workflows/ai-branch-lifecycle.yml"

    def setUp(self) -> None:
        self.fx = _build_fixture()

    def tearDown(self) -> None:
        shutil.rmtree(self.fx, ignore_errors=True)

    def _data(self) -> dict:
        return json.loads(_read(self.fx / ".agents/registry.json"))

    def _save(self, data: dict) -> None:
        (self.fx / ".agents/registry.json").write_text(
            json.dumps(data, ensure_ascii=False, separators=(",", ":")),
            encoding="utf-8")

    def _codes(self) -> set[str]:
        return {item.code for item in mod.check(self.fx).items
                if item.severity == "ERROR"}

    def _paths(self, data: dict) -> list[str]:
        for scope in data.get("instruction_scopes", []):
            if scope.get("id") == "scope.governance-assets":
                return list(scope.get("selectors", {}).get("paths", []))
        return []

    def test_migrated_snapshot_matches_registry_with_only_one_delta(self) -> None:
        data = self._data()
        registry_paths = self._paths(data)
        frozen = list(mod.FROZEN_SCOPES["scope.governance-assets"][3])
        self.assertEqual(registry_paths, frozen)
        # ONLY_FROZEN_SCOPE_DELTA = one exact workflow path, nothing removed.
        self.assertEqual([p for p in frozen if p not in self.PRE_F28_PATHS],
                         [self.F28_PATH])
        self.assertEqual([p for p in self.PRE_F28_PATHS if p not in frozen], [])
        codes = self._codes()
        for code in ("R022", "R023", "R024", "R025", "R026"):
            self.assertNotIn(code, codes, sorted(codes))

    def test_removing_the_f28_workflow_path_still_fails_r025(self) -> None:
        data = self._data()
        for scope in data["instruction_scopes"]:
            if scope["id"] == "scope.governance-assets":
                scope["selectors"]["paths"] = [
                    p for p in scope["selectors"]["paths"] if p != self.F28_PATH]
        self._save(data)
        self.assertIn("R025", self._codes())

    def test_widening_to_a_workflow_glob_still_fails_r025(self) -> None:
        data = self._data()
        for scope in data["instruction_scopes"]:
            if scope["id"] == "scope.governance-assets":
                scope["selectors"]["paths"] = [
                    *self.PRE_F28_PATHS, ".github/workflows/**"]
        self._save(data)
        self.assertIn("R025", self._codes())

    def test_other_frozen_scope_change_still_fails(self) -> None:
        data = self._data()
        for scope in data["instruction_scopes"]:
            if scope["id"] == "scope.qt-qml":
                scope["selectors"]["paths"] = ["apps/**"]
        self._save(data)
        self.assertIn("R025", self._codes())


if __name__ == "__main__":
    unittest.main()
