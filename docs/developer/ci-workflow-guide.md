# CI/CD 工作流指南

## 概述

本项目使用 GitHub Actions 进行持续集成和持续部署。CI 流水线采用**路径感知优化**策略，根据 PR 变更的文件路径自动选择最合适的验证路径，避免不必要的完整构建，从而节省时间和资源。

## 路径分类

| 类别 | 触发条件 | 验证内容 | 预计耗时 |
|------|---------|---------|---------|
| `docs-assets-only` | 仅变更 `docs/` 或 `assets/ui/` 目录 | Markdown 文件检查 + SVG/XML 基础校验 | ~30s |
| `qml-only` | 仅变更 `.qml` 或 `qml/` 文件 | Ubuntu 轻量构建 + install 验证（仅 Qt Charts） | ~5min |
| `shared-core` | 变更 `shared/core/` 目录 | Ubuntu + Windows 双平台构建 + install 验证 | ~15min |
| `runtime` | 变更 `runtime/` 目录 | Ubuntu + Windows 标准双平台构建 + install 验证 | ~15min |
| `release-deploy` | 变更 `release/` 或 `deploy/` 目录 | 全流水线（双平台 build/install + 单元测试） | ~20min |
| `default` | 其他变更 | 仅完成路径分类 | ~30s |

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

- **触发条件**: `category == 'shared-core'` 或 `category == 'runtime'`
- **运行环境**: Ubuntu latest + Windows latest
- **Qt 模块**: 完整安装（含 serialbus、serialport、charts、3d 等）
- **安装验证**: 执行 `cmake --install build --config Release`；Windows 额外检查 `platforms/qwindows.dll`
- **上传构建产物**

### 5. 全流水线 (`full-pipeline`)

- **触发条件**: `category == 'release-deploy'`
- **运行环境**: Ubuntu latest + Windows latest
- **Qt 模块**: 完整安装
- **安装验证**: 执行 `cmake --install build --config Release`；Windows 额外检查 `platforms/qwindows.dll`
- **额外步骤**: 运行单元测试（`ctest`）
- **上传构建产物**

## CI 性能说明

- `docs-assets-only` 是最低成本路径，只运行路径分类、文档检查和 SVG/XML 基础校验，不安装 Qt，也不会触发 Ubuntu/Windows 标准构建。
- `qml-only` 只运行 Ubuntu 轻量构建，用于快速验证 QML 变更，不触发 Windows 构建。
- `shared/core/` 与 `runtime/` 变更才进入 Ubuntu + Windows 标准构建。
- `release/` 与 `deploy/` 变更才进入 full-pipeline，避免普通开发 PR 承担发布流水线成本。

## 构建目录规则

CI 和本地开发统一只使用顶层 `build/`：

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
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
