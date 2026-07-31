"""MSVC (cl.exe) 构建环境捕获。

Ninja + cl.exe 组合要求 INCLUDE / LIB / LIBPATH / PATH 等环境变量已经由
``vcvarsall.bat`` 初始化；否则 CMake 的编译器探测与实际编译都会失败。
本模块从已解析的 cl.exe 路径反推 ``vcvarsall.bat``，运行一次并捕获生成的
环境变量，供编排器注入到所有流水线子进程。

结果按 (vcvarsall 路径, 架构) 进程内缓存，避免每个阶段重复付出
vcvarsall 的启动成本。仅使用标准库。
"""

from __future__ import annotations

import os
import subprocess
from pathlib import Path
from typing import Optional

from . import log as log_mod

# (vcvarsall_path, arch) -> env dict
_CACHE: dict[tuple[str, str], dict[str, str]] = {}


def vcvarsall_from_cl(cl_path: str) -> Optional[Path]:
    """从 cl.exe 路径反推 vcvarsall.bat。

    cl.exe 位于 ``<VS>/VC/Tools/MSVC/<ver>/bin/Host<h>/<t>/cl.exe``；
    vcvarsall 位于 ``<VS>/VC/Auxiliary/Build/vcvarsall.bat``。
    """
    p = Path(cl_path)
    for ancestor in p.parents:
        if ancestor.name.lower() == "vc":
            candidate = ancestor / "Auxiliary" / "Build" / "vcvarsall.bat"
            if candidate.is_file():
                return candidate
    return None


def capture_msvc_env(cl_path: str, arch: str = "x64") -> dict[str, str]:
    """运行 vcvarsall 并返回其导出的完整环境（失败时返回空 dict）。"""
    vcvarsall = vcvarsall_from_cl(cl_path)
    if vcvarsall is None:
        log_mod.warn(f"未从 cl.exe 反推出 vcvarsall.bat：{cl_path}")
        return {}
    key = (str(vcvarsall), arch)
    cached = _CACHE.get(key)
    if cached is not None:
        return cached

    # 注意：必须以“完整命令行字符串”形式传给 CreateProcess。若用参数列表，
    # list2cmdline 会把内层引号转义成 \"，cmd.exe 解析后报
    # “'C:\Program' 不是内部或外部命令”。/s 保证外层引号被正确剥离。
    command_line = f'cmd.exe /s /c ""{vcvarsall}" {arch} >nul 2>&1 && set"'
    try:
        result = subprocess.run(
            command_line,
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            timeout=120,
        )
    except (OSError, subprocess.SubprocessError) as exc:  # pragma: no cover
        log_mod.warn(f"vcvarsall 执行失败：{exc}")
        return {}
    if result.returncode != 0:
        log_mod.warn(f"vcvarsall 退出码 {result.returncode}，无法捕获 MSVC 环境。")
        return {}

    env: dict[str, str] = {}
    for line in result.stdout.splitlines():
        if "=" in line:
            name, _, value = line.partition("=")
            if name:
                env[name] = value
    _CACHE[key] = env
    return env


def msvc_arch_token(arch: str) -> str:
    """把编排器架构名映射为 vcvarsall 参数。"""
    return {"x86_64": "x64", "aarch64": "arm64", "i686": "x86"}.get(arch, "x64")


def merge_env(base: dict[str, str], captured: dict[str, str]) -> dict[str, str]:
    """以捕获到的 MSVC 环境覆盖 base（大小写不敏感）。

    Windows 环境变量键大小写不敏感，但 Python dict 大小写敏感：vcvars 输出
    ``Path=...`` 而 ``os.environ`` 是 ``PATH``。若直接改键名会产生 Path/PATH
    双键，子进程环境块中哪个生效未定义，实际后果是 vcvars PATH 被静默丢弃
    （Windows SDK 的 rc.exe/mt.exe 因此不可见）。这里统一保留 base 中已有的
    键名写法，仅覆盖值。
    """
    if not captured:
        return dict(base)
    merged = dict(base)
    lower_map = {k.lower(): k for k in merged}
    for name, value in captured.items():
        canonical = lower_map.get(name.lower(), name)
        merged[canonical] = value
        lower_map[name.lower()] = canonical
    return merged


def clear_cache() -> None:
    """测试辅助：清空进程内缓存。"""
    _CACHE.clear()


def _cl_smoke_ok(env: dict[str, str]) -> bool:  # pragma: no cover - 诊断辅助
    return bool(env.get("INCLUDE")) and bool(env.get("LIB"))
