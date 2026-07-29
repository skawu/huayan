#!/usr/bin/env python3

import json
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
        (self.root / "CMakeLists.txt").write_text("set(CMAKE_CXX_STANDARD 20)\n", encoding="utf-8")
        (self.root / "sdk/cpp/CMakeLists.txt").write_text("set(CMAKE_CXX_STANDARD 20)\n", encoding="utf-8")

    def tearDown(self) -> None:
        self.temp.cleanup()

    def validate(self) -> list[str]:
        return validate_boundaries.validate(self.root, self.rules)

    def test_valid_baseline_passes(self) -> None:
        (self.root / "src/domain/model.hpp").write_text("struct Model {};\n", encoding="utf-8")
        self.assertEqual([], self.validate())

    def test_wrong_cxx_standard_fails(self) -> None:
        (self.root / "CMakeLists.txt").write_text("set(CMAKE_CXX_STANDARD 17)\n", encoding="utf-8")
        self.assertTrue(any("C++ 标准" in error for error in self.validate()))

    def test_qt_include_in_inner_layer_fails(self) -> None:
        (self.root / "src/domain/model.hpp").write_text("#include <QObject>\n", encoding="utf-8")
        self.assertTrue(any("Qt 头文件" in error for error in self.validate()))

    def test_qt_legacy_exception_is_allowed(self) -> None:
        (self.root / "src/domain/legacy/model.hpp").write_text("#include <QObject>\n", encoding="utf-8")
        self.assertEqual([], self.validate())

    def test_reverse_directory_reference_fails(self) -> None:
        (self.root / "src/domain/CMakeLists.txt").write_text(
            "add_subdirectory(${CMAKE_SOURCE_DIR}/services/demo)\n", encoding="utf-8"
        )
        self.assertTrue(any("反向目录依赖" in error for error in self.validate()))


if __name__ == "__main__":
    unittest.main()
