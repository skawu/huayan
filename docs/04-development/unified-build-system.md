# 统一构建系统（Unified Build System）

本文档是 Huayan 统一跨平台构建 / 测试 / 安装 / 打包 / 发布体系的**唯一事实参考**。
对应 Epic #931 与 Issue #949–#953，由工作分支 `build/complete-build-system-931` 落地。

> 旧入口 `build.bat` / `clean.sh` / `setup_env.sh` / `tools/product/*.ps1` /
> `tools/validation/*.ps1` 已退役；旧 CI 中的内联 `-DHUAYAN_*` 配置也已迁移到统一入口。

> ⚠️ **文档定位（compat 快照）**：本文件为 `build/complete-build-system-931` 分支的工作快照，
> **不是** canonical 事实源。统一构建体系的正式事实源为
> `docs/zh-CN/05-软件设计/构建系统设计.md`（doc_id HY-SWD-BUILD-001，生命周期 `评审中`）。
> 本文件仅作迁移期兼容参考，后续将合并回正式事实源树。

## 1. 唯一公开入口

| 平台 | 入口 | 说明 |
| --- | --- | --- |
| Windows | `build.cmd` | 仅定位 Python 并转发参数，不查找 Qt、不拼 CMake 参数、不部署 DLL |
| Linux / POSIX | `python3 tools/build/huayan_build.py` | `build.cmd` 的等价调用（**非独立公开入口**）；Windows 以 `build.cmd` 为唯一公开入口，POSIX 不提供独立脚本别名（`build.sh` 已退役） |

入口只负责转发到 `tools/build/huayan_build.py`。**所有构建逻辑都在
`tools/build/huayan_build` 包内实现。**

## 2. 命令

```
build.cmd <command> --recipe <name> [--verbose]
```

| 命令 | 作用 |
| --- | --- |
| `doctor` | 环境体检（编译器 / CMake / Ninja / Qt Kit） |
| `env` | 输出机器/人类可读环境信息（`--machine` 输出 JSON） |
| `explain` | 输出构建计划（不执行） |
| `verify` | 静态校验：配置 Schema + scope/pipeline 一致性（不执行完整构建） |
| `dev` | 开发流水线：configure / build / unit / install / install-smoke |
| `ci` | CI 流水线（同 dev 但增加 contract / integration / boundary 等门禁） |
| `release` | 发布流水线：构建 / 安装 / 打包 / 解包验证 / license / sbom / checksum / report |
| `nightly` | 夜间全量流水线：全平台全量构建 / 测试 / 安装 |
| `report` | 显示最近一次构建报告（`build/reports/latest.json`） |

`--recipe` 指定运行配方；命令名只是分发别名，**实际执行的 pipeline 由 recipe 的
`pipeline` 字段决定**（`run_pipeline` 从 `recipe.pipeline` 加载阶段）。

## 3. Recipe 与 Pipeline

### 3.1 Recipe（在 `tools/build/config/build-system.json` 的 `recipes` 中）

| Recipe | scope | pipeline | buildType | kitSelector |
| --- | --- | --- | --- | --- |
| `dev` | desktop-core | dev | Debug | host-auto |
| `verify` | desktop-core | verify | Debug | host-auto |
| `ci-linux-gcc` | desktop-core | ci | Release | gcc_64 |
| `ci-windows-msvc` | desktop-core | ci | Release | msvc2022_64 |
| `ci-windows-mingw` | desktop-core | ci | Release | mingw_64 |
| `nightly-full-platform` | full-platform | nightly | RelWithDebInfo | host-auto |
| `release` | full-platform | release | Release | host-auto |

新增 recipe = 在 `build-system.json` 的 `recipes` 中加一项（scope + pipeline +
buildType + kitSelector），并通过 `config/schemas/recipe.schema.json` 校验。

### 3.2 Pipeline（在 `tools/build/config/pipelines/*.json` 的 `stages` 中）

| Pipeline | 阶段 |
| --- | --- |
| `dev` | environment, configure, build, unit, install, install-smoke, report |
| `verify` | （静态：仅加载并校验全部 scope / pipeline Schema） |
| `ci` | environment, dependency, configure, build, unit, contract, integration, boundary, install, install-smoke, report |
| `nightly` | 全平台全量构建 / 测试 / 安装（较 release 少打包） |
| `release` | environment, dependency, configure, build, unit, contract, integration, boundary, install, install-smoke, package, package-smoke, license, sbom, checksum, report |

`failFast` 为 `true`：任一阶段失败即中断后续。

## 4. Scope 与边界门禁

- Scope 定义于 `tools/build/config/scopes/*.json`（如 `desktop-core` 含
  designer / runtime，Qt 必需；`backend-local` / `gateway-dev` 为非 Qt scope）。
- Qt 使用由 `HUAYAN_HAS_QT` 门控；`cmake/HuayanStandardCpp.cmake` 与
  `cmake/HuayanQtPolicy.cmake` 强制标准 C++ 链接闭包与 Qt 使用策略。
- `boundary` 阶段由 `tools/build/huayan_build/boundary.py` 扫描所有 CMake 文件，
  校验 Qt / 标准 C++ 目标边界，违规即失败。

## 5. CMake 事实源

- **构建 / 测试 / 安装 / 打包只走 CMake**：Python 仅生成 `CMakeUserPresets.json`
  并调用 `cmake` / `ctest` / `cpack`，绝不重新实现 target / install / package 逻辑。
- `cmake/package/` 为 install / package 单一事实源：
  - `Packaging.cmake` — 所有 `CPACK_*` 变量与 `include(CPack)`（Linux: `DEB;TGZ`，
    Windows: `ZIP;NSIS`）。根 `CMakeLists.txt` 仅 `include`。
  - `InstallRules.cmake` — 仓库级 install 规则（Windows Qt Quick 部署库、V1 示例、
    用户文档）；仓库相对路径统一用 `CMAKE_SOURCE_DIR`。
  - `QtDeploy.cmake` — `huayan_deploy_qt_app()` 封装官方
    `qt_generate_deploy_script` / `qt_deploy_runtime_dependencies` /
    `qt_deploy_qml_imports`；`HUAYAN_HAS_QT` 为假时 no-op（非 Qt scope 安全调用）。

## 6. 依赖锁定

- `dependence/dependencies.lock.json` 钉死 5 个子模块 commit。
- `cmake/dependencies/` 统一 6 个 per-dep 模块。
- `dependency` 阶段校验子模块实际 commit 与锁一致（`commit_match`），漂移即失败。

## 7. 安装树 clean-dir 校验

`install-smoke` 阶段（`orchestrator._verify_install_tree_clean`）校验安装树：
- 必须包含可执行文件；
- 禁止 `CMakeCache.txt` / `cmake_install.cmake`（**不含** `install_manifest.txt`，
  其为 `cmake --install` 合法产物）；
- 禁止泄漏开发机绝对路径（`/root/`、`C:/Users/`、`/home/` 等）。

## 8. 制品与报告

| 产物 | 路径 |
| --- | --- |
| 总报告 | `build/reports/latest.json` |
| 安装树报告 | `build/reports/install-report.json` |
| 发布制品报告 | `build/reports/release-report.json` |
| 校验和 | `build/reports/checksums.sha256` |
| SBOM | `build/reports/sbom.json` |
| 软件包 | `build/packages/`（每包附 `.sha256` 校验和副产物，报告与校验阶段已排除） |

## 9. CI / CD 工作流

| 工作流 | 触发 | 入口 |
| --- | --- | --- |
| `.github/workflows/ci.yml` | PR / push main / dispatch | `python3 tools/build/huayan_build.py ci --recipe ci-linux-gcc`（Linux）/ `build.cmd ci --recipe ci-windows-msvc`（Windows）/ `build.cmd ci --recipe ci-windows-mingw`（Windows MinGW） |
| `.github/workflows/nightly.yml` | 每日 cron + dispatch | `build.cmd nightly --recipe nightly-full-platform`（Linux/Windows 矩阵） |
| `.github/workflows/release.yml` | `v*` tag + dispatch | `build.cmd release --recipe release`（Linux/Windows 矩阵，上传制品） |

Qt 由 `jurplel/install-qt-action` 安装（设置 `Qt6_DIR`，编排器据此发现 Kit）并启用 Qt 缓存。
ccache 由编排器在检测到 `ccache` 时注入为 `CMAKE_C_COMPILER_LAUNCHER` /
`CMAKE_CXX_COMPILER_LAUNCHER`（CI 已安装 `ccache` 并通过 `actions/cache` 恢复缓存目录，
每个构建 Job 末尾的 `ccache -s` 验证命中率）。CI 的 `checkout` 使用 `submodules: recursive`
（满足 `dependency` 阶段子模块锁定校验）。

## 10. 本地验证（无 Qt 环境）

```bash
# 单元
python3 -m pytest tools/build/tests/ -q

# 非 Qt scope 端到端（backend-local 为示例）
python3 tools/build/huayan_build.py dev     --recipe dev-backend-local     --verbose
python3 tools/build/huayan_build.py release --recipe release-backend-local --verbose

# 静态契约校验（需 Qt 以解析 desktop-core，真实 CI 环境）
python3 tools/build/huayan_build.py verify --recipe dev
```

Qt scope（`desktop-core` / `full-platform`）的构建与部署需在真实 Windows / Linux
CI 验证（`install-qt-action` 已配好环境，编排器通过 `Qt6_DIR` 发现 Kit）。
