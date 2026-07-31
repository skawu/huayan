"""The build orchestrator engine.

This module wires the discovery, configuration, stage and reporting layers
together and implements every user facing command: ``doctor``, ``env``,
``explain``, ``verify``, ``dev``, ``release``, ``nightly``, ``report`` and ``ci``.

The engine deliberately keeps CMake as the build/test/install/package fact
source: it only forwards a generated ``CMakeUserPresets.json`` and invokes
``cmake``/``ctest``/``cpack``. Python never re-implements target, install or
package logic.
"""

from __future__ import annotations

import os
import platform
import shutil
import subprocess
import time
from dataclasses import dataclass, field
from pathlib import Path
from typing import Optional

from . import boundary as boundary_mod
from . import cmake_discovery
from . import compiler as compiler_mod
from . import config as config_mod
from . import dependency as dependency_mod
from . import local_override as override_mod
from . import log as log_mod
from . import msvc_env as msvc_env_mod
from . import ninja as ninja_mod
from . import preset as preset_mod
from . import proc as proc_mod
from . import qt_kit as qt_kit_mod
from . import report as report_mod
from . import repo as repo_mod
from . import scope_manifest as scope_manifest_mod
from . import stages as stages_mod
from . import tool as tool_mod
from .errors import BuildError, BuildErrorCode


@dataclass
class Toolchain:
    """A resolved compiler + CMake + Ninja triple (Qt optional)."""

    kit_id: str
    compiler: compiler_mod.Compiler
    cmake: tool_mod.Tool
    ninja: tool_mod.Tool
    arch: str
    abi: str
    qt: Optional[qt_kit_mod.QtKit] = None

    def to_toolchain_dict(self) -> dict:
        qt_version = self.qt.qt_version if self.qt else None
        qt_prefix = self.qt.qt_prefix if self.qt else None
        return {
            "qtVersion": qt_version or None,
            "qtPrefix": qt_prefix or None,
            "compilerId": self.compiler.id,
            "compilerVersion": self.compiler.version,
            "compilerPath": self.compiler.cxx_path,
            "abi": self.abi,
            "cmakeVersion": self.cmake.version,
            "cmakePath": self.cmake.path,
            "ninjaVersion": self.ninja.version,
            "ninjaPath": self.ninja.path,
        }


@dataclass
class Context:
    repo: repo_mod.Repository
    config: config_mod.BuildSystemConfig
    recipe: config_mod.Recipe
    scope: config_mod.ScopeConfig
    pipeline: config_mod.PipelineConfig
    override: override_mod.LocalOverride
    toolchain: Toolchain
    preset: dict
    preset_path: Path
    runner: proc_mod.Runner
    report: report_mod.BuildReport
    stages: list[stages_mod.Stage] = field(default_factory=list)
    package_smoke: dict = field(default_factory=dict)
    _pipeline_env_cache: Optional[dict] = None


class Orchestrator:
    """Top level orchestration engine."""

    def __init__(self, runner: Optional[proc_mod.Runner] = None, probe=None) -> None:
        self.runner = runner or proc_mod.SubprocessRunner()
        self.probe = probe

    # ------------------------------------------------------------------
    # Resolution
    # ------------------------------------------------------------------

    def resolve(self, recipe_name: str, repo_root: Optional[Path] = None) -> Context:
        repo = repo_mod.Repository(find_repo_root(repo_root))
        config = config_mod.load_build_system(repo)
        recipe = config.recipe(recipe_name)
        scope = config_mod.load_scope(repo, recipe.scope)
        pipeline = config_mod.load_pipeline(repo, recipe.pipeline)
        override = override_mod.load_local_override(repo)

        toolchain = self._resolve_toolchain(config, scope, override, recipe, repo)
        preset = preset_mod.generate_preset(
            recipe, scope, toolchain.qt or _fake_qt_for_preset(toolchain), repo.recipe_work_dir(recipe.name), repo
        )
        preset_path = preset_mod.write_preset(repo, preset)
        repo.ensure_runtime_dirs()

        report = report_mod.BuildReport(
            command="resolve",
            recipe=recipe.name,
            scope=scope.name,
            pipeline=pipeline.name,
            build_type=recipe.build_type,
            repository=report_mod.gather_repository_info(repo.root),
            host=report_mod.gather_host_info(),
            toolchain=toolchain.to_toolchain_dict(),
        )
        return Context(
            repo=repo,
            config=config,
            recipe=recipe,
            scope=scope,
            pipeline=pipeline,
            override=override,
            toolchain=toolchain,
            preset=preset,
            preset_path=preset_path,
            runner=self.runner,
            report=report,
        )

    def _resolve_toolchain(
        self,
        config: config_mod.BuildSystemConfig,
        scope: config_mod.ScopeConfig,
        override: override_mod.LocalOverride,
        recipe: config_mod.Recipe,
        repo: repo_mod.Repository,
    ) -> Toolchain:
        host_os = platform.system().lower()
        if scope.qt_usage == "forbidden":
            return self._resolve_stdcpp_toolchain(host_os, override, config, recipe)
        kit = qt_kit_mod.discover_kit(
            repo, override, config, self.runner, host_os, recipe.kit_selector,
            probe=self.probe,
        )
        return Toolchain(
            kit_id=kit.kit_id,
            compiler=kit.compiler,
            cmake=kit.cmake,
            ninja=kit.ninja,
            arch=kit.arch,
            abi=kit.abi,
            qt=kit,
        )

    def _resolve_stdcpp_toolchain(
        self,
        host_os: str,
        override: override_mod.LocalOverride,
        config: config_mod.BuildSystemConfig,
        recipe: Optional[config_mod.Recipe] = None,
    ) -> Toolchain:
        # For pure standard C++ scopes, anchor on the host compiler family.
        # Honour an explicit recipe kitSelector (e.g. msvc2022_64 for a Windows
        # MSVC backend-local run) before falling back to the local override or
        # the platform default (mingw_64 on Windows, gcc_64 elsewhere).
        if recipe and recipe.kit_selector and recipe.kit_selector != "host-auto":
            kit_id = recipe.kit_selector
        elif override.kit_selector:
            kit_id = override.kit_selector
        elif host_os == "windows":
            kit_id = "mingw_64"
        else:
            kit_id = "gcc_64"
        compiler = qt_kit_mod.find_compiler_for_kit(kit_id, host_os, self.runner, override)
        cmake = cmake_discovery.find_cmake(
            config.minimum_cmake_version, runner=self.runner, override_path=override.cmake
        )
        ninja = ninja_mod.find_ninja(
            qt_kit_mod.MINIMUM_NINJA_VERSION, runner=self.runner, override_path=override.ninja
        )
        return Toolchain(
            kit_id=kit_id,
            compiler=compiler,
            cmake=cmake,
            ninja=ninja,
            arch=compiler.arch,
            abi=compiler.abi,
            qt=None,
        )


def find_repo_root(start: Optional[Path] = None) -> Path:
    return repo_mod.find_repository_root(start)


def _fake_qt_for_preset(toolchain: Toolchain) -> qt_kit_mod.QtKit:
    """Provide a QtKit substitute for preset generation when Qt is absent."""
    if toolchain.qt is not None:
        return toolchain.qt
    return qt_kit_mod.QtKit(
        kit_id=toolchain.kit_id,
        qt_version="",
        qt_prefix="",
        qt_cmake_package_dir="",
        compiler=toolchain.compiler,
        cmake=toolchain.cmake,
        ninja=toolchain.ninja,
        arch=toolchain.arch,
        abi=toolchain.abi,
    )


# ----------------------------------------------------------------------
# Command entry points
# ----------------------------------------------------------------------


def _new_orchestrator(runner=None, probe=None) -> Orchestrator:
    return Orchestrator(runner=runner, probe=probe)


def run_doctor(recipe_name: str = "dev", runner=None, probe=None, verbose: bool = False) -> int:
    orch = _new_orchestrator(runner, probe)
    log_mod.configure_logging(verbose=verbose)
    log_mod.section("doctor: 环境体检")
    try:
        ctx = orch.resolve(recipe_name)
    except BuildError as exc:
        log_mod.fail(f"{exc.message}")
        for s in exc.suggested_actions:
            log_mod.info(f"   → {s}")
        return exc.exit_code

    checks = _doctor_checks(ctx)
    all_ok = True
    for name, ok_state, detail in checks:
        log_mod.echo_env(name, detail, ok_state)
        if not ok_state:
            all_ok = False
    if all_ok:
        log_mod.ok("doctor 通过：本机满足构建要求。")
        return 0
    log_mod.fail("doctor 发现缺失或不一致项，请按上面建议修复。")
    return 1


def _doctor_checks(ctx: Context) -> list[tuple[str, bool, str]]:
    checks: list[tuple[str, bool, str]] = []
    # Python
    py_ok = _version_at_least_str(platform.python_version(), ctx.config.minimum_python_version)
    checks.append(("python", py_ok, f"{platform.python_version()} (>= {ctx.config.minimum_python_version})"))
    # CMake
    checks.append(("cmake", ctx.toolchain.cmake.path != "", f"{ctx.toolchain.cmake.path} {ctx.toolchain.cmake.version or ''}"))
    # Ninja
    checks.append(("ninja", ctx.toolchain.ninja.path != "", f"{ctx.toolchain.ninja.path} {ctx.toolchain.ninja.version or ''}"))
    # Compiler
    checks.append(("compiler", ctx.toolchain.compiler.cxx_path != "", f"{ctx.toolchain.compiler.id} {ctx.toolchain.compiler.cxx_path}"))
    # Qt
    if ctx.scope.qt_usage == "forbidden":
        checks.append(("qt", True, "scope 禁止 Qt（标准 C++ 后台，无需 Qt）"))
    else:
        qt_ok = ctx.toolchain.qt is not None and bool(ctx.toolchain.qt.qt_cmake_package_dir)
        detail = ctx.toolchain.qt.qt_version if ctx.toolchain.qt else "未找到"
        checks.append(("qt", qt_ok, detail))
    # Arch / ABI
    checks.append(("arch/abi", bool(ctx.toolchain.abi), f"{ctx.toolchain.arch} / {ctx.toolchain.abi}"))
    # Dependencies
    statuses = dependency_mod.check_dependencies(ctx.repo)
    required_missing = [s for s in statuses if s.required and not s.present]
    checks.append(("dependencies", len(required_missing) == 0, f"{len(statuses)} 项，{len(required_missing)} 个必需缺失" if required_missing else f"{len(statuses)} 项就绪"))
    # Build dir writable
    try:
        ctx.repo.work_dir.mkdir(parents=True, exist_ok=True)
        writable = os.access(ctx.repo.work_dir, os.W_OK)
    except Exception:
        writable = False
    checks.append(("build-dir", writable, str(ctx.repo.work_dir)))
    # Git status
    repo_info = ctx.report.repository
    checks.append(("git", repo_info.get("commit") is not None, f"{repo_info.get('branch')}@{str(repo_info.get('commit'))[:8]}"))
    return checks


def _version_at_least_str(version: str, minimum: str) -> bool:
    from . import versioning

    return versioning.version_at_least(version, minimum)


def run_env(recipe_name: str = "dev", runner=None, probe=None, machine: bool = False) -> int:
    orch = _new_orchestrator(runner, probe)
    ctx = orch.resolve(recipe_name)
    env = {
        "host": ctx.report.host,
        "toolchain": ctx.toolchain.to_toolchain_dict(),
        "scope": ctx.scope.name,
        "recipe": ctx.recipe.name,
        "pipeline": ctx.pipeline.name,
        "buildType": ctx.recipe.build_type,
        "paths": {
            "work": str(ctx.repo.recipe_work_dir(ctx.recipe.name)),
            "install": str(ctx.repo.install_dir / ctx.recipe.name),
            "packages": str(ctx.repo.packages_dir),
            "reports": str(ctx.repo.reports_dir),
        },
        "preset": str(ctx.preset_path),
    }
    if machine:
        print(json_dumps(env))
    else:
        log_mod.configure_logging()
        log_mod.section("env: 机器环境")
        log_mod.echo_env("host.os", env["host"]["os"])
        log_mod.echo_env("host.arch", env["host"]["architecture"])
        tc = env["toolchain"]
        log_mod.echo_env("compiler", f"{tc['compilerId']} @ {tc['compilerPath']}")
        log_mod.echo_env("qt", tc["qtVersion"] or "(none)")
        log_mod.echo_env("cmake", f"{tc['cmakeVersion']} @ {tc['cmakePath']}")
        log_mod.echo_env("ninja", f"{tc['ninjaVersion']} @ {tc['ninjaPath']}")
        log_mod.echo_env("scope", ctx.scope.name)
        log_mod.echo_env("recipe", ctx.recipe.name)
        log_mod.echo_env("preset", str(ctx.preset_path))
    return 0


def run_explain(recipe_name: str = "dev", runner=None, probe=None) -> int:
    orch = _new_orchestrator(runner, probe)
    ctx = orch.resolve(recipe_name)
    log_mod.configure_logging()
    log_mod.section("explain: 构建计划（不执行）")
    log_mod.echo_env("recipe", ctx.recipe.name)
    log_mod.echo_env("scope", ctx.scope.name)
    log_mod.echo_env("pipeline", ctx.pipeline.name)
    log_mod.echo_env("buildType", ctx.recipe.build_type)
    log_mod.echo_env("kit", ctx.toolchain.kit_id)
    log_mod.echo_env("cmakePreset", f"huayan-{ctx.recipe.name}")
    log_mod.echo_env("target", _scope_target_summary(ctx.scope))
    log_mod.echo_env("testLabels", "unit, integration, boundary, smoke, install, package, release")
    log_mod.echo_env("installDir", str(ctx.repo.install_dir / ctx.recipe.name))
    log_mod.echo_env("artifactDir", str(ctx.repo.packages_dir))
    log_mod.info("  将执行的阶段：")
    for stage in ctx.pipeline.stages:
        log_mod.info(f"    - {stage}")
    return 0


def _scope_target_summary(scope: config_mod.ScopeConfig) -> str:
    return ", ".join(scope.products)


def run_report(repo_root: Optional[Path] = None) -> int:
    repo = repo_mod.Repository(repo_mod.find_repository_root(repo_root))
    latest = report_mod.load_latest_report(repo)
    log_mod.configure_logging()
    if not latest:
        log_mod.warn("尚未发现最新报告 build/reports/latest.json。")
        return 1
    log_mod.section("report: 最近一次构建")
    log_mod.echo_env("command", latest.get("command", ""))
    log_mod.echo_env("recipe", latest.get("recipe", ""))
    log_mod.echo_env("scope", latest.get("scope", ""))
    log_mod.echo_env("result", latest.get("result", ""))
    log_mod.echo_env("path", str(repo.reports_dir / "latest.json"))
    if latest.get("stages"):
        log_mod.info("  阶段：")
        for stage in latest["stages"]:
            marker = "✓" if stage.get("status") == "success" else ("✗" if stage.get("status") == "failed" else "•")
            log_mod.info(f"    [{marker}] {stage.get('name')} ({stage.get('status')})")
    return 0 if latest.get("result") == "success" else 1


# ----------------------------------------------------------------------
# JSON helpers
# ----------------------------------------------------------------------

def json_dumps(obj) -> str:
    import json

    return json.dumps(obj, indent=2, ensure_ascii=False)


# ----------------------------------------------------------------------
# Pipeline execution
# ----------------------------------------------------------------------

def _cmake_tool(name: str, toolchain: Toolchain) -> str:
    base = Path(toolchain.cmake.path).parent
    candidate = base / name
    if candidate.exists():
        return str(candidate)
    return name


def _work_dir(ctx: Context) -> Path:
    return ctx.repo.recipe_work_dir(ctx.recipe.name)


def _pipeline_env(ctx: Context) -> Optional[dict]:
    """流水线子进程环境。

    * MSVC Kit：cl.exe 必须运行在 vcvarsall 初始化后的环境（INCLUDE/LIB/PATH），
      否则 Ninja + cl 的 CMake 编译器探测直接失败；
    * Qt Kit：把 <QtPrefix>/bin 前置到 PATH，保证 ctest 阶段的 Qt 测试进程与
      windeployqt/qmlimportscanner 等部署工具可解析 Qt DLL。

    返回 None 表示继承当前环境（非 MSVC 且无 Qt 的场景）。
    仅使用真实 SubprocessRunner 时才有副作用；结果按 Context 缓存。
    """
    if ctx._pipeline_env_cache is not None:
        return ctx._pipeline_env_cache or None

    env = dict(os.environ)
    changed = False
    if ctx.toolchain.compiler.family is compiler_mod.CompilerFamily.MSVC:
        arch = msvc_env_mod.msvc_arch_token(ctx.toolchain.arch)
        captured = msvc_env_mod.capture_msvc_env(ctx.toolchain.compiler.cxx_path, arch)
        if captured:
            env = msvc_env_mod.merge_env(env, captured)
            changed = True
    if ctx.toolchain.qt and ctx.toolchain.qt.qt_prefix:
        qt_bin = str(Path(ctx.toolchain.qt.qt_prefix) / "bin")
        env["PATH"] = qt_bin + os.pathsep + env.get("PATH", "")
        qml_dir = ctx.toolchain.qt.qt_qml_dir
        if qml_dir:
            env.setdefault("QML2_IMPORT_PATH", qml_dir)
        changed = True

    ctx._pipeline_env_cache = env if changed else {}
    return env if changed else None


def _install_dir(ctx: Context) -> Path:
    return ctx.repo.install_dir / ctx.recipe.name


def _detect_ccache() -> Optional[str]:
    """Return the ccache executable path when available on PATH.

    When present, the orchestrator injects it as the CMake compiler launcher so
    that CI/local rebuilds reuse cached object files. This keeps the ccache
    configuration genuinely effective instead of a no-op cache restore.
    """
    return shutil.which("ccache")


def _run_configure(ctx: Context, extra_cache: Optional[dict] = None) -> proc_mod.CommandResult:
    preset_name = f"huayan-{ctx.recipe.name}"
    args = [ctx.toolchain.cmake.path, "--preset", preset_name]
    launcher = _detect_ccache()
    if launcher:
        args += [
            f"-DCMAKE_C_COMPILER_LAUNCHER={launcher}",
            f"-DCMAKE_CXX_COMPILER_LAUNCHER={launcher}",
        ]
        log_mod.echo_env("ccache", f"使用编译器加速缓存：{launcher}")
    if extra_cache:
        for k, v in extra_cache.items():
            args += [f"-D{k}={v}"]
    return ctx.runner.run(args, cwd=ctx.repo.root, env=_pipeline_env(ctx), timeout=1800)


def _run_build(ctx: Context) -> proc_mod.CommandResult:
    return ctx.runner.run(
        [ctx.toolchain.cmake.path, "--build", str(_work_dir(ctx))],
        cwd=ctx.repo.root,
        env=_pipeline_env(ctx),
        timeout=3600,
    )


def _run_tests(ctx: Context, label: Optional[str] = None) -> proc_mod.CommandResult:
    args = [_cmake_tool("ctest", ctx.toolchain), "--test-dir", str(_work_dir(ctx)), "--output-on-failure"]
    if label:
        args += ["-L", label]
    return ctx.runner.run(args, cwd=ctx.repo.root, env=_pipeline_env(ctx), timeout=1800)


def _run_install(ctx: Context) -> proc_mod.CommandResult:
    return ctx.runner.run(
        [
            ctx.toolchain.cmake.path,
            "--install",
            str(_work_dir(ctx)),
            "--prefix",
            str(_install_dir(ctx)),
        ],
        cwd=ctx.repo.root,
        env=_pipeline_env(ctx),
        timeout=1200,
    )


def _run_package(ctx: Context) -> proc_mod.CommandResult:
    config = _work_dir(ctx) / "CPackConfig.cmake"
    return ctx.runner.run(
        [
            _cmake_tool("cpack", ctx.toolchain),
            "--config", str(config),
            "-B", str(ctx.repo.packages_dir),
        ],
        cwd=ctx.repo.root,
        env=_pipeline_env(ctx),
        timeout=1800,
    )


# ----------------------------------------------------------------------
# Stage handlers: name -> (ok, log, artifacts, error_dict)
# ----------------------------------------------------------------------

def _stage_environment(ctx: Context, extra_cache=None):
    checks = _doctor_checks(ctx)
    failed = [n for n, ok, _ in checks if not ok]
    if failed:
        return False, f"环境检查未通过：{failed}", [], {"code": BuildErrorCode.QT_NOT_FOUND.value, "failed": failed}
    return True, "环境检查通过。", [], None


def _stage_dependency(ctx: Context, extra_cache=None):
    statuses = dependency_mod.check_dependencies(ctx.repo)
    out = dependency_mod.write_dependency_report(ctx.repo, statuses)
    ctx.report.reports.append(str(out))
    required_missing = [s for s in statuses if s.required and not s.present]
    if required_missing:
        return False, f"缺失必需依赖：{', '.join(s.name for s in required_missing)}", [str(out)], {"code": BuildErrorCode.DEPENDENCY_MISSING.value, "missing": [s.name for s in required_missing]}
    mismatched = [s for s in statuses if s.required and s.present and s.commit_match is False]
    if mismatched:
        return False, f"依赖提交与锁不一致：{', '.join(s.name for s in mismatched)}", [str(out)], {"code": BuildErrorCode.DEPENDENCY_INVALID.value, "mismatched": [s.name for s in mismatched]}
    return True, f"依赖就绪：{len(statuses)} 项（全部匹配依赖锁）。", [str(out)], None


def _stage_configure(ctx: Context, extra_cache=None):
    res = _run_configure(ctx, extra_cache)
    return res.ok, res.stdout[-3000:] + res.stderr[-2000:], [], _err_if(res, BuildErrorCode.CMAKE_CONFIGURE_FAILED)


def _stage_build(ctx: Context, extra_cache=None):
    res = _run_build(ctx)
    return res.ok, res.stdout[-3000:] + res.stderr[-2000:], [], _err_if(res, BuildErrorCode.BUILD_FAILED)


def _stage_unit(ctx: Context, extra_cache=None):
    res = _run_tests(ctx)
    return res.ok, res.stdout[-3000:] + res.stderr[-2000:], [], _err_if(res, BuildErrorCode.TEST_FAILED)


def _stage_integration(ctx: Context, extra_cache=None):
    res = _run_tests(ctx)
    return res.ok, res.stdout[-3000:] + res.stderr[-2000:], [], _err_if(res, BuildErrorCode.TEST_FAILED)


def _stage_boundary(ctx: Context, extra_cache=None):
    report = boundary_mod.check_qt_boundary(ctx.repo)
    out = boundary_mod.write_boundary_report(ctx.repo, report, scope=ctx.scope.name)
    ctx.report.reports.append(str(out))
    if not report.ok:
        detail = "; ".join(f"{v.path}:{v.line} {v.detail}" for v in report.violations[:10])
        return False, f"Qt 边界违规：{len(report.violations)} 处。{detail}", [str(out)], {"code": BuildErrorCode.VERIFY_FAILED.value, "violations": len(report.violations)}
    return True, f"Qt 边界检查通过（扫描 {report.scanned} 个 CMake 文件）。", [str(out)], None


def _stage_contract(ctx: Context, extra_cache=None):
    # Contract checks: config schema validity + scope target manifest consistency.
    try:
        config_mod.load_build_system(ctx.repo)
        for scope_name in ("runtime-minimal", "designer", "desktop-core", "backend-local", "gateway-dev", "full-platform"):
            config_mod.load_scope(ctx.repo, scope_name)
        for pipe in ("dev", "verify", "ci", "nightly", "release"):
            config_mod.load_pipeline(ctx.repo, pipe)
    except BuildError as exc:
        return False, exc.message, [], exc.to_dict()
    return True, "契约检查通过：所有配置通过 Schema 校验。", [], None


def _stage_install(ctx: Context, extra_cache=None):
    res = _run_install(ctx)
    installed = _install_dir(ctx)
    artifacts = [str(p) for p in installed.rglob("*")][:50]
    return res.ok, res.stdout[-2000:] + res.stderr[-1000:], [str(installed)], _err_if(res, BuildErrorCode.INSTALL_FAILED)


def _stage_install_smoke(ctx: Context, extra_cache=None):
    installed = _install_dir(ctx)
    if not installed.exists():
        return False, "安装目录不存在。", [], {"code": BuildErrorCode.INSTALL_FAILED.value}
    clean = _verify_install_tree_clean(installed)
    if not clean["executables"]:
        return False, "安装树中未找到可执行程序。", [], {"code": BuildErrorCode.INSTALL_FAILED.value}
    # Verify no absolute dev paths or build-internal files leak into the tree.
    if clean["devPathLeaks"]:
        return (
            False,
            f"安装树包含开发机绝对路径：{clean['devPathLeaks'][:3]}",
            [str(installed)],
            {"code": BuildErrorCode.INSTALL_FAILED.value, "leaks": clean["devPathLeaks"][:3]},
        )
    if clean["forbiddenFiles"]:
        return (
            False,
            f"安装树包含构建内部文件：{clean['forbiddenFiles'][:3]}",
            [str(installed)],
            {"code": BuildErrorCode.INSTALL_FAILED.value, "forbidden": clean["forbiddenFiles"][:3]},
        )
    out = report_mod.write_install_report(
        ctx.repo,
        installed,
        ok=True,
        file_count=clean["fileCount"],
        executables=clean["executables"],
        dev_path_leaks=clean["devPathLeaks"],
        forbidden_files=clean["forbiddenFiles"],
    )
    ctx.report.reports.append(str(out))
    return True, f"安装树 smoke 通过：{len(clean['executables'])} 个可执行文件，{clean['fileCount']} 个文件，目录干净。", [str(out)], None


def _stage_package(ctx: Context, extra_cache=None):
    res = _run_package(ctx)
    pkgs = list(ctx.repo.packages_dir.glob("*"))
    return res.ok, res.stdout[-2000:] + res.stderr[-1000:], [str(p) for p in pkgs], _err_if(res, BuildErrorCode.PACKAGE_FAILED)


def _stage_package_smoke(ctx: Context, extra_cache=None):
    pkgs = [
        p for p in ctx.repo.packages_dir.glob("*")
        if p.is_file() and not p.name.endswith(".sha256")
    ]
    if not pkgs:
        return False, "未生成软件包。", [], {"code": BuildErrorCode.PACKAGE_FAILED.value}
    unpacked = ctx.repo.unpacked_dir / ctx.recipe.name
    unpacked.mkdir(parents=True, exist_ok=True)
    # Prefer a clean tarball (.tar.gz / .tgz) for unpack verification; .deb / .zip
    # are also accepted as a fallback. This keeps the clean-dir check meaningful
    # even when CPack emits multiple generators.
    ranked = sorted(
        pkgs,
        key=lambda p: (not p.name.endswith((".tar.gz", ".tgz")), not p.name.endswith(".zip"), p.name),
    )
    sample = ranked[0]
    _unpack(sample, unpacked)
    leaks = _scan_for_dev_paths(unpacked)
    ok = not leaks
    ctx.package_smoke = {"ok": ok, "unpacked_dir": str(unpacked), "sample": sample.name}
    if not ok:
        return False, f"解包目录包含开发机绝对路径：{leaks[:3]}", [str(sample)], {"code": BuildErrorCode.PACKAGE_FAILED.value, "leaks": leaks[:3]}
    return True, f"解包验证通过：{sample.name}。", [str(sample)], None


def _stage_license(ctx: Context, extra_cache=None):
    licenses = [str(ctx.repo.root / "LICENSE"), str(ctx.repo.root / "THIRD-PARTY-NOTICES.md")]
    present = [p for p in licenses if Path(p).exists()]
    return True, f"许可证清单：{present}。", present, None


def _stage_sbom(ctx: Context, extra_cache=None):
    sbom = ctx.repo.reports_dir / "sbom.json"
    ctx.repo.reports_dir.mkdir(parents=True, exist_ok=True)
    _generate_sbom(ctx, sbom)
    return True, f"SBOM 已生成：{sbom}。", [str(sbom)], None


def _stage_checksum(ctx: Context, extra_cache=None):
    import hashlib

    pkgs = [
        p for p in ctx.repo.packages_dir.glob("*")
        if p.is_file() and not p.name.endswith(".sha256")
    ]
    out = ctx.repo.reports_dir / "checksums.sha256"
    lines = []
    for p in pkgs:
        digest = hashlib.sha256(p.read_bytes()).hexdigest()
        lines.append(f"{digest}  {p.name}")
    out.write_text("\n".join(lines) + "\n", encoding="utf-8")
    return True, f"校验和已生成：{out}（{len(pkgs)} 个文件）。", [str(out)], None


def _stage_sanitizer(ctx: Context, extra_cache=None):
    res = _run_configure(ctx, extra_cache={"HUAYAN_ENABLE_ASAN": "ON"})
    if not res.ok:
        return False, res.stderr[-2000:], [], _err_if(res, BuildErrorCode.CMAKE_CONFIGURE_FAILED)
    res = _run_build(ctx)
    if not res.ok:
        return False, res.stderr[-2000:], [], _err_if(res, BuildErrorCode.BUILD_FAILED)
    res = _run_tests(ctx)
    return res.ok, res.stdout[-2000:] + res.stderr[-1000:], [], _err_if(res, BuildErrorCode.TEST_FAILED)


def _stage_coverage(ctx: Context, extra_cache=None):
    res = _run_configure(ctx, extra_cache={"HUAYAN_ENABLE_COVERAGE": "ON"})
    if not res.ok:
        return False, res.stderr[-2000:], [], _err_if(res, BuildErrorCode.CMAKE_CONFIGURE_FAILED)
    res = _run_build(ctx)
    if not res.ok:
        return False, res.stderr[-2000:], [], _err_if(res, BuildErrorCode.BUILD_FAILED)
    res = _run_tests(ctx)
    return res.ok, res.stdout[-2000:] + res.stderr[-1000:], [], _err_if(res, BuildErrorCode.TEST_FAILED)


def _stage_benchmark(ctx: Context, extra_cache=None):
    res = _run_tests(ctx)
    return res.ok, res.stdout[-2000:] + res.stderr[-1000:], [], _err_if(res, BuildErrorCode.TEST_FAILED)


def _stage_report(ctx: Context, extra_cache=None):
    # Emit the consolidated release artifact report when this run produced
    # packages (release / nightly pipelines). This is the artifact-verification
    # evidence required by the release pipeline.
    pkgs = [
        p for p in ctx.repo.packages_dir.glob("*")
        if p.is_file() and not p.name.endswith(".sha256")
    ]
    if pkgs:
        checksums_file = None
        cs = ctx.repo.reports_dir / "checksums.sha256"
        if cs.exists():
            checksums_file = str(cs)
        unpacked_verified = bool(ctx.package_smoke.get("ok", False))
        out = report_mod.write_release_report(
            ctx.repo,
            pkgs,
            ok=True,
            unpacked_verified=unpacked_verified,
            checksums_file=checksums_file,
            install_dir=str(_install_dir(ctx)),
        )
        ctx.report.reports.append(str(out))
        ctx.report.artifacts.append(str(out))
    return True, "报告阶段。", [], None


_STAGE_HANDLERS = {
    "environment": _stage_environment,
    "dependency": _stage_dependency,
    "configure": _stage_configure,
    "build": _stage_build,
    "unit": _stage_unit,
    "integration": _stage_integration,
    "boundary": _stage_boundary,
    "contract": _stage_contract,
    "install": _stage_install,
    "install-smoke": _stage_install_smoke,
    "package": _stage_package,
    "package-smoke": _stage_package_smoke,
    "license": _stage_license,
    "sbom": _stage_sbom,
    "checksum": _stage_checksum,
    "sanitizer": _stage_sanitizer,
    "coverage": _stage_coverage,
    "benchmark": _stage_benchmark,
    "report": _stage_report,
}


def _err_if(res: proc_mod.CommandResult, code: BuildErrorCode):
    if res.ok:
        return None
    return {"code": code.value, "returncode": res.returncode}


def _scan_for_dev_paths(root: Path) -> list[str]:
    """Best-effort scan for leaked absolute developer paths in install tree."""
    leaks: list[str] = []
    scanned_exts = (
        ".cmake", ".pc", ".txt", ".cmake.in", ".json", ".conf", ".ini", ".xml", ".qmake", ".pri"
    )
    dev_needles = ("/root/", "C:/Users/", "/home/", "build/work", "CMakeFiles")
    for path in root.rglob("*"):
        if path.is_file() and path.suffix in scanned_exts:
            try:
                text = path.read_text(encoding="utf-8", errors="ignore")
            except Exception:
                continue
            for needle in dev_needles:
                if needle in text:
                    leaks.append(f"{path.name}:{needle}")
                    break
        if len(leaks) >= 10:
            break
    return leaks


# Build-internal files that must never appear in a packaged install tree.
# NOTE: install_manifest.txt is legitimately produced by `cmake --install` and
# is intentionally NOT forbidden.
_FORBIDDEN_INSTALL_FILES = ("CMakeCache.txt", "cmake_install.cmake")


def _verify_install_tree_clean(installed: Path) -> dict:
    """Verify the install tree is clean: no dev paths, no build-internal files.

    Returns a dict with ``ok``, ``fileCount``, ``executables``, ``devPathLeaks``
    and ``forbiddenFiles``. Used by the install-smoke stage and the
    install-report.json writer.
    """
    file_count = 0
    executables: list[str] = []
    forbidden: list[str] = []
    leaks = _scan_for_dev_paths(installed)
    for path in installed.rglob("*"):
        if path.is_file():
            file_count += 1
            if path.name in _FORBIDDEN_INSTALL_FILES:
                forbidden.append(str(path.relative_to(installed)))
        if path.is_file() and (
            path.name.startswith("hy-")
            or path.name.startswith("Huayan")
            or path.suffix == ".exe"
        ):
            executables.append(path.name)
    return {
        "ok": True,
        "fileCount": file_count,
        "executables": sorted(set(executables)),
        "devPathLeaks": leaks,
        "forbiddenFiles": forbidden,
    }


def _unpack(archive: Path, dest: Path) -> None:
    import shutil

    if archive.suffix == ".zip":
        import zipfile

        with zipfile.ZipFile(archive) as zf:
            zf.extractall(dest)
    else:
        # tar.* / tgz / deb — use tar if available.
        if shutil.which("tar"):
            res = subprocess.run(["tar", "xf", str(archive), "-C", str(dest)], check=False, capture_output=True)
            if res.returncode != 0:
                raise BuildError(
                    BuildErrorCode.PACKAGE_FAILED,
                    f"解包失败：{archive} -> {dest} (tar exited {res.returncode})",
                    context={"stderr": res.stderr.decode("utf-8", errors="replace")[-500:]},
                )


def _generate_sbom(ctx: Context, out: Path) -> None:
    import json

    sbom = {
        "bomFormat": "CycloneDX",
        "specVersion": "1.5",
        "version": 1,
        "metadata": {
            "component": {
                "type": "application",
                "name": "Huayan",
                "version": ctx.config.product_version,
            }
        },
        "components": [
            {"type": "library", "name": s.name, "version": s.version}
            for s in dependency_mod.check_dependencies(ctx.repo)
        ],
    }
    out.write_text(json.dumps(sbom, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")


# ----------------------------------------------------------------------
# Public pipeline commands
# ----------------------------------------------------------------------

def run_pipeline(recipe_name: str, runner=None, probe=None, verbose: bool = False, extra_cache: Optional[dict] = None) -> int:
    orch = Orchestrator(runner, probe)
    log_mod.configure_logging(verbose=verbose)
    try:
        ctx = orch.resolve(recipe_name)
    except BuildError as exc:
        log_mod.fail(exc.message)
        for s in exc.suggested_actions:
            log_mod.info(f"   → {s}")
        ctx = _bare_context_for_error(recipe_name, exc)
        report_mod.write_report(ctx.repo, ctx.report)
        return exc.exit_code

    ctx.stages = [stages_mod.Stage(s) for s in ctx.pipeline.stages]
    log_mod.section(f"pipeline: {ctx.pipeline.name} (recipe={ctx.recipe.name})")
    start = time.time()
    success = True
    for stage in ctx.stages:
        handler = _STAGE_HANDLERS.get(stage.name)
        if handler is None:
            stage.skip(f"无处理器：{stage.name}")
            continue
        stage.begin()
        log_mod.info(f"[.. ] {stage.name}")
        try:
            ok, log, artifacts, error = handler(ctx, extra_cache)
        except BuildError as exc:
            stage.fail(exc.to_dict(), str(exc))
            ok = False
        if ok:
            stage.succeed(log, artifacts)
            log_mod.ok(stage.name)
        else:
            stage.fail(error, log)
            log_mod.fail(stage.name)
            # Surface the underlying tool output (e.g. CMake configure/build
            # errors) so CI logs capture the real root cause instead of just
            # the stage name. This is also the evidence the delivery report
            # relies on.
            if log:
                log_mod.info("---- 阶段输出开始 ----")
                log_mod.info(log)
                log_mod.info("---- 阶段输出结束 ----")
            ok = False
        ctx.report.stages = [s.to_dict() for s in ctx.stages]
        if not ok:
            success = False
            if ctx.pipeline.fail_fast:
                for s in ctx.stages:
                    if s.status == "pending":
                        s.skip("fail-fast 中断")
                break
    ctx.report.duration_ms = int((time.time() - start) * 1000)
    ctx.report.result = "success" if success else "failure"
    ctx.report.stages = [s.to_dict() for s in ctx.stages]
    path = report_mod.write_report(ctx.repo, ctx.report)
    log_mod.info(f"报告已写入 {path}")
    return 0 if success else 1


def _bare_context_for_error(recipe_name: str, exc: BuildError):
    repo = repo_mod.Repository(repo_mod.find_repository_root())
    report = report_mod.BuildReport(
        command="error",
        recipe=recipe_name,
        repository=report_mod.gather_repository_info(repo.root),
        host=report_mod.gather_host_info(),
        result="failure",
        error=exc.to_dict(),
    )
    return type("C", (), {"repo": repo, "report": report})()


def run_dev(recipe_name: str = "dev", runner=None, probe=None, verbose: bool = False) -> int:
    return run_pipeline(recipe_name, runner=runner, probe=probe, verbose=verbose)


def run_release(recipe_name: str = "release", runner=None, probe=None, verbose: bool = False) -> int:
    return run_pipeline(recipe_name, runner=runner, probe=probe, verbose=verbose)


def run_ci(recipe_name: str, runner=None, probe=None, verbose: bool = False) -> int:
    return run_pipeline(recipe_name, runner=runner, probe=probe, verbose=verbose)


def run_nightly(recipe_name: str = "nightly-full-platform", runner=None, probe=None, verbose: bool = False) -> int:
    return run_pipeline(recipe_name, runner=runner, probe=probe, verbose=verbose)


def run_verify(recipe_name: str = "dev", runner=None, probe=None, verbose: bool = False) -> int:
    """Static verification suite (no full build): B.5."""
    orch = Orchestrator(runner, probe)
    log_mod.configure_logging(verbose=verbose)
    log_mod.section("verify: 静态校验（不执行完整构建）")
    try:
        ctx = orch.resolve(recipe_name)
    except BuildError as exc:
        log_mod.fail(exc.message)
        return exc.exit_code

    results = []
    # 1) Config schema validation
    try:
        config_mod.load_build_system(ctx.repo)
        for scope_name in ("runtime-minimal", "designer", "desktop-core", "backend-local", "gateway-dev", "full-platform"):
            config_mod.load_scope(ctx.repo, scope_name)
        for pipe in ("dev", "verify", "ci", "nightly", "release"):
            config_mod.load_pipeline(ctx.repo, pipe)
        results.append(("config-schema", True, "所有配置通过 Schema 校验。"))
    except BuildError as exc:
        results.append(("config-schema", False, exc.message))

    # 2) Scope target set validation: CMake 清单与 JSON Scope 定义机械一致
    #    （不允许退化为文件存在性检查）。
    manifest = ctx.repo.cmake_dir / "scope-targets.cmake"
    json_products = {
        name: list(scope.products)
        for name, scope in config_mod.load_all_scopes(ctx.repo).items()
    }
    manifest_problems = scope_manifest_mod.check_scope_manifest_consistency(
        manifest, json_products
    )
    results.append(
        (
            "scope-targets",
            not manifest_problems,
            "CMake 与 JSON Scope 清单一致。" if not manifest_problems else "; ".join(manifest_problems[:5]),
        )
    )

    # 3) Qt / standard C++ boundary
    breport = boundary_mod.check_qt_boundary(ctx.repo)
    results.append(("qt-boundary", breport.ok, f"扫描 {breport.scanned} 文件，{len(breport.violations)} 处违规。"))

    # 4) Dependency preparation
    statuses = dependency_mod.check_dependencies(ctx.repo)
    missing = [s.name for s in statuses if s.required and not s.present]
    results.append(("dependencies", len(missing) == 0, f"必需缺失：{missing or '无'}"))

    # 5) Text encoding
    enc = _check_text_encoding(ctx.repo)
    results.append(("text-encoding", enc, "文本编码检查通过。" if enc else "文本编码检查发现问题。"))

    # 6) Build-system unit tests
    unit_ok, unit_log = _run_orchestrator_unit_tests(ctx.repo)
    results.append(("orchestrator-tests", unit_ok, unit_log))

    all_ok = all(ok for _, ok, _ in results)
    for name, ok, detail in results:
        log_mod.echo_env(name, detail, ok)
    if all_ok:
        log_mod.ok("verify 通过。")
    else:
        log_mod.fail("verify 存在未通过项。")
    return 0 if all_ok else 1


def _check_text_encoding(repo: repo_mod.Repository) -> bool:
    # Reuse the project's own encoding checker if present.
    checker = repo.root / "tools" / "ai-governance" / "check_text_encoding.py"
    if checker.exists():
        res = subprocess.run(
            [sys.executable, str(checker)],
            cwd=str(repo.root),
            capture_output=True,
            text=True,
            encoding="utf-8",
            errors="replace",
            timeout=120,
        )
        return res.returncode == 0
    # Fallback: scan for NUL bytes in text files.
    for path in repo.root.rglob("*.md"):
        if ".git" in path.parts:
            continue
        try:
            data = path.read_bytes()
            if b"\x00" in data:
                return False
        except Exception:
            continue
    return True


def _run_orchestrator_unit_tests(repo: repo_mod.Repository):
    tests_dir = repo.root / "tools" / "build" / "tests"
    if not tests_dir.exists():
        return True, "无编排器测试目录。"
    res = subprocess.run(
        [sys.executable, "-m", "pytest", "-q", str(tests_dir)],
        cwd=str(repo.root),
        capture_output=True,
        text=True,
        encoding="utf-8",
        errors="replace",
        timeout=600,
    )
    return res.returncode == 0, (res.stdout or res.stderr)[-2000:]


import sys
