#!/usr/bin/env python3
"""`tools/ci/structure_guard.py` 的单元与回归测试（`#2836` D58 取证 → D59=A / D60）。

覆盖：
- **真实仓库**必须通过（本门禁长期红灯在 D60 后应转绿，此用例是回归哨兵）；
- 四项校验各自的**负向证明**（临时夹具，不触碰仓库）：
  ① 必选目录缺失 ② 禁止根存在 ③ **退役根冲突**（`docs/architecture` 类）
  ④ **服务命名**（`hy-runtime-service` 类废弃名 / `services/` 下非 `hy-service-*` 目录）
  ⑤ 清单白名单（必选项的一级目录未登记 manifest）
  ⑥ fail-closed（缺少 `rules.json` 或 manifest）

运行：`python -m unittest discover -s tools/ci -p "test_*.py"`
"""

from __future__ import annotations

import json
import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))

import structure_guard as guard  # noqa: E402


class RealRepositoryTests(unittest.TestCase):
    def test_real_repository_passes(self) -> None:
        errors = guard.run_checks(
            guard.ROOT,
            guard.REQUIRED_DIRS,
            guard.FORBIDDEN_ROOT_DIRS,
            guard.FORBIDDEN_PATHS,
        )
        self.assertEqual(errors, [], msg="真实仓库结构门禁必须通过：\n" + "\n".join(errors))

    def test_required_dirs_are_allow_listed_and_not_retired(self) -> None:
        """清单自洽性：必选项不得指向退役根，且一级段须在 manifest 白名单内。"""
        rules = json.loads((guard.ROOT / "tools" / "docs" / "rules.json").read_text(encoding="utf-8"))
        self.assertEqual(
            guard.check_retired_conflicts(rules.get("retired_roots", []), guard.REQUIRED_DIRS, {}),
            [],
        )
        manifest = json.loads(
            (guard.ROOT / "tools" / "ai-governance" / "root-directory-manifest.json").read_text(
                encoding="utf-8"
            )
        )
        names = {e["name"] for e in manifest["directories"]}
        self.assertEqual(guard.check_manifest_allowlist(guard.REQUIRED_DIRS, names), [])


class FixtureTests(unittest.TestCase):
    """负向证明：临时夹具，不写入仓库。"""

    def setUp(self) -> None:
        self._tmp = tempfile.TemporaryDirectory()
        self.root = Path(self._tmp.name)
        (self.root / "tools" / "docs").mkdir(parents=True)
        (self.root / "tools" / "ai-governance").mkdir(parents=True)
        self.write_rules(retired_roots=["docs/architecture"])
        self.write_manifest(["docs", "services", "src"])

    def tearDown(self) -> None:
        self._tmp.cleanup()

    def write_rules(self, retired_roots: list[str]) -> None:
        (self.root / "tools" / "docs" / "rules.json").write_text(
            json.dumps({"retired_roots": retired_roots}), encoding="utf-8"
        )

    def write_manifest(self, names: list[str]) -> None:
        (self.root / "tools" / "ai-governance" / "root-directory-manifest.json").write_text(
            json.dumps({"directories": [{"name": n, "status": "allowed"} for n in names]}),
            encoding="utf-8",
        )

    def mkdirs(self, *paths: str) -> None:
        for rel in paths:
            (self.root / rel).mkdir(parents=True, exist_ok=True)

    def _run_guard(self, required: list[str]) -> list[str]:
        return guard.run_checks(self.root, required, {}, {})

    def test_missing_required_dir_is_reported(self) -> None:
        self.mkdirs("docs")
        errors = self._run_guard(["docs", "src"])
        self.assertTrue(any("Required directory missing: src/" in e for e in errors), errors)

    def test_forbidden_root_is_reported(self) -> None:
        self.mkdirs("docs", "src", "core")
        errors = guard.run_checks(self.root, ["docs", "src"], {"core": "reason"}, {})
        self.assertTrue(any("Forbidden root directory exists: core/" in e for e in errors), errors)

    def test_retired_root_in_required_is_rejected(self) -> None:
        """实测缺陷：曾要求 `docs/architecture`，而它被 retired_roots 明令禁止。"""
        self.mkdirs("docs", "docs/architecture", "src")
        errors = self._run_guard(["docs", "docs/architecture", "src"])
        self.assertTrue(any("conflicts with retired root" in e for e in errors), errors)

    def test_retired_root_in_forbidden_paths_is_rejected(self) -> None:
        self.mkdirs("docs", "src")
        errors = guard.run_checks(self.root, ["docs", "src"], {}, {"docs/architecture": "x"})
        self.assertTrue(any("conflicts with retired root" in e for e in errors), errors)

    def test_stale_service_name_in_required_is_rejected(self) -> None:
        """实测缺陷：曾要求 `services/hy-runtime-service`（已废弃名）。"""
        self.mkdirs("docs", "src", "services/hy-service-runtime-engine")
        errors = self._run_guard(["docs", "src", "services/hy-runtime-service"])
        self.assertTrue(any("Required service naming violation" in e for e in errors), errors)

    def test_service_dir_naming_violation_is_rejected(self) -> None:
        self.mkdirs("docs", "src", "services/runtime-service")
        errors = self._run_guard(["docs", "src"])
        self.assertTrue(any("Service directory naming violation" in e for e in errors), errors)

    def test_required_dir_outside_manifest_allowlist_is_rejected(self) -> None:
        self.mkdirs("docs", "src", "unknown-root")
        errors = self._run_guard(["docs", "src", "unknown-root"])
        self.assertTrue(any("not allow-listed" in e for e in errors), errors)

    def test_missing_rules_json_fails_closed(self) -> None:
        (self.root / "tools" / "docs" / "rules.json").unlink()
        self.mkdirs("docs", "src")
        errors = self._run_guard(["docs", "src"])
        self.assertTrue(any("fail-closed" in e for e in errors), errors)

    def test_missing_manifest_fails_closed(self) -> None:
        (self.root / "tools" / "ai-governance" / "root-directory-manifest.json").unlink()
        self.mkdirs("docs", "src")
        errors = self._run_guard(["docs", "src"])
        self.assertTrue(any("fail-closed" in e for e in errors), errors)

    def test_clean_fixture_passes(self) -> None:
        self.mkdirs("docs", "src", "services/hy-service-runtime-engine")
        errors = self._run_guard(["docs", "src", "services/hy-service-runtime-engine"])
        self.assertEqual(errors, [])


if __name__ == "__main__":
    unittest.main()
