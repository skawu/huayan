# Huayan 构建体系迁移矩阵（Python 编排器 → 脚本入口 + CMake 原生能力）

- 关联任务：#1194
- 相关：#931 #1076 #1077 #1117 #2190 #2200 #2204
- 目标：以根 `build.cmd` 单一跨平台薄入口 + `CMakePresets.json` + CMake Script Mode + CTest + CPack
  完整替代 `tools/build/huayan_build.py` 及 `tools/build/huayan_build/**`，删除 Python 构建编排器。
- 最低 Linux 兼容环境：Ubuntu 22.04 LTS；最低 CMake：3.22；根 `CMakePresets.json` 使用 schema v3。
- 默认开发工具来源：Qt SDK Root 的 `Tools/CMake` / `Tools/Ninja`；系统工具作为 fallback；编译器按 Platform/ABI 来源选择。
- 约束：不得引入 PowerShell 核心依赖、Python 替代品、新包管理器或默认网络下载；
  Scope 唯一事实来自 CMake target truth（`cmake/scope-targets.cmake`），不得建立第二套 JSON 解释器。

本矩阵为「删除 Python 前的完整盘点」。矩阵内每一项迁移完成并验证前，不得执行第五阶段删除。

**当前状态**：A–G 全部迁移完成，第五阶段删除已执行（见文末删除清单）。
矩阵自此转为「新旧对照存档」，用于回答「旧体系的某项能力现在落在哪里」。

> #2190 勘误：PR #1200 曾把平台薄入口实现为根 `build.cmd` + 根 `build.sh` 两个文件，
> 与 #948/#949/#1194 已批准的“唯一跨平台 `build.cmd`”基线冲突。#2190/#2191 已恢复根
> `build.cmd` 单一 polyglot 入口；下表“旧能力/旧实现位置”保留历史事实，“新实现位置”按当前事实修正。
>
> #2200 收口：最低 Linux 开发环境冻结为 Ubuntu 22.04 LTS / CMake 3.22。为兼容 CMake 3.22，
> 根 `CMakePresets.json` 收敛到 schema v3，并将原 `cmake/presets/` v6 分片机械展开到根文件；
> `workflowPresets` / `packagePresets` 退役，动作与发布阶段继续由 `HuayanBuild.cmake` 单一编排。
>
> #2204 补充：默认 Desktop Development Kit 以 Qt SDK Root 为工具分发锚点，优先复用
> `Tools/CMake` / `Tools/Ninja`；系统 CMake/Ninja 保持 fallback 与最低兼容验证路径。Linux GCC、
> Windows MSVC 仍来自 native host，Windows MinGW 优先 Qt SDK 配套工具链。Qt-forbidden Scope
> 只禁止产品 target 链接 Qt Libraries / Runtime，不禁止使用 Qt SDK 通用 Tools。

---

## A. 命令入口层

| # | 旧能力 | 旧实现位置 | 新实现位置 | 迁移方式 |
|---|---|---|---|---|
| A1 | `build.cmd <cmd>` 转发 | `build.cmd`（定位 py/python/python3 后转发） | 根 `build.cmd`（Windows Batch / POSIX Shell polyglot） | 重写为单一薄入口；先做 Development Kit 最小 bootstrap，再调用 `cmake -P cmake/scripts/HuayanBuild.cmake` |
| A2 | `doctor` 子命令 | `cli.py` → `orchestrator.run_doctor` | `cmake/scripts/HuayanDoctor.cmake` | CMake Script Mode |
| A3 | `dev` 子命令 | `orchestrator.run_dev`（pipeline dev） | `HuayanBuild.cmake` 的 `dev` 分支：environment→configure→build→unit→install→install-smoke→report | CMake Script Mode 调 Presets |
| A4 | `verify` 子命令 | `orchestrator.run_verify` | `HuayanBuild.cmake` 的 `verify` 分支（并入 dependency 与 unit/contract/integration/boundary 四层测试）；边界门禁实现在 `cmake/scripts/HuayanVerify.cmake` | CMake Script Mode + CTest |
| A5 | `release` 子命令 | `orchestrator.run_release`（pipeline release） | `HuayanBuild.cmake` 的 `release` 分支：verify 全部阶段 + package→package-smoke→license→sbom→checksum→report | CMake Script Mode + CPack |
| A6 | `clean` 语义（旧无独立子命令，靠 recipe/工作目录） | `orchestrator._work_dir` | `build.cmd clean` → `HuayanBuild.cmake` CLEAN 模式 | 新增，`file(REMOVE_RECURSE)` |
| A7 | `env` / `explain` | `cli.py` 子命令 | `doctor`（抬头输出 Scope/Config/Platform/Preset/Version/BuildDir + Scope 声明的产品与产物，后者直接读 `cmake/scope-targets.cmake`） | 合并进 A2，不再单设子命令 |
| A8 | `report` 子命令 | `cli.py` → 打印 `latest.json` 摘要 | 取消。报告仍由 `HuayanReport.cmake` 写入 `tmp/reports/latest.json`，直接查看该文件 | 有意取消：只为 cat 一个 JSON 而维护一个子命令不划算 |
| A9 | `ci` / `nightly` 子命令 | `cli.py` 子命令 + recipe | `verify` / `release` + `--scope`（见 G1、G2） | 取消独立子命令；`verify` 已并入原 `ci` 独有的 dependency 阶段，成为其超集 |
| A10 | argparse 参数解析（`--recipe` `--verbose` `--machine`） | `cli.py` | `build.cmd` 内 Windows Batch / POSIX Shell 双解析分支 + `-D` 传入 CMake Script | 手写解析，语义收敛为 `--scope/--config/--platform/--preset` |

## B. 环境与工具链发现（Development Kit / doctor）

| # | 旧能力 | 旧实现位置 | 新实现位置 | 迁移方式 |
|---|---|---|---|---|
| B1 | Qt Kit 发现（qtpaths6/文件系统扫描/QTDIR） | `qt_kit.py: discover_kit / RealKitProbe` | `build.cmd` bootstrap + `cmake/scripts/HuayanDevelopmentKit.cmake` + `HuayanDoctor.cmake` | `--qt-prefix` / `QTDIR` / `Qt6_DIR` / Qt SDK seed 定位；doctor 用 qmake query 验证真实 Qt prefix/version/mkspec |
| B2 | Qt 版本校验（requiredQtVersion 6.8.3） | `config.py` + `versioning.py: version_match` | `CMakeLists.txt` `find_package(Qt6 6.8.3 EXACT)` / `HuayanDoctor.cmake` | CMake 原生版本比较（`VERSION_EQUAL`） |
| B3 | Qt ABI 识别（msvc2022_64 / mingw_64 / gcc_64） | `qt_kit.py: select_qt_kit` ABI 推导 | `HuayanDoctor.cmake` 通过 `qmake -query QMAKE_XSPEC` 获取 mkspec 并与 Platform 校验 | 从已验证 Qt Kit 反推 ABI，不静默换 Kit |
| B4 | MSVC 发现（vswhere） | `qt_kit.py/compiler.py` | `win-msvc` 使用 Visual Studio 2022 Developer 环境 / PATH，doctor 查 `cl` | native host compiler；不由 Qt SDK Tools 替代 MSVC |
| B5 | MinGW / GCC 发现 | `compiler.py: find_compiler_for_kit` | Linux：native `g++`；Windows MinGW：`HuayanDevelopmentKit.cmake` 唯一解析 `<Qt SDK>/Tools/mingw*/bin`，无 SDK 候选才 PATH fallback | MinGW 与 Qt ABI 配套；多 SDK MinGW 候选 fail-closed；Linux GCC 保持宿主机来源 |
| B6 | 编译器与 Qt ABI 匹配性校验 | `qt_kit.py` kitPolicy | `HuayanDoctor.cmake` 的 mkspec/Platform 校验 + CMake target 边界检查 | 不匹配即 `FATAL_ERROR`，禁止静默切换 ABI |
| B7 | CMake 可执行发现与最低版本 | `cmake_discovery.py` | `build.cmd`：`HUAYAN_CMAKE` 显式覆盖 → Qt SDK `Tools/CMake` → PATH/System；根 `CMakeLists.txt`、`HuayanBuild.cmake`、`HuayanDoctor.cmake` 最低仍为 3.22 | 默认开发工具与最低兼容基线分离；#2200/#2204 原生回归测试防止抬高最低版本 |
| B8 | Ninja 发现 | `ninja.py` | `build.cmd`/`HuayanDoctor.cmake`：`HUAYAN_NINJA` 显式覆盖 → Qt SDK `Tools/Ninja` → PATH/System；解析目录注入构建子进程 PATH | 保证 doctor 与 CMake Ninja generator 使用同一候选，避免“体检可见、configure 不可见” |
| B9 | ccache 探测 | `orchestrator._detect_ccache` | `HuayanDoctor.cmake` `find_program(ccache)` | 可选，缺失仅 WARN，不再是硬依赖 |
| B10 | 本地覆盖 `.huayan/build.local.json` | `local_override.py` | `CMakeUserPresets.json`（CMake 官方本地覆盖）+ `HUAYAN_CMAKE` / `HUAYAN_NINJA` 仅用于显式工具可执行覆盖 | 用官方/受控机制替代私有 JSON |
| B11 | 宿主信息采集（OS/arch/CPU） | `report.py: gather_host_info` | `HuayanReport.cmake`（`CMAKE_HOST_SYSTEM_*` / `cmake_host_system_information`） | CMake 原生 |
| B12 | 仓库信息采集（git commit/dirty/branch） | `report.py: gather_repository_info` | `HuayanReport.cmake`（`execute_process(git)`，缺 git 时降级） | CMake Script Mode |
| B13 | Qt SDK Root / 工具来源可观测性 | 旧体系无稳定统一字段 | `HuayanDevelopmentKit.cmake` + `HuayanDoctor.cmake` 输出 Qt SDK Root、CMake/Ninja/compiler 的 path/source | #2204 新增；通用 Tools 来源不改变 Qt library dependency boundary |

## C. Scope 与 target truth

| # | 旧能力 | 旧实现位置 | 新实现位置 | 迁移方式 |
|---|---|---|---|---|
| C1 | Scope 定义（6 个 JSON） | `tools/build/config/scopes/*.json` | `cmake/scope-targets.cmake`（唯一事实源） | 删除 JSON，CMake 变量为准 |
| C2 | Scope → 产品清单 | `config.py: ScopeConfig.products` | `HUAYAN_SCOPE_PRODUCTS_<scope>` | 已存在（#1117 纯 CMake 部分），扩展校验 |
| C3 | Scope → 特性开关 | `config.py` features → `-D` 注入 | `cmake/HuayanOptions.cmake: huayan_apply_scope()` | 已存在，保持 |
| C4 | Scope → Qt 用途 | `scopes/*.json` qtUsage | `huayan_scope_qt_usage()` | 已存在，保持；`forbidden` 指产品 target 不链接 Qt Libraries/Runtime，不约束通用开发工具来源 |
| C5 | Scope target 存在性校验 | Python 侧比对 | `huayan_verify_scope_targets()`（生成期 `FATAL_ERROR`） | 已存在，接入 verify |
| C6 | 六 Scope 的 preset 表达 | recipe + `-DHUAYAN_SCOPE=` | 根 `CMakePresets.json` 中 `hy-scope-*` hidden preset，与 `hy-plat-*` / `hy-cfg-*` / `hy-base` 组合 | schema v3 `inherits` 组合；#2200 删除 `cmake/presets/` v6 分片 |
| C7 | `CMakeUserPresets.json` 生成 | `preset.py: generate_preset/write_preset/remove_preset` | 取消生成，改为版本库内 `CMakePresets.json` | 删除生成器 |

## D. 配置 / 构建 / 测试

| # | 旧能力 | 旧实现位置 | 新实现位置 | 迁移方式 |
|---|---|---|---|---|
| D1 | configure | `_run_configure` / `_stage_configure` | `cmake --preset <p>` | Presets |
| D2 | build | `_run_build` / `_stage_build` | `cmake --build --preset <p>` | Presets |
| D3 | unit 测试 | `_stage_unit`（ctest -L unit） | `ctest --preset <p> --label-regex '^unit$'`（由 `huayan_stage_tests(unit)` 调用） | CTest Presets + label |
| D4 | integration 测试 | `_stage_integration`（ctest -L integration） | `ctest --preset <p> --label-regex '^integration$'` | CTest Presets + label |
| D5 | contract 测试 | `_stage_contract` | `ctest --preset <p> --label-regex '^contract$'` | CTest Presets + label |
| D6 | 边界检查（Qt/标准 C++ 源码树静态扫描） | `boundary.py: check_qt_boundary` + `tools/architecture/boundaries.json` | `cmake/scripts/HuayanVerify.cmake: huayan_boundary_scan`（`file(GLOB_RECURSE)` + `file(READ)`），注册为 CTest `huayan.boundary` 用例；规则仍读 `tools/architecture/boundaries.json` | CMake Script Mode + CTest |
| D6a | 边界报告落盘 | `boundary.py: write_boundary_report` → `build/reports/boundary-report.json` | `cmake/scripts/HuayanVerify.cmake: huayan_write_boundary_report` → `tmp/reports/boundary-report.json`，同结构（`schemaVersion`/`command`/`scope`/`ok`/`scanned`/`violations[{path,line,rule,detail}]`/`generatedAt`） | CMake Script Mode |
| D7 | 配置期 Qt 边界门禁 | `cmake/HuayanQtPolicy.cmake: huayan_enforce_qt_boundary` | 原地保留 | 无需迁移 |
| D8 | 标准 C++ 门禁 | `cmake/HuayanStandardCpp.cmake` | 原地保留 | 无需迁移 |
| D9 | sanitizer / coverage / benchmark 阶段 | `_stage_sanitizer/_stage_coverage/_stage_benchmark` | preset cache 变量（`HUAYAN_ENABLE_ASAN` 等）+ CTest label | 降级为 preset 选项，非编排阶段 |
| D10 | 依赖锁校验（submodule + `dependencies.lock.json`） | `dependency.py: check_dependencies` | `cmake/scripts/HuayanScriptUtils.cmake: huayan_check_dependencies`；`doctor` 用存在性体检（`QUIET`），`verify`/`release` 用 `STRICT` 比对锁定提交与实际检出提交 | CMake Script Mode 读 JSON（`string(JSON ...)`） |
| D11 | 文本编码 / 乱码检查 | `orchestrator._check_text_encoding` → subprocess 调用 `tools/ai-governance/check_text_encoding.py` | **归位文档治理侧**：`tools/ai-governance/check_text_encoding.py` 原地保留，由治理脚本与 CI 直接执行；构建链不再调用 | 不迁移（见下方说明 D11） |

### 说明 D11：文本编码检查为何不迁入 CMake

旧编排器并未自己实现编码检查，只是 `subprocess` 调用文档治理脚本
`tools/ai-governance/check_text_encoding.py`。该脚本检测的是**文档乱码**
（U+FFFD 替换字符、UTF-8 误解读拉丁字节片段、平假名残留、CJK 语境下的孤立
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

因此该门禁由文档治理执行，与构建作业解耦。当前状态以当前 PR 的独立验证证据为准。

## E. 安装与发布链

| # | 旧能力 | 旧实现位置 | 新实现位置 | 迁移方式 |
|---|---|---|---|---|
| E1 | install | `_run_install` / `_stage_install` | `cmake --install`（`cmake/package/InstallRules.cmake` 唯一事实源） | CMake 原生 |
| E2 | Qt 部署（windeployqt） | Python 调用 | `cmake/package/QtDeploy.cmake: huayan_deploy_qt_app` | 已存在，保持 |
| E3 | install-smoke（安装树可运行性） | `_stage_install_smoke` | `cmake/scripts/HuayanSmoke.cmake` INSTALL 模式 | CMake Script Mode，注册为 CTest |
| E4 | install 树洁净检查（无开发期路径泄漏） | `_verify_install_tree_clean` + `_scan_for_dev_paths` | `HuayanSmoke.cmake` CLEAN_TREE 模式 | `file(GLOB_RECURSE)` + `file(STRINGS)` 扫描 |
| E5 | package（CPack） | `_run_package` / `_stage_package` | `HuayanBuild.cmake: huayan_stage_package()` 调 `cpack -C <config> -B build/artifacts`，CPack 规则在 `cmake/package/Packaging.cmake` | CPack 原生命令；不依赖 `packagePresets` |
| E6 | package-smoke（解包后可运行） | `_stage_package_smoke` + `_unpack` | `HuayanSmoke.cmake` PACKAGE 模式（`file(ARCHIVE_EXTRACT)`） | CMake 原生解包 |
| E7 | 干净目录 smoke | `_stage_package_smoke` 中临时目录 | `HuayanSmoke.cmake` 独立临时目录 | 同上 |
| E8 | manifest 生成 | `report.py: write_install_report/write_release_report` | `cmake/scripts/HuayanReport.cmake` MANIFEST 模式 | `string(JSON SET)` 组装 |
| E9 | SBOM 生成 | `_generate_sbom` | `HuayanReport.cmake` SBOM 模式（读 `dependencies.lock.json` + submodule 提交） | CMake Script Mode |
| E10 | license 汇总 | `_stage_license` | `HuayanReport.cmake` LICENSE 模式（收集 `depends/*/LICENSE*`） | `file(GLOB)` + install(FILES) |
| E11 | SHA-256 校验和 | `_stage_checksum` + `report._sha256_of` | `HuayanReport.cmake`（`file(SHA256 ...)`） | CMake 原生 |
| E12 | release report（`tmp/reports/latest.json`） | `report.py: write_report/BuildReport` | `HuayanReport.cmake` REPORT 模式 | CMake Script Mode |
| E13 | 产品版本号事实源 | `build-system.json: productVersion` | `CMakeLists.txt: project(... VERSION ...)` | CMake 原生 |

## F. 流水线编排与状态

| # | 旧能力 | 旧实现位置 | 新实现位置 | 迁移方式 |
|---|---|---|---|---|
| F1 | recipe 定义（dev/verify/ci-*/release/nightly） | `build-system.json: recipes` | 收敛为「动作 × Scope × 平台 × 配置」四维；platform/config/scope 由 schema v3 `CMakePresets.json` 表达，动作唯一由 `HuayanBuild.cmake` 表达 | 取消 recipe 命名空间，不再使用 `workflowPresets` 形成第二编排层 |
| F2 | pipeline 阶段列表 | `tools/build/config/pipelines/*.json` | `HuayanBuild.cmake` 的动作分派分支（见 A3/A4/A5） | 阶段列表进代码，不再是可配置 JSON |

### 说明 F1/F2：Preset 不承担完整流水线编排

#2200 后的 `CMakePresets.json` 使用 CMake 3.22 可消费的 schema v3，只保留 configure、build、test preset；不再定义 `workflowPresets` 或 `packagePresets`。因此 `dev` / `verify` / `release` 的阶段顺序没有第二份 Preset 事实源，完整构建与发布链的唯一编排位置始终是 `HuayanBuild.cmake` 的动作分派。

直接 `cmake --preset` / `cmake --build --preset` / `ctest --preset` 只用于 IDE 集成与底层问题定位，不能替代完整 `dev` / `verify` / `release`。发布必须走根 `build.cmd release`；Windows 使用 `build.cmd release`，Linux/macOS 使用同一文件 `./build.cmd release`。CPack 由 `HuayanBuild.cmake` 在 release 阶段直接调用，确保 install-smoke、SBOM、许可证与校验和仍处于同一链路。

| F3 | failFast | `pipelines/*.json: failFast` | `build.cmd` 内 Batch `if errorlevel` / POSIX `set -e` + CMake `FATAL_ERROR` | 原生 fail-fast |
| F4 | 阶段状态追踪与耗时 | `stages.py` | `HuayanReport.cmake` 累积 + CTest 输出 | 简化：CTest 已提供用例级耗时 |
| F5 | 错误码体系（BuildErrorCode） | `errors.py` | 入口脚本退出码 + `message(FATAL_ERROR)` 前缀约定 | 收敛为「非 0 即失败 + 明确错误文案」 |
| F6 | 日志格式化 | `log.py` | `message(STATUS/NOTICE)` | CMake 原生 |
| F7 | 子进程执行封装 | `proc.py` / `tool.py` | `execute_process()` + 统一失败处理 | CMake 原生 |
| F8 | JSON schema 校验 | `schema.py` + `tools/build/schemas/**` | 取消（配置事实源不再是私有 JSON） | 随 JSON 一并删除 |

## G. CI 与工作流

| # | 旧能力 | 旧实现位置 | 新实现位置 | 迁移方式 |
|---|---|---|---|---|
| G1 | CI 参数入口 | `.github/workflows/ci.yml`：`python3 tools/build/huayan_build.py ci --recipe ci-*` | Linux `./build.cmd verify --scope <scope> --platform linux-gcc --config Release`；Windows 同一文件 `build.cmd verify ...` | 已改写 workflow；#2190 统一为单入口 |
| G2 | nightly 全平台 | `nightly.yml`（recipe `nightly-full-platform`，RelWithDebInfo） | 根 `build.cmd` 的 `release --scope full-platform --config Release` | 已改写。配置由 RelWithDebInfo 改为 Release；Linux/macOS 以 `./build.cmd` 调用同一文件 |
| G3 | release 制品 | `release.yml` | 根 `build.cmd` 的 `release --scope full-platform --config Release` | 已改写；制品路径同步到 `build/artifacts/` |
| G4 | 编排器自测 | `_run_orchestrator_unit_tests` + `tools/build/tests/**` | 删除（仅验证 Python 编排器的用例） | 已随第五阶段删除 |
| G5 | CI 变更分类规则 | `ci.yml` classify：`tools/build/*` 触发构建 | `build.cmd` / `CMakePresets.json` / `depends/dependencies.lock.json` | 已改写；`cmake/*` 与 `CMakeLists.txt` 由既有代码规则覆盖；#2190 不再承认第二根入口 |

---

## 删除清单（第五阶段 · 已执行）

已删除，`tools/build/` 目录不再存在：

- `tools/build/huayan_build.py`
- `tools/build/huayan_build/**`（21 个模块）
- `tools/build/config/build-system.json`
- `tools/build/config/scopes/**`（6 个）、`tools/build/config/pipelines/**`（5 个）
- `tools/build/schemas/build-system.schema.json`、`pipeline.schema.json`、`scope.schema.json`
- `tools/build/tests/**`（11 个用例，均只验证 Python 编排器本身）
- `tools/build/README.md`

未删除、已迁移位置：

- `tools/build/schemas/dependencies.lock.schema.json` → `depends/dependencies.lock.schema.json`。
  锁文件本身仍是依赖校验与 SBOM 的事实源，其 schema 属于长期资产；挪到锁文件同级后，
  锁文件里那个一直悬空的 `"$schema": "dependencies.lock.schema.json"` 相对引用也终于解析得到。

**注意（避免误删）**：仓库根目录的 `schemas/` 是产品数据契约（`project.schema.json`、`page.schema.json`、`tag-service-config.schema.json` 等），与构建体系无关，不在删除范围。本次删除只涉及 `tools/build/` 下的构建私有 schema。

保留：Python 可继续用于与构建无关的可选开发工具（如 `tools/ai-governance/`、`tools/ci/`），但不得被根 `build.cmd`、CTest、CI 构建流程或发布流程强制调用。

## 无法直接迁移 / 需降级的能力（需 Owner 知悉）

| 能力 | 结论 |
|---|---|
| `local_override.py`（`.huayan/build.local.json`） | 降级为 CMake 官方 `CMakeUserPresets.json`；工具可执行文件另提供 `HUAYAN_CMAKE` / `HUAYAN_NINJA` 显式覆盖，不提交仓库 |
| `stages.py` 细粒度阶段耗时 | 降级为 `HuayanBuild.cmake` 动作阶段状态 + CTest 用例级耗时 |
| `errors.py` 结构化错误码 | 降级为退出码 + 文案约定，不再输出机器可读错误码 |
| `schema.py` JSON schema 校验 | 取消（私有配置 JSON 已删除，无校验对象） |
| vswhere 精确 MSVC 实例选择 | 交由 Visual Studio Developer 环境 / PATH 与 CMake；不从 Qt SDK Tools 猜选 MSVC |
