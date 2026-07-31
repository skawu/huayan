# Huayan 构建体系迁移矩阵（Python 编排器 → 脚本入口 + CMake 原生能力）

- 关联任务：#1194
- 相关：#931 #1076 #1077 #1117
- 目标：以 `build.cmd` / `build.sh` 薄入口 + `CMakePresets.json` + CMake Script Mode + CTest + CPack
  完整替代 `tools/build/huayan_build.py` 及 `tools/build/huayan_build/**`，删除 Python 构建编排器。
- 约束：不得引入 PowerShell 核心依赖、Python 替代品、新包管理器或默认网络下载；
  Scope 唯一事实来自 CMake target truth（`cmake/scope-targets.cmake`），不得建立第二套 JSON 解释器。

本矩阵为「删除 Python 前的完整盘点」。矩阵内每一项迁移完成并验证前，不得执行第五阶段删除。

---

## A. 命令入口层

| # | 旧能力 | 旧实现位置 | 新实现位置 | 迁移方式 |
|---|---|---|---|---|
| A1 | `build.cmd <cmd>` 转发 | `build.cmd`（定位 py/python/python3 后转发） | `build.cmd`（Batch）+ `build.sh`（POSIX sh） | 重写为薄入口，直接调用 `cmake -P cmake/scripts/HuayanBuild.cmake` |
| A2 | `doctor` 子命令 | `cli.py` → `orchestrator.run_doctor` | `cmake/scripts/HuayanDoctor.cmake` | CMake Script Mode |
| A3 | `dev` 子命令 | `orchestrator.run_dev`（pipeline dev） | `HuayanBuild.cmake` + preset `dev-*` | Presets workflow |
| A4 | `verify` 子命令 | `orchestrator.run_verify` | `cmake/scripts/HuayanVerify.cmake` | CMake Script Mode + CTest |
| A5 | `release` 子命令 | `orchestrator.run_release`（pipeline release） | `HuayanBuild.cmake` + preset `release-*` + CPack | Presets + CPack |
| A6 | `clean` 语义（旧无独立子命令，靠 recipe/工作目录） | `orchestrator._work_dir` | `build.cmd clean` → `HuayanBuild.cmake` CLEAN 模式 | 新增，`file(REMOVE_RECURSE)` |
| A7 | `env` / `explain` / `report` / `ci` / `nightly` | `cli.py` 子命令 | `doctor --machine` / `HuayanReport.cmake` / CI 直接调用 preset | 合并到 A2/A4/A5，CI 参数入口见 G1 |
| A8 | argparse 参数解析（`--recipe` `--verbose` `--machine`） | `cli.py` | Batch/sh 参数解析 + `-D` 传入 CMake Script | 手写解析，语义收敛为 `--scope/--config/--preset` |

## B. 环境与工具链发现（doctor）

| # | 旧能力 | 旧实现位置 | 新实现位置 | 迁移方式 |
|---|---|---|---|---|
| B1 | Qt Kit 发现（qtpaths6/文件系统扫描/QTDIR） | `qt_kit.py: discover_kit / RealKitProbe` | `scripts/detect-qt.cmd` `scripts/detect-qt.sh` + `HuayanDoctor.cmake` | `find_package(Qt6 CONFIG)` 为主，脚本仅做 CMAKE_PREFIX_PATH 猜测 |
| B2 | Qt 版本校验（requiredQtVersion 6.8.3） | `config.py` + `versioning.py: version_match` | `CMakeLists.txt` `find_package(Qt6 6.8.3 EXACT)` / `HuayanDoctor.cmake` | CMake 原生版本比较（`VERSION_EQUAL`） |
| B3 | Qt ABI 识别（msvc2022_64 / mingw_64 / gcc_64） | `qt_kit.py: select_qt_kit` ABI 推导 | `HuayanDoctor.cmake` 读 `Qt6::Core` 属性 + `QT_QMAKE_TARGET_MKSPEC` | 由已找到的 Qt 反推，不再自行扫盘 |
| B4 | MSVC 发现（vswhere） | `qt_kit.py/compiler.py` | `CMakePresets.json` MSVC preset + CMake 内建 VS/Ninja 生成器探测 | 交给 CMake 与 `vcvarsall`（由 Developer Prompt 或 preset 环境提供） |
| B5 | MinGW / GCC 发现 | `compiler.py: find_compiler_for_kit` | preset `CMAKE_C(XX)_COMPILER` + `HuayanDoctor.cmake` 校验 | CMake `find_program` |
| B6 | 编译器与 Qt ABI 匹配性校验 | `qt_kit.py` kitPolicy | `HuayanDoctor.cmake` 断言（mkspec vs `CMAKE_CXX_COMPILER_ID`） | 配置期 `message(FATAL_ERROR)` |
| B7 | CMake 可执行发现与最低版本 | `cmake_discovery.py` | 入口脚本 `where/command -v cmake` + `cmake_minimum_required` | 脚本 + CMake 原生 |
| B8 | Ninja 发现 | `ninja.py` | preset `"generator": "Ninja"` + doctor `find_program(NINJA)` | CMake 原生 |
| B9 | ccache 探测 | `orchestrator._detect_ccache` | `HuayanDoctor.cmake` `find_program(CCACHE)` → `CMAKE_<LANG>_COMPILER_LAUNCHER` | 可选，缺失即跳过（不再是硬依赖） |
| B10 | 本地覆盖 `.huayan/build.local.json` | `local_override.py` | `CMakeUserPresets.json`（CMake 官方本地覆盖机制） | 用官方机制替代私有 JSON |
| B11 | 宿主信息采集（OS/arch/CPU） | `report.py: gather_host_info` | `HuayanReport.cmake`（`CMAKE_HOST_SYSTEM_*` / `cmake_host_system_information`） | CMake 原生 |
| B12 | 仓库信息采集（git commit/dirty/branch） | `report.py: gather_repository_info` | `HuayanReport.cmake`（`execute_process(git)`，缺 git 时降级） | CMake Script Mode |

## C. Scope 与 target truth

| # | 旧能力 | 旧实现位置 | 新实现位置 | 迁移方式 |
|---|---|---|---|---|
| C1 | Scope 定义（6 个 JSON） | `tools/build/config/scopes/*.json` | `cmake/scope-targets.cmake`（唯一事实源） | 删除 JSON，CMake 变量为准 |
| C2 | Scope → 产品清单 | `config.py: ScopeConfig.products` | `HUAYAN_SCOPE_PRODUCTS_<scope>` | 已存在（#1117 纯 CMake 部分），扩展校验 |
| C3 | Scope → 特性开关 | `config.py` features → `-D` 注入 | `cmake/HuayanOptions.cmake: huayan_apply_scope()` | 已存在，保持 |
| C4 | Scope → Qt 用途 | `scopes/*.json` qtUsage | `huayan_scope_qt_usage()` | 已存在，保持 |
| C5 | Scope target 存在性校验 | Python 侧比对 | `huayan_verify_scope_targets()`（生成期 `FATAL_ERROR`） | 已存在，接入 verify |
| C6 | 五 Scope 的 preset 表达 | recipe + `-DHUAYAN_SCOPE=` | `cmake/presets/scopes.json` × `platforms.json` | Presets `inherits` 组合 |
| C7 | `CMakeUserPresets.json` 生成 | `preset.py: generate_preset/write_preset/remove_preset` | 取消生成，改为版本库内 `CMakePresets.json` | 删除生成器 |

## D. 配置 / 构建 / 测试

| # | 旧能力 | 旧实现位置 | 新实现位置 | 迁移方式 |
|---|---|---|---|---|
| D1 | configure | `_run_configure` / `_stage_configure` | `cmake --preset <p>` | Presets |
| D2 | build | `_run_build` / `_stage_build` | `cmake --build --preset <p>` | Presets |
| D3 | unit 测试 | `_stage_unit`（ctest -L unit） | `ctest --preset <p>-unit`（testPresets label filter） | CTest Presets |
| D4 | integration 测试 | `_stage_integration`（ctest -L integration） | `ctest --preset <p>-integration` | CTest Presets |
| D5 | contract 测试 | `_stage_contract` | `ctest --preset <p>-contract` | CTest Presets |
| D6 | 边界检查（Qt/标准 C++ 源码树静态扫描） | `boundary.py: check_qt_boundary` + `tools/architecture/boundaries.json` | `cmake/scripts/HuayanBoundary.cmake`（`file(GLOB_RECURSE)` + `file(STRINGS)`），注册为 CTest `boundary` 用例 | CMake Script Mode + CTest |
| D7 | 配置期 Qt 边界门禁 | `cmake/HuayanQtPolicy.cmake: huayan_enforce_qt_boundary` | 原地保留 | 无需迁移 |
| D8 | 标准 C++ 门禁 | `cmake/HuayanStandardCpp.cmake` | 原地保留 | 无需迁移 |
| D9 | sanitizer / coverage / benchmark 阶段 | `_stage_sanitizer/_stage_coverage/_stage_benchmark` | preset cache 变量（`HUAYAN_ENABLE_ASAN` 等）+ CTest label | 降级为 preset 选项，非编排阶段 |
| D10 | 依赖锁校验（submodule + `dependencies.lock.json`） | `dependency.py` | `cmake/scripts/HuayanDependency.cmake`（由 doctor/verify 调用） | CMake Script Mode 读 JSON（`string(JSON ...)`） |
| D11 | 文本编码 / 乱码检查 | `orchestrator._check_text_encoding` → subprocess 调用 `tools/ai-governance/check_text_encoding.py` | **归位文档治理侧**：`tools/ai-governance/check_text_encoding.py` 原地保留，由治理脚本与 CI 直接执行；构建链不再调用 | 不迁移（见下方说明 D11） |

### 说明 D11：文本编码检查为何不迁入 CMake

旧编排器并未自己实现编码检查，只是 `subprocess` 调用文档治理脚本
`tools/ai-governance/check_text_encoding.py`。该脚本检测的是**文档乱码**
（U+FFFD 替换字符、`Ã`/`â€`/`ä¸` 等 mojibake 片段、平假名残留、CJK 语境下的孤立
问号、高密度问号串），扫描范围是 `README.md` / `docs` / `tools` /
`.github/workflows` / `schemas`，并排除 `archive`。

结论：这是**文档治理能力**，不是构建体系能力，三点理由——

1. **归属**：脚本位于 `tools/ai-governance/`，不在本次删除范围（`tools/build/**`）内，
   删除旧编排器不会带走它，能力不丢失。
2. **不可等价改写**：规则依赖 Unicode 字符类正则（`[\u4e00-\u9fff]`、
   `[\u3040-\u309f]`）。CMake 的 `string(REGEX)` 按字节匹配、不支持 Unicode 码点区间，
   强行改写只能得到一份低保真实现，并与治理侧规则长期发散——比现状更差。
3. **已有独立执行入口**：`tools/ai-governance/check_pr_writeback.py` 已将
   `python tools/ai-governance/check_text_encoding.py` 列为 PR 必跑命令，
   `tools/validation/validate_v0_1.py`、`validate_v1_0_0.py` 亦各自调用。
   构建链不调用它，反而避免了在 `build.cmd` 中重新引入 Python 依赖。

因此该门禁由 CI 的**文档治理作业**执行（见 G 段），与构建作业解耦。
当前状态：`python tools/ai-governance/check_text_encoding.py` 通过（278 个文件）。

## E. 安装与发布链

| # | 旧能力 | 旧实现位置 | 新实现位置 | 迁移方式 |
|---|---|---|---|---|
| E1 | install | `_run_install` / `_stage_install` | `cmake --install`（`cmake/package/InstallRules.cmake` 唯一事实源） | CMake 原生 |
| E2 | Qt 部署（windeployqt） | Python 调用 | `cmake/package/QtDeploy.cmake: huayan_deploy_qt_app` | 已存在，保持 |
| E3 | install-smoke（安装树可运行性） | `_stage_install_smoke` | `cmake/scripts/HuayanSmoke.cmake` INSTALL 模式 | CMake Script Mode，注册为 CTest |
| E4 | install 树洁净检查（无开发期路径泄漏） | `_verify_install_tree_clean` + `_scan_for_dev_paths` | `HuayanSmoke.cmake` CLEAN_TREE 模式 | `file(GLOB_RECURSE)` + `file(STRINGS)` 扫描 |
| E5 | package（CPack） | `_run_package` / `_stage_package` | `cpack --preset <p>` / `cmake/package/Packaging.cmake` | CPack Presets |
| E6 | package-smoke（解包后可运行） | `_stage_package_smoke` + `_unpack` | `HuayanSmoke.cmake` PACKAGE 模式（`file(ARCHIVE_EXTRACT)`） | CMake 原生解包 |
| E7 | 干净目录 smoke | `_stage_package_smoke` 中临时目录 | `HuayanSmoke.cmake` 独立临时目录 | 同上 |
| E8 | manifest 生成 | `report.py: write_install_report/write_release_report` | `cmake/scripts/HuayanReport.cmake` MANIFEST 模式 | `string(JSON SET)` 组装 |
| E9 | SBOM 生成 | `_generate_sbom` | `HuayanReport.cmake` SBOM 模式（读 `dependencies.lock.json` + submodule 提交） | CMake Script Mode |
| E10 | license 汇总 | `_stage_license` | `HuayanReport.cmake` LICENSE 模式（收集 `dependence/*/LICENSE*`） | `file(GLOB)` + install(FILES) |
| E11 | SHA-256 校验和 | `_stage_checksum` + `report._sha256_of` | `HuayanReport.cmake`（`file(SHA256 ...)`） | CMake 原生 |
| E12 | release report（`build/reports/latest.json`） | `report.py: write_report/BuildReport` | `HuayanReport.cmake` REPORT 模式 | CMake Script Mode |
| E13 | 产品版本号事实源 | `build-system.json: productVersion` | `CMakeLists.txt: project(... VERSION ...)` | CMake 原生 |

## F. 流水线编排与状态

| # | 旧能力 | 旧实现位置 | 新实现位置 | 迁移方式 |
|---|---|---|---|---|
| F1 | recipe 定义（dev/verify/ci-*/release/nightly） | `build-system.json: recipes` | `CMakePresets.json` `workflowPresets` | CMake Workflow Presets |
| F2 | pipeline 阶段列表 | `tools/build/config/pipelines/*.json` | workflow preset 的 `steps` | 同上 |
| F3 | failFast | `pipelines/*.json: failFast` | Batch/sh 入口 `if errorlevel` / `set -e` | 脚本原生 |
| F4 | 阶段状态追踪与耗时 | `stages.py` | `HuayanReport.cmake` 累积 + CTest 输出 | 简化：CTest 已提供用例级耗时 |
| F5 | 错误码体系（BuildErrorCode） | `errors.py` | 入口脚本退出码 + `message(FATAL_ERROR)` 前缀约定 | 收敛为「非 0 即失败 + 明确错误文案」 |
| F6 | 日志格式化 | `log.py` | `message(STATUS/NOTICE)` | CMake 原生 |
| F7 | 子进程执行封装 | `proc.py` / `tool.py` | `execute_process(COMMAND_ERROR_IS_FATAL ANY)` | CMake 原生 |
| F8 | JSON schema 校验 | `schema.py` + `tools/build/schemas/**` | 取消（配置事实源不再是私有 JSON） | 随 JSON 一并删除 |

## G. CI 与工作流

| # | 旧能力 | 旧实现位置 | 新实现位置 | 迁移方式 |
|---|---|---|---|---|
| G1 | CI 参数入口 | `.github/workflows/ci.yml`：`python3 tools/build/huayan_build.py ci --recipe ci-*` | `./build.sh verify --scope <s>` / `build.cmd verify --scope <s>` | 改写 workflow |
| G2 | nightly 全平台 | `nightly.yml` | `build.cmd release --scope full-platform` | 改写 workflow |
| G3 | release 制品 | `release.yml` | `build.cmd release` + `cpack --preset` | 改写 workflow |
| G4 | 编排器自测 | `_run_orchestrator_unit_tests` + `tools/build/tests/**` | 删除（仅验证 Python 编排器的用例） | 第五阶段删除 |

---

## 待删除清单（第五阶段，仅在上表全部完成后执行）

- `tools/build/huayan_build.py`
- `tools/build/huayan_build/**`（20 个模块）
- `tools/build/config/build-system.json`
- `tools/build/config/scopes/**`、`tools/build/config/pipelines/**`
- `tools/build/schemas/**`
- `tools/build/tests/**`（仅验证 Python 编排器的用例）

保留：Python 可继续用于与构建无关的可选开发工具，但不得被 `build.cmd`、CTest、CI 或发布流程强制调用。

## 无法直接迁移 / 需降级的能力（需 Owner 知悉）

| 能力 | 结论 |
|---|---|
| `local_override.py`（`.huayan/build.local.json`） | 降级为 CMake 官方 `CMakeUserPresets.json`，语义等价但文件格式变更 |
| `stages.py` 细粒度阶段耗时 | 降级为 workflow 步骤级 + CTest 用例级耗时 |
| `errors.py` 结构化错误码 | 降级为退出码 + 文案约定，不再输出机器可读错误码 |
| `schema.py` JSON schema 校验 | 取消（私有配置 JSON 已删除，无校验对象） |
| vswhere 精确 MSVC 实例选择 | 交由 CMake 生成器 / `vcvarsall` 环境，preset 可显式指定 `toolset` |
