#!/usr/bin/env python3
"""`tools/ci/classify_changes.py` 的分类行为测试。

注（`#2836` D63 取证，2026-09-19）：原 `BuildWorkflowTests` 已删除 —— 它读取
`.github/workflows/build-test.yml`，该文件**已不存在**；且现行 `ci.yml` 与全仓任何 workflow
都不含其断言标记（`build-linux-platform:`/`build-linux-qt:`/`-DHUAYAN_BUILD_CORE=OFF`/
`-G Ninja`/`--parallel 2`/`timeout-minutes: 20`）⇒ 该类**无现行归属**，改指向 `ci.yml`
只会写死另一份易碎断言。分类器本体（`ClassifyChangesTests`）保持有效并继续测试。
"""

import unittest

import classify_changes


class ClassifyChangesTests(unittest.TestCase):
    def test_docs_governance_only_skips_heavy_build(self) -> None:
        result = classify_changes.classify([
            "docs/README.md",
            ".github/workflows/build-test.yml",
            "tools/project-gates/check.py",
        ])
        self.assertEqual("docs-governance-only", result.category)
        self.assertFalse(result.requires_qt_build)
        self.assertFalse(result.run_windows)

    def test_nested_service_change_requires_linux_build(self) -> None:
        result = classify_changes.classify([
            "services/hy-service-runtime-engine/config/default.json"
        ])
        self.assertEqual("code", result.category)
        self.assertTrue(result.requires_qt_build)
        self.assertFalse(result.run_windows)

    def test_cpp_change_requires_linux_build(self) -> None:
        result = classify_changes.classify(["src/domain/model.cpp"])
        self.assertEqual("code", result.category)
        self.assertTrue(result.requires_qt_build)

    def test_qml_change_requires_linux_build(self) -> None:
        result = classify_changes.classify(["apps/designer/qml/Main.qml"])
        self.assertEqual("qml-or-ui", result.category)
        self.assertTrue(result.requires_qt_build)

    def test_code_takes_precedence_over_qml(self) -> None:
        result = classify_changes.classify([
            "apps/designer/qml/Main.qml",
            "src/application/use_case.cpp",
        ])
        self.assertEqual("code", result.category)
        self.assertTrue(result.requires_qt_build)

    def test_release_deploy_requires_windows(self) -> None:
        result = classify_changes.classify(["deploy/package.yaml"])
        self.assertEqual("release-deploy", result.category)
        self.assertTrue(result.requires_qt_build)
        self.assertTrue(result.run_windows)

    def test_manual_full_matrix_requires_windows(self) -> None:
        result = classify_changes.classify([], full_matrix=True)
        self.assertEqual("manual-full-matrix", result.category)
        self.assertTrue(result.requires_qt_build)
        self.assertTrue(result.run_windows)

    def test_unknown_path_fails_closed_as_code(self) -> None:
        result = classify_changes.classify(["new-area/config.json"])
        self.assertEqual("code", result.category)
        self.assertTrue(result.requires_qt_build)

    def test_windows_path_is_normalized(self) -> None:
        result = classify_changes.classify([
            r"services\hy-service-runtime-engine\config\default.json"
        ])
        self.assertEqual("code", result.category)
        self.assertTrue(result.requires_qt_build)


if __name__ == "__main__":
    unittest.main()
