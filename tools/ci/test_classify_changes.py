#!/usr/bin/env python3

import unittest
from pathlib import Path

import classify_changes


class ClassifyChangesTests(unittest.TestCase):
    def test_docs_governance_only_skips_heavy_build(self) -> None:
        result = classify_changes.classify([
            "docs/README.md",
            ".github/workflows/build-test.yml",
            "tools/ai-governance/check.py",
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


class BuildWorkflowTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.workflow = (
            Path(__file__).resolve().parents[2] / ".github/workflows/build-test.yml"
        ).read_text(encoding="utf-8")

    def test_linux_validation_is_split_without_reducing_coverage(self) -> None:
        self.assertIn("build-linux-platform:", self.workflow)
        self.assertIn("build-linux-qt:", self.workflow)
        self.assertIn("-DHUAYAN_BUILD_CORE=OFF", self.workflow)
        self.assertIn("-DHUAYAN_BUILD_SERVICE_SKELETONS=ON", self.workflow)
        self.assertIn("-DHUAYAN_BUILD_CORE=ON", self.workflow)
        self.assertIn("-DHUAYAN_BUILD_SERVICE_SKELETONS=OFF", self.workflow)
        self.assertEqual(2, self.workflow.count("ctest --test-dir build-"))

    def test_linux_profiles_use_ninja_and_bounded_parallelism(self) -> None:
        self.assertEqual(2, self.workflow.count("-G Ninja"))
        self.assertEqual(2, self.workflow.count("--parallel 2"))
        self.assertEqual(2, self.workflow.count("timeout-minutes: 20"))


if __name__ == "__main__":
    unittest.main()
