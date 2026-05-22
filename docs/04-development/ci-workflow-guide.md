# CI/CD 工作流指南

## 概述

本项目使用 GitHub Actions 进行持续集成和持续部署。CI 流水线采用**路径感知优化**策略，根据 PR 变更的文件路径自动选择最合适的验证路径，避免不必要的完整构建，从而节省时间和资源。

## 路径分类

| 类别 | 触发条件 | 验证内容 | 预计耗时 |
|------|---------|---------|---------|
| `docs-assets-only` | 仅变更 `docs/` 或 `assets/ui/` 目录 | Markdown 文件检查 + SVG/XML 基础校验 | ~30s |
| `qml-only` | 仅变更 `.qml` 或 `qml/` 文件 | Ubuntu 轻量构建 + install 验证（仅 Qt Charts） | ~5min |
| `shared-core` | 变更 `shared/core/` 目录 | Ubuntu + Windows 双平台构建 + CTest + install 验证 | ~15min |
| `runtime` | 变更 `runtime/` 目录 | Ubuntu + Windows 标准双平台构建 + CTest + install 验证 | ~15min |
| `release-deploy` | 变更 `release/` 或 `deploy/` 目录 | 全流水线（双平台 build/CTest/install） | ~20min |
| `default` | 其他变更 | Ubuntu + Windows 标准构建 + CTest + install 验证 | ~15min |

## 路径优先级

路径分类按以下优先级匹配（高优先级覆盖低优先级）：

```text
release-deploy > runtime > shared-core > qml-only > docs-assets-only
```

例如：

- 同时变更 `docs/` 和 `runtime/` → 分类为 `runtime`（标准双平台构建）
- 同时变更 `docs/` 和 `shared/core/` → 分类为 `shared-core`（双平台构建）
- 同时变更 `docs/` 和 `release/` → 分类为 `release-deploy`（全流水线）
- 仅变更 `docs/` 或 `assets/ui/` → 分类为 `docs-assets-only`（文档与资产检查）

## 工作流说明

### 1. 路径分类 Job (`classify`)

所有 PR 的第一个步骤。使用 `tj-actions/changed-files` 获取变更文件列表，然后根据路径规则确定类别。

输出：

- `category`: 分类结果（`docs-assets-only` / `qml-only` / `shared-core` / `runtime` / `release-deploy` / `default`）

### 2. 文档与资产检查 (`docs-check`)

- **触发条件**: `category == 'docs-assets-only'`
- **运行环境**: Ubuntu latest
- **操作**: 检查 `docs/` 目录下的 Markdown 文件，并对 `docs/` 与 `assets/ui/` 下的 `.svg` / `.xml` 文件做基础 XML 解析校验
- **不安装 Qt**，不进行任何构建

### 3. QML 轻量构建 (`qml-build`)

- **触发条件**: `category == 'qml-only'`
- **运行环境**: Ubuntu latest
- **Qt 模块**: 仅安装 `qtcharts`（最小依赖）
- **单平台**: 仅 Linux
- **安装验证**: 执行 `cmake --install build --config Release` 并检查 `SCADADesigner`、`SCADARuntime`、`examples/projects/v1`、`README_CN.md`

### 4. 标准双平台构建 (`standard-build`)

- **触发条件**: `category == 'shared-core'`、`category == 'runtime'` 或 `category == 'default'`
- **运行环境**: Ubuntu latest + Windows latest
- **Qt 模块**: 完整安装（含 serialbus、serialport、charts、3d 等）
- **单元测试**: 执行 `ctest --test-dir build -C Release --output-on-failure`
- **构建缓存**: 使用 `actions/cache@v4` 缓存 `build/` 下的 CMake 配置与编译中间产物，不缓存 `build/install`
- **安装验证**: 执行 `cmake --install build --config Release`；Windows 额外检查 `platforms/qwindows.dll`
- **上传构建产物**: 仅非 PR 事件上传，普通 PR 跳过 artifact 压缩和上传

### 5. 全流水线 (`full-pipeline`)

- **触发条件**: `category == 'release-deploy'`
- **运行环境**: Ubuntu latest + Windows latest
- **Qt 模块**: 完整安装
- **单元测试**: 执行 `ctest --test-dir build -C Release --output-on-failure`
- **构建缓存**: 与 `standard-build` 使用相同的 CMake 构建缓存策略
- **安装验证**: 执行 `cmake --install build --config Release`；Windows 额外检查 `platforms/qwindows.dll`
- **上传构建产物**: 仅非 PR 事件上传，普通 PR 跳过 artifact 压缩和上传

## CI 性能说明

- `docs-assets-only` 是最低成本路径，只运行路径分类、文档检查和 SVG/XML 基础校验，不安装 Qt，也不会触发 Ubuntu/Windows 标准构建。
- `qml-only` 只运行 Ubuntu 轻量构建，用于快速验证 QML 变更，不触发 Windows 构建。
- `shared/core/`、`runtime/` 与 `default` 变更进入 Ubuntu + Windows 标准构建，并运行 CTest，避免默认分类跳过核心代码验证。
- `release/` 与 `deploy/` 变更才进入 full-pipeline，避免普通开发 PR 承担发布流水线成本。

## CTest 基线

CI 使用 `HUAYAN_BUILD_TESTS` CMake 选项控制单元测试构建，默认开启。需要显式关闭时使用：

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release -DHUAYAN_BUILD_TESTS=OFF
```

当前 CTest 基线覆盖：

- `test_runtimedatabridge`
- `test_bindingengine`
- `test_projectfilereader`
- `test_statictagservice`

测试由 CMake 注册，并通过 CTest 设置 `QT_QPA_PLATFORM=offscreen`，保证 Ubuntu headless CI 不依赖宿主机显示环境。

#21 的 CTest 状态为“部分完成”：基础模型、工程读取、静态 Tag 服务、Binding/DataFlow 主路径已经进入 CTest，但仍需要持续扩展 Runtime GUI smoke、ProtocolAdapter、EventFlow、安装产物运行态与跨平台回归测试。

## 构建缓存策略

标准构建和全流水线使用多层缓存：

- Qt 安装缓存：`jurplel/install-qt-action` 的 `cache: true` 复用 Qt 6.8.3 与模块下载结果。
- APT 依赖缓存：Ubuntu job 先检查 `build-essential`、`cmake`、OpenGL/XCB 相关包是否已安装；缺失时使用 `actions/cache@v4` 缓存的 `.deb` 包作为下载缓存。
- ccache 编译缓存：Ubuntu job 使用 `CMAKE_CXX_COMPILER_LAUNCHER=ccache` 缓存 C++ 编译结果，热缓存时减少重复编译耗时。
- sccache 编译缓存：Windows job 安装 `sccache`，并通过 `CMAKE_C_COMPILER_LAUNCHER=sccache` / `CMAKE_CXX_COMPILER_LAUNCHER=sccache` 缓存 MSVC 编译结果。
- CMake 构建缓存：`actions/cache@v4` 复用 `build/` 下的 CMake 配置文件、目标目录、对象文件与 `build/bin` 中间结果，加快重复 PR 构建。

CMake 缓存 key 包含运行系统、CI 分类、缓存版本和 CMake/源码路径 hash。源码变更会生成新 key，同时通过 restore key 回退到同平台最近缓存，让 CMake 自行判定哪些目标需要重编。

缓存范围不包含 `build/install`，避免把 Qt deploy 后的安装产物作为缓存输入，也避免缓存膨胀。需要强制刷新缓存时，递增 workflow 顶层的 `HUAYAN_CMAKE_CACHE_VERSION`、`HUAYAN_APT_CACHE_VERSION`、`HUAYAN_CCACHE_CACHE_VERSION` 或 `HUAYAN_SCCACHE_CACHE_VERSION`。

Windows 标准构建不再执行 `choco install make`。当前 CMake 使用 GitHub runner 自带的 Visual Studio/MSVC 生成器，额外安装 `make` 不参与构建，只保留 `sccache` 作为编译缓存工具。

注意：GitHub hosted runner 是临时机器，APT cache 只能复用下载包，不能把已经安装进系统的 dpkg 状态跨 job 持久化。因此 Ubuntu 首次或缺包时仍需要安装到当前 runner；优化目标是跳过已存在依赖并减少重复下载时间。

PR 场景默认不上传 `build/` artifact；构建产物上传保留给 push/main 或 release/deploy 场景，避免普通 PR 在验证完成后继续承担压缩和上传 `build/` 目录的固定耗时。

## 构建目录规则

CI 和本地开发统一只使用顶层 `build/`：

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
cmake --install build --config Release
```

不要创建 `build-windows`、`build-linux`、`build-release`、`build-debug`、`build-vs` 等额外构建目录。

## 本地验证

在提交 PR 前，可以通过以下命令验证 CI 配置的语法正确性：

```bash
# 使用 act 工具本地运行 CI（需要 Docker）
act -j classify
act -j docs-check
```

## 常见问题

### Q: 为什么我的 PR 走了更重的构建路径？

A: 检查你的变更文件是否包含了高优先级的路径。例如，`runtime/` 目录的任何变更都会触发标准双平台构建；`release/` 或 `deploy/` 会触发全流水线。

### Q: 如何查看 CI 分类结果？

A: 在 GitHub Actions 页面中，展开 `classify` job，查看 `Classified as:` 输出。

### Q: docs-assets-only PR 需要等待 CI 吗？

A: 需要，但只需等待 ~30 秒的文档与资产检查，无需等待完整的 Qt 构建。
