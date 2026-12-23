#!/usr/bin/env python3

import json
import tempfile
import unittest
from pathlib import Path

import validate_service_layout


class ServiceLayoutValidationTests(unittest.TestCase):
    def setUp(self) -> None:
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)
        services = self.root / "services"
        services.mkdir(parents=True)
        (services / "CMakeLists.txt").write_text(
            "\n".join(
                f"add_subdirectory({name})"
                for name in validate_service_layout.TARGET_SERVICE_UNITS
            )
            + "\n",
            encoding="utf-8",
        )
        for name in validate_service_layout.TARGET_SERVICE_UNITS:
            service_dir = services / name
            (service_dir / "src").mkdir(parents=True)
            (service_dir / "config").mkdir(parents=True)
            (service_dir / "src/main.cpp").write_text(
                "int main() { return 0; }\n", encoding="utf-8"
            )
            (service_dir / "CMakeLists.txt").write_text(
                f"add_executable({name} src/main.cpp)\n"
                f"install(TARGETS {name} RUNTIME DESTINATION bin)\n",
                encoding="utf-8",
            )
            (service_dir / "config/default.json").write_text(
                json.dumps({"serviceName": name}, ensure_ascii=False) + "\n",
                encoding="utf-8",
            )

    def tearDown(self) -> None:
        self.temp.cleanup()

    def validate(self) -> list[str]:
        return validate_service_layout.validate(self.root)

    def test_valid_layout_passes(self) -> None:
        self.assertEqual([], self.validate())

    def use_shared_service_helper(self) -> tuple[Path, str]:
        name = validate_service_layout.TARGET_SERVICE_UNITS[0]
        (self.root / "CMakeLists.txt").write_text(
            "include(cmake/HuayanService.cmake)\n", encoding="utf-8"
        )
        (self.root / "cmake").mkdir()
        helper = self.root / "cmake/HuayanService.cmake"
        helper.write_text(
            "function(huayan_hy_service_executable name)\n"
            "  add_executable(${name} ${_a_SOURCES})\n"
            "  install(TARGETS ${name} RUNTIME DESTINATION bin)\n"
            "endfunction()\n", encoding="utf-8",
        )
        (self.root / f"services/{name}/CMakeLists.txt").write_text(
            f"huayan_hy_service_executable({name} SOURCES src/main.cpp)\n",
            encoding="utf-8",
        )
        return helper, name

    def test_shared_service_helper_passes(self) -> None:
        self.use_shared_service_helper()
        self.assertEqual([], self.validate())

    def test_shared_helper_missing_install_fails(self) -> None:
        helper, name = self.use_shared_service_helper()
        helper.write_text(
            helper.read_text(encoding="utf-8").replace(
                "  install(TARGETS ${name} RUNTIME DESTINATION bin)",
                "  # install(TARGETS ${name} RUNTIME DESTINATION bin)",
            ), encoding="utf-8",
        )
        self.assertIn(f"{name}/CMakeLists.txt 未安装同名 target", self.validate())

    def test_shared_helper_not_included_fails(self) -> None:
        _, name = self.use_shared_service_helper()
        (self.root / "CMakeLists.txt").write_text(
            "# include(cmake/HuayanService.cmake)\n", encoding="utf-8"
        )
        self.assertIn(f"{name}/CMakeLists.txt 未创建同名可执行 target", self.validate())

    def test_wrong_shared_target_fails(self) -> None:
        _, name = self.use_shared_service_helper()
        (self.root / f"services/{name}/CMakeLists.txt").write_text(
            "huayan_hy_service_executable(wrong-name SOURCES src/main.cpp)\n",
            encoding="utf-8",
        )
        self.assertIn(f"{name}/CMakeLists.txt 未创建同名可执行 target", self.validate())

    def test_extra_service_directory_fails(self) -> None:
        (self.root / "services/hy-action-service").mkdir()
        self.assertTrue(any("legacy 服务物理目录" in error for error in self.validate()))

    def test_unapproved_cmake_subdirectory_fails(self) -> None:
        cmake = self.root / "services/CMakeLists.txt"
        cmake.write_text(
            cmake.read_text(encoding="utf-8")
            + "add_subdirectory(hy-service-runtime-action)\n",
            encoding="utf-8",
        )
        self.assertTrue(any("未获 ADR-HY-007 批准" in error for error in self.validate()))

    def test_wrong_executable_target_fails(self) -> None:
        name = validate_service_layout.TARGET_SERVICE_UNITS[0]
        (self.root / f"services/{name}/CMakeLists.txt").write_text(
            "add_executable(wrong-name src/main.cpp)\n"
            f"install(TARGETS {name} RUNTIME DESTINATION bin)\n",
            encoding="utf-8",
        )
        self.assertTrue(any("未创建同名可执行 target" in error for error in self.validate()))

    def test_missing_install_target_fails(self) -> None:
        name = validate_service_layout.TARGET_SERVICE_UNITS[0]
        (self.root / f"services/{name}/CMakeLists.txt").write_text(
            f"add_executable({name} src/main.cpp)\n", encoding="utf-8"
        )
        self.assertTrue(any("未安装同名 target" in error for error in self.validate()))

    def _install_helper(self, body: str) -> None:
        (self.root / "cmake").mkdir()
        (self.root / "CMakeLists.txt").write_text(
            "include(cmake/HuayanService.cmake)\n", encoding="utf-8")
        (self.root / "cmake/HuayanService.cmake").write_text(
            "function(huayan_hy_service_executable name)\n" + body + "\nendfunction()\n",
            encoding="utf-8")

    def _use_helper(self, executable_name: str | None = None) -> str:
        name = validate_service_layout.TARGET_SERVICE_UNITS[0]
        (self.root / f"services/{name}/CMakeLists.txt").write_text(
            f"huayan_hy_service_executable({executable_name or name} SOURCES src/main.cpp CONFIG config/default.json)\n",
            encoding="utf-8")
        return name

    def test_exact_shared_helper_accepted(self) -> None:
        self._use_helper()
        self._install_helper("add_executable(${name} src/main.cpp)\n"
                             "install(TARGETS ${name} RUNTIME DESTINATION bin)")
        self.assertEqual([], self.validate())

    def test_helper_without_definition_fails(self) -> None:
        self._use_helper()
        self.assertTrue(any("未创建同名可执行 target" in e for e in self.validate()))
        self.assertTrue(any("未安装同名 target" in e for e in self.validate()))

    def test_helper_missing_install_fails(self) -> None:
        self._use_helper()
        self._install_helper("add_executable(${name} src/main.cpp)\n"
                             "# install(TARGETS ${name} RUNTIME DESTINATION bin)")
        errors = self.validate()
        self.assertFalse(any("未创建同名可执行 target" in e for e in errors))
        self.assertTrue(any("未安装同名 target" in e for e in errors))

    def test_helper_wrong_target_fails(self) -> None:
        self._use_helper("wrong-name")
        self._install_helper("add_executable(${name} src/main.cpp)\n"
                             "install(TARGETS ${name} RUNTIME DESTINATION bin)")
        self.assertTrue(any("未创建同名可执行 target" in e for e in self.validate()))

    def test_wrong_service_name_fails(self) -> None:
        name = validate_service_layout.TARGET_SERVICE_UNITS[0]
        (self.root / f"services/{name}/config/default.json").write_text(
            json.dumps({"serviceName": "wrong-name"}) + "\n", encoding="utf-8"
        )
        self.assertTrue(any("serviceName 应为" in error for error in self.validate()))


class RepositoryServiceLayoutTests(unittest.TestCase):
    def test_repository_layout_matches_adr_hy_007(self) -> None:
        root = Path(__file__).resolve().parents[2]
        self.assertEqual([], validate_service_layout.validate(root))


if __name__ == "__main__":
    unittest.main()
