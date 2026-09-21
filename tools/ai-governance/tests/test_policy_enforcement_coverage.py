"""Tests for Policy-as-Code enforcement coverage checker (Issue #1498)."""
from __future__ import annotations

import contextlib
import copy
import hashlib
import io
import json
import os
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

import check_policy_enforcement_coverage as c  # noqa: E402


def _policy(pid: str) -> dict:
    sources, executors = c.required_binding(pid)
    return {
        "id": pid,
        "class": c.required_class(pid),
        "source_refs": list(sources),
        "failure_mode": "block",
        "executors": [{"type": t, "ref": r} for t, r in executors],
    }


def _registry() -> dict:
    bindings=[c.required_binding(pid) for pid in c.REQUIRED_POLICY_IDS]
    skills = sorted({ref[6:] for sources,_ in bindings for ref in sources if ref.startswith("skill:")} | {"owner-gate"})
    rules = sorted({ref[5:] for sources,_ in bindings for ref in sources if ref.startswith("rule:")})
    return {
        "rules": [{"id": rid, "path": f".agents/rules/{rid}.md"} for rid in rules],
        "skills": [{"id": sid, "path": f".agents/skills/{sid}/SKILL.md"} for sid in skills],
        "instruction_scopes": [],
        "task_routes": [],
        "governance_policies": {"git_policy": {key: True for key in c.GIT_POLICY_KEYS},
                                "tag_policy": {key: True for key in c.TAG_POLICY_KEYS}},
        "validation_profiles": [
            {"id": "governance", "required_checks": [*c.BASE_GOVERNANCE_CHECKS, c.CHECKER_CMD]},
            {"id": "review", "required_checks": []},
        ],
        "enforcement_coverage": {
            "version": 1,
            "policies": [_policy(pid) for pid in sorted(c.REQUIRED_POLICY_IDS)],
        },
    }


def _write_fixture(root: Path) -> None:
    data = _registry()
    paths = {"AGENTS.md", ".agents/registry.json"}
    for group in ("rules", "skills"):
        for item in data[group]:
            paths.add(item["path"])
    for sources, executors in (c.required_binding(pid) for pid in c.REQUIRED_POLICY_IDS):
        for ref in sources:
            if ref.startswith("file:"):
                paths.add(ref[5:])
        for etype, ref in executors:
            if etype == "checker":
                if ref == c.UNITTEST_CMD:
                    paths.add("tools/ai-governance/tests/.fixture")
                else:
                    parts = ref.split()
                    script = next(x for x in parts if x.endswith(".py"))
                    paths.add(script)
            elif etype == "workflow":
                # F28 (#2812): a workflow executor binds an existing step id.
                name, step = ref.split("#", 1)
                wf = root / ".github" / "workflows" / name
                wf.parent.mkdir(parents=True, exist_ok=True)
                wf.write_text(
                    f"jobs:\n  lifecycle:\n    steps:\n      - id: {step}\n",
                    encoding="utf-8")
    paths.add("tools/ai-governance/check_policy_enforcement_coverage.py")
    for rel in paths:
        path = root / rel
        path.parent.mkdir(parents=True, exist_ok=True)
        if rel == ".agents/registry.json":
            path.write_text(json.dumps(data, ensure_ascii=False, separators=(",", ":")), encoding="utf-8")
        else:
            path.write_text("fixture\n", encoding="utf-8")
    smoke = root / c.SMOKE_PATH
    smoke.parent.mkdir(parents=True, exist_ok=True)
    smoke.write_text(
        f"""jobs:\n  smoke:\n    steps:\n      - id: collaboration\n        run: python -B tools/ai-governance/check_agent_collaboration.py\n      - id: {c.SMOKE_STEP_ID}\n        run: {c.CHECKER_CMD}\n      - id: fail_closed\n        env:\n          POLICY_COVERAGE: ${{{{ steps.policy_coverage.outcome }}}}\n        run: |\n          for item in \\\n            \"policy_coverage=$POLICY_COVERAGE\"; do\n            test \"${{item#*=}}\" = success\n          done\n""",
        encoding="utf-8",
    )


def _snapshot(root: Path) -> dict[str, str]:
    return {
        p.relative_to(root).as_posix(): hashlib.sha256(p.read_bytes()).hexdigest()
        for p in sorted(x for x in root.rglob("*") if x.is_file())
    }


class PolicyCoverageTest(unittest.TestCase):
    def setUp(self) -> None:
        self.ctx = tempfile.TemporaryDirectory()
        self.root = Path(self.ctx.name)
        _write_fixture(self.root)

    def tearDown(self) -> None:
        self.ctx.cleanup()

    def _data(self) -> dict:
        return json.loads((self.root / c.REGISTRY_PATH).read_text(encoding="utf-8"))

    def _save(self, data: dict) -> None:
        (self.root / c.REGISTRY_PATH).write_text(json.dumps(data, ensure_ascii=False, separators=(",", ":")), encoding="utf-8")

    def _run(self) -> tuple[int, str]:
        buf = io.StringIO()
        with contextlib.redirect_stdout(buf):
            rep = c.check(self.root)
            rep.emit()
        return rep.exit_code(), buf.getvalue()

    def _policy(self, data: dict, pid: str) -> dict:
        return next(x for x in data["enforcement_coverage"]["policies"] if x["id"] == pid)

    def test_current_matrix_passes(self) -> None:
        rc, out = self._run()
        self.assertEqual(rc, 0, out)
        self.assertNotIn("PC0", out)

    def test_missing_required_policy_fails(self) -> None:
        d = self._data(); d["enforcement_coverage"]["policies"] = [x for x in d["enforcement_coverage"]["policies"] if x["id"] != "authority.root"]; self._save(d)
        _, out = self._run(); self.assertIn("PC002", out)

    def test_duplicate_policy_fails(self) -> None:
        d = self._data(); d["enforcement_coverage"]["policies"].append(copy.deepcopy(d["enforcement_coverage"]["policies"][0])); self._save(d)
        _, out = self._run(); self.assertIn("PC002", out)

    def test_extra_policy_fails(self) -> None:
        d = self._data(); extra=copy.deepcopy(d["enforcement_coverage"]["policies"][0]); extra["id"]="candidate.self-declared"; d["enforcement_coverage"]["policies"].append(extra); self._save(d)
        _, out = self._run(); self.assertIn("PC002", out)

    def test_wrong_class_fails(self) -> None:
        d = self._data(); self._policy(d, "git.branch_edges")["class"] = "owner-decision"; self._save(d)
        _, out = self._run(); self.assertIn("PC002", out)

    def test_dangling_source_fails(self) -> None:
        d = self._data(); self._policy(d, "authority.root")["source_refs"] = ["file:NOPE.md"]; self._save(d)
        _, out = self._run(); self.assertIn("PC003", out)

    def test_hard_policy_without_executor_fails(self) -> None:
        d = self._data(); self._policy(d, "authority.root")["executors"] = []; self._save(d)
        _, out = self._run(); self.assertIn("PC004", out)

    def test_hard_policy_evidence_only_fails(self) -> None:
        d = self._data(); self._policy(d, "authority.root")["executors"] = [{"type":"evidence","ref":"report"}]; self._save(d)
        _, out = self._run(); self.assertIn("PC004", out)

    def test_dangling_checker_fails(self) -> None:
        d = self._data(); p=self._policy(d,"authority.root"); p["executors"]=[{"type":"checker","ref":"python tools/ai-governance/nope.py"}]; self._save(d)
        _, out = self._run(); self.assertIn("PC005", out)

    def test_side_effects_requires_unittest_executor(self) -> None:
        d = self._data(); p=self._policy(d,"checker.side-effects"); p["executors"]=[{"type":"checker","ref":c.CORE_CMD}]; self._save(d)
        _, out = self._run(); self.assertIn("PC005", out)

    def test_dangling_workflow_step_fails(self) -> None:
        d = self._data(); p=self._policy(d,"collaboration.explicit-relay"); p["executors"].append({"type":"workflow","ref":"ai-governance-smoke.yml#nope"}); self._save(d)
        _, out = self._run(); self.assertIn("PC006", out)

    def test_owner_gate_cannot_cover_mechanical_rule(self) -> None:
        d = self._data(); p=self._policy(d,"git.direct_long_lived_write_allowed"); p["executors"].append({"type":"owner-gate","ref":"skill:owner-gate"}); self._save(d)
        _, out = self._run(); self.assertIn("PC007", out)

    def test_git_policy_key_coverage_missing_fails(self) -> None:
        d = self._data(); p=self._policy(d,"git.branch_patterns"); p["source_refs"]=["file:AGENTS.md"]; self._save(d)
        _, out = self._run(); self.assertIn("PC008", out)

    def test_core_binding_missing_fails(self) -> None:
        d = self._data(); p=self._policy(d,"core.coding"); p["source_refs"]=["file:AGENTS.md"]; self._save(d)
        _, out = self._run(); self.assertIn("PC009", out)

    def test_wbs_binding_missing_fails(self) -> None:
        d = self._data(); p=self._policy(d,"wbs.planner"); p["source_refs"]=["file:AGENTS.md"]; self._save(d)
        _, out = self._run(); self.assertIn("PC010", out)

    def test_governance_profile_delete_or_reorder_fails(self) -> None:
        d = self._data(); checks=d["validation_profiles"][0]["required_checks"]; checks[0],checks[1]=checks[1],checks[0]; self._save(d)
        _, out = self._run(); self.assertIn("PC011", out)

    def test_smoke_wiring_fails_closed(self) -> None:
        p=self.root/c.SMOKE_PATH; p.write_text(p.read_text().replace('"policy_coverage=$POLICY_COVERAGE"','"other=$POLICY_COVERAGE"'),encoding="utf-8")
        _, out = self._run(); self.assertIn("PC012", out)

    def test_malformed_executor_fails(self) -> None:
        d = self._data(); self._policy(d,"authority.root")["executors"].append({"type":"mystery","ref":"x"}); self._save(d)
        _, out = self._run(); self.assertIn("PC013", out)

    def test_deterministic_zero_write_zero_bytecode(self) -> None:
        before = _snapshot(self.root)
        script = ROOT / "check_policy_enforcement_coverage.py"
        env = {**os.environ, "PYTHONDONTWRITEBYTECODE":"1"}
        cmd = [sys.executable, "-B", str(script), "--root", str(self.root)]
        a = subprocess.run(cmd, capture_output=True, text=True, env=env, check=False)
        b = subprocess.run(cmd, capture_output=True, text=True, env=env, check=False)
        after = _snapshot(self.root)
        self.assertEqual(a.returncode, 0, a.stdout+a.stderr)
        self.assertEqual(b.returncode, 0, b.stdout+b.stderr)
        self.assertEqual((a.stdout,a.stderr),(b.stdout,b.stderr))
        self.assertEqual(before, after)
        self.assertFalse(any(x.name == "__pycache__" for x in self.root.rglob("*")))
        self.assertFalse(any(x.suffix == ".pyc" for x in self.root.rglob("*")))


class TagPolicyCoverageTest(unittest.TestCase):
    """F28 (#2812): the release tag policy is covered like the git policy."""

    def test_tag_policy_keys_are_required_and_bound_exactly(self) -> None:
        for key in c.TAG_POLICY_KEYS:
            with self.subTest(key=key):
                pid = f"tag.{key}"
                self.assertIn(pid, c.REQUIRED_POLICY_IDS)
                self.assertEqual("git-policy", c.required_class(pid))
                sources, executors = c.required_binding(pid)
                self.assertEqual(
                    [f"registry:governance_policies.tag_policy.{key}"], sources)
                self.assertIn(
                    ("checker",
                     "python -B tools/ai-governance/check_git_delivery_boundaries.py"),
                    executors)
                if key in c.TAG_ACTION_KEYS:
                    self.assertIn(("evidence", "skill:release-executor"),
                                  executors)

    def test_delete_source_branch_policy_binds_the_workflow_surface(self) -> None:
        sources, executors = c.required_binding(
            "git.delete_source_branch_after_merge")
        self.assertEqual(
            ["registry:governance_policies.git_policy.delete_source_branch_after_merge"],
            sources)
        self.assertIn(("workflow", "ai-branch-lifecycle.yml#classify"), executors)

    def test_tag_policy_group_guard_reports_missing_coverage(self) -> None:
        data = _registry()
        data["governance_policies"]["tag_policy"] = {}
        policies = [policy for policy in data["enforcement_coverage"]["policies"]
                    if not str(policy["id"]).startswith("tag.")]
        reporter = c.Reporter()
        by_id = c._matrix(data, policies, reporter)
        c._group_guards(data, by_id, reporter)
        codes = {item.code for item in reporter.items}
        self.assertIn("PC014", codes)


if __name__ == "__main__":
    unittest.main()
