#!/usr/bin/env python3

import copy
import tempfile
import unittest
from pathlib import Path

import validate_boundaries


def governance_entry(path: str, *, issue: str = "#100") -> dict:
    return {
        "path": path,
        "status": "transition",
        "owner": "test-owner",
        "current_targets": ["test-target"],
        "target_layers": ["src/domain"],
        "allowed_dependencies": ["src/foundation"],
        "forbidden_dependencies": ["services"],
        "migration_issues": [issue],
        "exit_condition": "调用方迁移完成并删除旧目录。",
    }


class BoundaryValidationTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)
        self.rules = {
            "cxx_standard": "20",
            "cxx_standard_files": ["CMakeLists.txt", "sdk/cpp/CMakeLists.txt"],
            "cxx_standard_scan_roots": ["apps", "services", "src", "sdk", "tests", "tools"],
            "qt_forbidden_roots": ["src/domain", "services"],
            "qt_legacy_exceptions": ["src/domain/legacy"],
            "source_directory_governance": [
                governance_entry("src/domain/legacy")
            ],
            "reverse_dependency_rules": [
                {"from": "src", "forbidden_paths": ["services"]},
                {"from": "services", "forbidden_paths": ["apps"]},
            ],
            "source_suffixes": [".h", ".hpp", ".cpp", ".cmake"],
            "excluded_path_names": ["build", ".git"],
        }
        for rel in ["sdk/cpp", "src/domain", "src/domain/legacy", "services/demo"]:
            (self.root / rel).mkdir(parents=True, exist_ok=True)
        (self.root / "CMakeLists.txt").write_text(
            "set(CMAKE_CXX_STANDARD 20)\n", encoding="utf-8"
        )
        (self.root / "sdk/cpp/CMakeLists.txt").write_text(
            "set(CMAKE_CXX_STANDARD 20)\n", encoding="utf-8"
        )

    def tearDown(self) -> None:
        self.temp.cleanup()

    def validate(self) -> list[str]:
        return validate_boundaries.validate(self.root, self.rules)

    def test_valid_baseline_passes(self) -> None:
        (self.root / "src/domain/model.hpp").write_text("struct Model {};\n", encoding="utf-8")
        self.assertEqual([], self.validate())

    def test_retired_sdk_absence_does_not_fail_but_reintroduced_sdk_must_declare_baseline(self) -> None:
        self.rules["cxx_standard_files"] = ["CMakeLists.txt"]
        self.rules["cxx_standard_optional_files"] = ["sdk/cpp/CMakeLists.txt"]
        sdk = self.root / "sdk/cpp/CMakeLists.txt"
        sdk.unlink()
        self.assertEqual([], self.validate())
        sdk.write_text("add_library(hy_sdk INTERFACE)\n", encoding="utf-8")
        self.assertTrue(any("sdk/cpp/CMakeLists.txt 的 C++ 标准" in e for e in self.validate()))
        sdk.write_text("set(CMAKE_CXX_STANDARD 20)\n", encoding="utf-8")
        self.assertEqual([], self.validate())

    def test_removed_historical_sdk_not_required_by_current_baseline(self) -> None:
        # #2980 removed the old SDK snapshot. Retain SDK scanning if a new
        # SDK is introduced, but do not require its obsolete entry point.
        self.rules["cxx_standard_files"] = ["CMakeLists.txt"]
        sdk = self.root / "sdk/cpp/CMakeLists.txt"
        sdk.unlink()
        self.assertEqual([], self.validate())
        sdk.write_text("set(CMAKE_CXX_STANDARD 17)\n", encoding="utf-8")
        self.assertTrue(any("C++ 标准降级" in error for error in self.validate()))
        (self.root / "CMakeLists.txt").unlink()
        self.assertTrue(any("缺少 C++ 技术基线文件：CMakeLists.txt" in error for error in self.validate()))

    def test_wrong_root_cxx_standard_fails(self) -> None:
        (self.root / "CMakeLists.txt").write_text(
            "set(CMAKE_CXX_STANDARD 17)\n", encoding="utf-8"
        )
        self.assertTrue(any("C++ 标准" in error for error in self.validate()))

    def test_subdirectory_cmake_cxx_standard_downgrade_fails(self) -> None:
        (self.root / "services/demo/CMakeLists.txt").write_text(
            "set(CMAKE_CXX_STANDARD 17)\n", encoding="utf-8"
        )
        self.assertTrue(any("C++ 标准降级" in error for error in self.validate()))

    def test_target_cxx_standard_property_downgrade_fails(self) -> None:
        (self.root / "services/demo/CMakeLists.txt").write_text(
            "set_property(TARGET demo PROPERTY CXX_STANDARD 17)\n", encoding="utf-8"
        )
        self.assertTrue(any("C++ 标准降级" in error for error in self.validate()))

    def test_cxx98_is_lower_than_cxx20(self) -> None:
        (self.root / "services/demo/CMakeLists.txt").write_text(
            "set_property(TARGET demo PROPERTY CXX_STANDARD 98)\n", encoding="utf-8"
        )
        self.assertTrue(any("C++ 标准降级" in error for error in self.validate()))

    def test_compile_feature_downgrade_fails(self) -> None:
        (self.root / "services/demo/CMakeLists.txt").write_text(
            "target_compile_features(demo PRIVATE cxx_std_17)\n", encoding="utf-8"
        )
        self.assertTrue(any("C++ 标准降级" in error for error in self.validate()))

    def test_unresolved_standard_variable_fails_closed(self) -> None:
        (self.root / "services/demo/CMakeLists.txt").write_text(
            "set_property(TARGET demo PROPERTY CXX_STANDARD ${LEGACY_STD})\n",
            encoding="utf-8",
        )
        self.assertTrue(any("无法静态确认" in error for error in self.validate()))

    def test_cxx20_and_cxx23_are_allowed(self) -> None:
        (self.root / "services/demo/CMakeLists.txt").write_text(
            "set_property(TARGET demo PROPERTY CXX_STANDARD 20)\n"
            "target_compile_features(demo PRIVATE cxx_std_23)\n",
            encoding="utf-8",
        )
        self.assertEqual([], self.validate())

    def test_qt_include_in_inner_layer_fails(self) -> None:
        (self.root / "src/domain/model.hpp").write_text("#include <QObject>\n", encoding="utf-8")
        self.assertTrue(any("Qt 头文件" in error for error in self.validate()))

    def test_qt_legacy_exception_is_allowed(self) -> None:
        (self.root / "src/domain/legacy/model.hpp").write_text(
            "#include <QObject>\n", encoding="utf-8"
        )
        self.assertEqual([], self.validate())

    def test_reverse_directory_reference_fails(self) -> None:
        (self.root / "src/domain/CMakeLists.txt").write_text(
            "add_subdirectory(${CMAKE_SOURCE_DIR}/services/demo)\n", encoding="utf-8"
        )
        self.assertTrue(any("反向目录依赖" in error for error in self.validate()))

    def test_qt_legacy_exception_does_not_bypass_reverse_dependency(self) -> None:
        (self.root / "src/domain/legacy/CMakeLists.txt").write_text(
            "add_subdirectory(${CMAKE_SOURCE_DIR}/services/demo)\n", encoding="utf-8"
        )
        self.assertTrue(any("反向目录依赖" in error for error in self.validate()))

    def test_nested_directory_named_services_is_not_top_level_dependency(self) -> None:
        (self.root / "src/domain/CMakeLists.txt").write_text(
            "target_sources(domain PRIVATE ../contracts/services/port.hpp)\n",
            encoding="utf-8",
        )
        self.assertEqual([], self.validate())

    def test_missing_governance_table_fails(self) -> None:
        self.rules.pop("source_directory_governance")
        self.assertTrue(any("缺少 source_directory_governance" in error for error in self.validate()))

    def test_qt_legacy_exception_requires_governance_entry(self) -> None:
        self.rules["source_directory_governance"] = []
        errors = self.validate()
        self.assertTrue(any("source_directory_governance" in error for error in errors))

    def test_missing_owner_fails(self) -> None:
        self.rules = copy.deepcopy(self.rules)
        self.rules["source_directory_governance"][0]["owner"] = ""
        self.assertTrue(any("缺少唯一 owner" in error for error in self.validate()))

    def test_missing_exit_condition_fails(self) -> None:
        self.rules = copy.deepcopy(self.rules)
        self.rules["source_directory_governance"][0]["exit_condition"] = ""
        self.assertTrue(any("缺少退出条件" in error for error in self.validate()))

    def test_empty_migration_issues_fails(self) -> None:
        self.rules = copy.deepcopy(self.rules)
        self.rules["source_directory_governance"][0]["migration_issues"] = []
        self.assertTrue(any("migration_issues" in error for error in self.validate()))

    def test_invalid_migration_issue_fails(self) -> None:
        self.rules = copy.deepcopy(self.rules)
        self.rules["source_directory_governance"][0]["migration_issues"] = ["later"]
        self.assertTrue(any("迁移 Issue 格式非法" in error for error in self.validate()))

    def test_nonexistent_governed_directory_fails(self) -> None:
        self.rules = copy.deepcopy(self.rules)
        self.rules["source_directory_governance"].append(
            governance_entry("src/missing/common", issue="#101")
        )
        self.assertTrue(any("过渡目录不存在" in error for error in self.validate()))

    def test_noncanonical_governance_path_fails(self) -> None:
        self.rules = copy.deepcopy(self.rules)
        self.rules["source_directory_governance"][0]["path"] = "src/domain//legacy"
        self.assertTrue(any("规范 POSIX" in error for error in self.validate()))

    def test_duplicate_governance_list_item_fails(self) -> None:
        self.rules = copy.deepcopy(self.rules)
        self.rules["source_directory_governance"][0]["target_layers"] = [
            "src/domain",
            "src/domain",
        ]
        self.assertTrue(any("无重复" in error for error in self.validate()))

    def test_allowed_and_forbidden_dependency_overlap_fails(self) -> None:
        self.rules = copy.deepcopy(self.rules)
        self.rules["source_directory_governance"][0]["forbidden_dependencies"] = [
            "src/foundation"
        ]
        self.assertTrue(any("存在重叠" in error for error in self.validate()))

    def test_new_unowned_fallback_directory_fails(self) -> None:
        (self.root / "src/feature/common").mkdir(parents=True)
        self.assertTrue(any("新增无 Owner 的兜底目录" in error for error in self.validate()))

    def test_governed_fallback_directory_passes(self) -> None:
        (self.root / "src/feature/common").mkdir(parents=True)
        self.rules = copy.deepcopy(self.rules)
        self.rules["source_directory_governance"].append(
            governance_entry("src/feature/common", issue="#101")
        )
        self.assertEqual([], self.validate())


if __name__ == "__main__":
    unittest.main()
