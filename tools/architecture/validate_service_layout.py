#!/usr/bin/env python3
"""Validate the ADR-HY-007 service deployment-unit layout.

This file is an enforcement snapshot of the 13 target deployment units defined
by ADR-HY-007. It does not describe service maturity. Any change to the target
set requires an approved ADR update before this guard may change.
"""

from __future__ import annotations

import argparse
import json
import re
from pathlib import Path


TARGET_SERVICE_UNITS = (
    "hy-service-engineering-project",
    "hy-service-engineering-asset",
    "hy-service-engineering-package",
    "hy-service-engineering-deployment",
    "hy-service-engineering-release",
    "hy-service-governance-version",
    "hy-service-runtime-engine",
    "hy-service-runtime-binding",
    "hy-service-runtime-monitor",
    "hy-service-adapter-modbus",
    "hy-service-adapter-mqtt",
    "hy-service-adapter-opcua",
    "hy-service-storage-history",
)

ADD_SUBDIRECTORY_RE = re.compile(
    r"\badd_subdirectory\s*\(\s*([^\s\)]+)", re.IGNORECASE
)


def _active_cmake_text(text: str) -> str:
    return "\n".join(line.split("#", 1)[0] for line in text.splitlines())


def _extract_subdirectories(text: str) -> list[str]:
    return ADD_SUBDIRECTORY_RE.findall(_active_cmake_text(text))


def _has_target_command(text: str, command: str, target: str) -> bool:
    active = _active_cmake_text(text)
    pattern = re.compile(
        rf"\b{re.escape(command)}\s*\(\s*{re.escape(target)}(?:\s|\))",
        re.IGNORECASE,
    )
    return bool(pattern.search(active))


def _shared_service_commands(root: Path) -> tuple[bool, bool]:
    """Recognize only the existing service helper, not arbitrary wrappers."""
    root_cmake = root / "CMakeLists.txt"
    helper = root / "cmake/HuayanService.cmake"
    if not root_cmake.is_file() or not helper.is_file():
        return False, False
    if not re.search(
        r"\binclude\s*\(\s*cmake/HuayanService\.cmake\s*\)",
        _active_cmake_text(root_cmake.read_text(encoding="utf-8")),
        re.IGNORECASE,
    ):
        return False, False
    body = re.search(
        r"\bfunction\s*\(\s*huayan_hy_service_executable\s+name\s*\)"
        r"(.*?)\bendfunction\s*\(",
        _active_cmake_text(helper.read_text(encoding="utf-8")),
        re.IGNORECASE | re.DOTALL,
    )
    if not body:
        return False, False
    implementation = body.group(1)
    creates = _has_target_command(implementation, "add_executable", "${name}")
    installs = bool(re.search(
        r"\binstall\s*\(\s*TARGETS\s+\$\{name\}(?:\s|\))",
        implementation, re.IGNORECASE,
    ))
    return creates, installs


def validate(root: Path) -> list[str]:
    errors: list[str] = []
    services_root = root / "services"
    root_cmake = services_root / "CMakeLists.txt"

    if not services_root.is_dir():
        return ["缺少 services/ 目录"]
    if not root_cmake.is_file():
        return ["缺少 services/CMakeLists.txt"]

    configured = _extract_subdirectories(root_cmake.read_text(encoding="utf-8"))
    configured_set = set(configured)
    target_set = set(TARGET_SERVICE_UNITS)

    duplicates = sorted(name for name in configured_set if configured.count(name) > 1)
    if duplicates:
        errors.append("services/CMakeLists.txt 重复装配：" + ", ".join(duplicates))

    missing_configured = sorted(target_set - configured_set)
    extra_configured = sorted(configured_set - target_set)
    if missing_configured:
        errors.append("services/CMakeLists.txt 缺少目标部署单元：" + ", ".join(missing_configured))
    if extra_configured:
        errors.append(
            "services/CMakeLists.txt 装配了未获 ADR-HY-007 批准的目录："
            + ", ".join(extra_configured)
        )

    if configured != list(TARGET_SERVICE_UNITS):
        errors.append(
            "services/CMakeLists.txt 的 13 个部署单元顺序或名称"
            "与 ADR-HY-007 执行快照不一致"
        )

    physical = {
        path.name
        for path in services_root.iterdir()
        if path.is_dir() and path.name.startswith("hy-")
    }
    missing_physical = sorted(target_set - physical)
    extra_physical = sorted(physical - target_set)
    if missing_physical:
        errors.append("缺少目标服务物理目录：" + ", ".join(missing_physical))
    if extra_physical:
        errors.append("存在未登记或 legacy 服务物理目录：" + ", ".join(extra_physical))

    shared_creates, shared_installs = _shared_service_commands(root)
    for service_name in TARGET_SERVICE_UNITS:
        service_dir = services_root / service_name
        if not service_dir.is_dir():
            continue

        cmake_path = service_dir / "CMakeLists.txt"
        config_path = service_dir / "config/default.json"
        main_path = service_dir / "src/main.cpp"

        if not cmake_path.is_file():
            errors.append(f"{service_name} 缺少 CMakeLists.txt")
        else:
            cmake_text = cmake_path.read_text(encoding="utf-8")
            uses_shared = _has_target_command(
                cmake_text, "huayan_hy_service_executable", service_name
            )
            if not (_has_target_command(cmake_text, "add_executable", service_name)
                    or (uses_shared and shared_creates)):
                errors.append(f"{service_name}/CMakeLists.txt 未创建同名可执行 target")
            install_pattern = re.compile(
                rf"\binstall\s*\(\s*TARGETS\s+{re.escape(service_name)}(?:\s|\))",
                re.IGNORECASE,
            )
            if not (install_pattern.search(_active_cmake_text(cmake_text))
                    or (uses_shared and shared_installs and shared_creates)):
                errors.append(f"{service_name}/CMakeLists.txt 未安装同名 target")

        if not main_path.is_file():
            errors.append(f"{service_name} 缺少 src/main.cpp 进程入口")

        if not config_path.is_file():
            errors.append(f"{service_name} 缺少 config/default.json")
        else:
            try:
                config = json.loads(config_path.read_text(encoding="utf-8"))
            except (OSError, json.JSONDecodeError) as exc:
                errors.append(f"{service_name}/config/default.json 无法解析：{exc}")
            else:
                actual_name = config.get("serviceName")
                if actual_name != service_name:
                    errors.append(
                        f"{service_name}/config/default.json 的 serviceName 应为 "
                        f"{service_name}，实际为 {actual_name!r}"
                    )

    return errors


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--root", default=".")
    args = parser.parse_args()
    root = Path(args.root).resolve()
    errors = validate(root)
    if errors:
        print("服务目录门禁失败：")
        for error in errors:
            print(f"- {error}")
        return 1
    print("服务目录门禁通过：13 个目标部署单元的目录、target、配置标识和安装入口一致。")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
