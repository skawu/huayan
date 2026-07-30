"""Stable error taxonomy for the Huayan build orchestrator.

Every failure discovered by the orchestrator is mapped to one of the
stable error codes defined in the build system design baseline
(`docs/zh-CN/05-软件设计/构建系统设计.md`). The code is written to the
JSON report and preserved on the process exit code so that CI and humans
can act on it deterministically.

The error codes are intentionally *not* Python exceptions on their own:
the orchestrator raises ``BuildError`` carrying a ``BuildErrorCode`` value.
"""

from __future__ import annotations

import enum
from dataclasses import dataclass, field
from typing import Iterable, Optional


class BuildErrorCode(str, enum.Enum):
    """Stable, machine readable build error categories."""

    CONFIG_INVALID = "CONFIG_INVALID"
    RECIPE_NOT_FOUND = "RECIPE_NOT_FOUND"
    SCOPE_NOT_FOUND = "SCOPE_NOT_FOUND"
    PIPELINE_NOT_FOUND = "PIPELINE_NOT_FOUND"
    PYTHON_UNSUPPORTED = "PYTHON_UNSUPPORTED"
    QT_NOT_FOUND = "QT_NOT_FOUND"
    QT_KIT_AMBIGUOUS = "QT_KIT_AMBIGUOUS"
    COMPILER_NOT_FOUND = "COMPILER_NOT_FOUND"
    COMPILER_ABI_MISMATCH = "COMPILER_ABI_MISMATCH"
    CMAKE_NOT_FOUND = "CMAKE_NOT_FOUND"
    NINJA_NOT_FOUND = "NINJA_NOT_FOUND"
    DEPENDENCY_MISSING = "DEPENDENCY_MISSING"
    DEPENDENCY_INVALID = "DEPENDENCY_INVALID"
    CMAKE_CONFIGURE_FAILED = "CMAKE_CONFIGURE_FAILED"
    BUILD_FAILED = "BUILD_FAILED"
    TEST_FAILED = "TEST_FAILED"
    INSTALL_FAILED = "INSTALL_FAILED"
    PACKAGE_FAILED = "PACKAGE_FAILED"
    VERIFY_FAILED = "VERIFY_FAILED"
    CI_ENVIRONMENT_INVALID = "CI_ENVIRONMENT_INVALID"
    INTERNAL_ERROR = "INTERNAL_ERROR"

    def __str__(self) -> str:  # pragma: no cover - cosmetic
        return self.value


# Human readable descriptions and suggested remediation for every code.
_ERROR_DESCRIPTIONS: dict[BuildErrorCode, str] = {
    BuildErrorCode.CONFIG_INVALID: "构建系统配置文件无法通过 JSON Schema 校验。",
    BuildErrorCode.RECIPE_NOT_FOUND: "请求的 Recipe 在 build-system.json 中不存在。",
    BuildErrorCode.SCOPE_NOT_FOUND: "请求的 Scope 在 config/scopes 中不存在。",
    BuildErrorCode.PIPELINE_NOT_FOUND: "请求的 Pipeline 在 config/pipelines 中不存在。",
    BuildErrorCode.PYTHON_UNSUPPORTED: "当前 Python 版本低于配置要求的最低版本。",
    BuildErrorCode.QT_NOT_FOUND: "在宿主机上未发现有 Qt Kit。",
    BuildErrorCode.QT_KIT_AMBIGUOUS: "发现多个同优先级 Qt Kit 且无法消歧。",
    BuildErrorCode.COMPILER_NOT_FOUND: "未找到与选中 Kit 兼容的 C/C++ 编译器。",
    BuildErrorCode.COMPILER_ABI_MISMATCH: "编译器 ABI 与 Qt Kit 要求的 ABI 不一致。",
    BuildErrorCode.CMAKE_NOT_FOUND: "未找到满足最低版本要求的 CMake。",
    BuildErrorCode.NINJA_NOT_FOUND: "未找到满足最低版本要求的 Ninja。",
    BuildErrorCode.DEPENDENCY_MISSING: "存在未准备的受控第三方依赖。",
    BuildErrorCode.DEPENDENCY_INVALID: "第三方依赖的版本、架构或 ABI 校验不通过。",
    BuildErrorCode.CMAKE_CONFIGURE_FAILED: "CMake 配置阶段失败。",
    BuildErrorCode.BUILD_FAILED: "CMake 构建阶段失败。",
    BuildErrorCode.TEST_FAILED: "CTest 测试阶段存在失败用例。",
    BuildErrorCode.INSTALL_FAILED: "CMake 安装阶段失败。",
    BuildErrorCode.PACKAGE_FAILED: "CPack 打包阶段失败。",
    BuildErrorCode.VERIFY_FAILED: "verify 阶段存在未通过的契约或边界检查。",
    BuildErrorCode.CI_ENVIRONMENT_INVALID: "CI 运行环境不满足统一入口要求。",
    BuildErrorCode.INTERNAL_ERROR: "编排器内部错误。",
}

_ERROR_SUGGESTIONS: dict[BuildErrorCode, str] = {
    BuildErrorCode.CONFIG_INVALID: "运行 `build.cmd report` 查看校验详情，按 Schema 修正配置后重试。",
    BuildErrorCode.RECIPE_NOT_FOUND: "运行 `build.cmd explain` 列出可用 Recipe，或检查 build-system.json。",
    BuildErrorCode.SCOPE_NOT_FOUND: "确认 config/scopes 下存在同名 JSON，且名称符合 ^[a-z][a-z0-9-]*$。",
    BuildErrorCode.PIPELINE_NOT_FOUND: "确认 config/pipelines 下存在同名 JSON。",
    BuildErrorCode.PYTHON_UNSUPPORTED: "升级到配置要求的 Python 最低版本（minimumPythonVersion）。",
    BuildErrorCode.QT_NOT_FOUND: "安装受支持的 Qt 6 开发环境，或在 .huayan/build.local.json 显式指定 Qt 前缀。",
    BuildErrorCode.QT_KIT_AMBIGUOUS: "通过 .huayan/build.local.json 显式指定单一 Kit，或卸载冲突的 Qt 安装。",
    BuildErrorCode.COMPILER_NOT_FOUND: "安装与 Qt Kit 匹配的编译器（MSVC 2022 / MinGW / GCC / Clang）。",
    BuildErrorCode.COMPILER_ABI_MISMATCH: "使用与 Qt Kit 同 ABI 的编译器（如 msvc2022_64 → MSVC 2022）。",
    BuildErrorCode.CMAKE_NOT_FOUND: "安装满足 minimumCMakeVersion 的 CMake 并加入 PATH。",
    BuildErrorCode.NINJA_NOT_FOUND: "安装 Ninja 并加入 PATH，或使用 Qt Kit 自带的 Ninja。",
    BuildErrorCode.DEPENDENCY_MISSING: "运行 `git submodule update --init --recursive` 或准备受控离线制品。",
    BuildErrorCode.DEPENDENCY_INVALID: "核对 dependencies.lock.json 中的版本/架构/ABI，必要时重新准备依赖。",
    BuildErrorCode.CMAKE_CONFIGURE_FAILED: "查看配置日志（build/logs），修复 CMake 错误后重试。",
    BuildErrorCode.BUILD_FAILED: "查看构建日志（build/logs），修复编译错误后重试。",
    BuildErrorCode.TEST_FAILED: "查看 CTest 输出（build/logs），修复失败用例后重试。",
    BuildErrorCode.INSTALL_FAILED: "查看安装日志，确认安装规则与目录权限后重试。",
    BuildErrorCode.PACKAGE_FAILED: "查看 CPack 日志，确认安装树与打包组件后重试。",
    BuildErrorCode.VERIFY_FAILED: "查看 boundary/dependency 报告，修复契约或边界违规后重试。",
    BuildErrorCode.CI_ENVIRONMENT_INVALID: "检查 CI 镜像是否包含统一的 Qt Kit 与工具链。",
    BuildErrorCode.INTERNAL_ERROR: "收集最新报告与日志并反馈给构建系统维护者。",
}


@dataclass
class BuildError(Exception):
    """An orchestrator failure carrying a stable category and context.

    Attributes:
        code: Stable :class:`BuildErrorCode` written to the JSON report.
        message: Human readable description of what went wrong.
        context: Optional free-form key/value context (never secrets).
        suggestions: Optional override list of remediation hints.
        exit_code: Process exit code to propagate.
    """

    code: BuildErrorCode
    message: Optional[str] = None
    context: dict = field(default_factory=dict)
    suggestions: Optional[list[str]] = None
    exit_code: int = 1

    def __post_init__(self) -> None:
        if self.message is None:
            self.message = _ERROR_DESCRIPTIONS.get(self.code, "未知构建错误。")
        super().__init__(self.message)

    @property
    def description(self) -> str:
        return _ERROR_DESCRIPTIONS.get(self.code, "")

    @property
    def suggested_actions(self) -> list[str]:
        if self.suggestions is not None:
            return list(self.suggestions)
        suggestion = _ERROR_SUGGESTIONS.get(self.code)
        return [suggestion] if suggestion else []

    def to_dict(self) -> dict:
        return {
            "code": self.code.value,
            "message": self.message,
            "description": self.description,
            "context": self.context,
            "suggestions": self.suggested_actions,
        }


def collect_context(parts: Iterable[tuple[str, object]]) -> dict:
    """Build a redacted context dict, dropping obviously sensitive keys."""
    blocked = {"token", "password", "secret", "pat", "key", "authorization"}
    out: dict = {}
    for key, value in parts:
        if isinstance(key, str) and key.lower() in blocked:
            continue
        if value is None:
            continue
        out[key] = value
    return out
