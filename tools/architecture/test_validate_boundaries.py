#!/usr/bin/env python3

import tempfile
import unittest
from pathlib import Path

import validate_boundaries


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


if __name__ == "__main__":
    unittest.main()
