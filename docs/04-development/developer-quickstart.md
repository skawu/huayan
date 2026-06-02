# 华颜开发者快速上手（V1.0.0.0）

> Status: active
> Language: CN
> Last updated: 2026-05-25

## 1. 目标

本文档提供华颜 V1.0.0.0 的最小可用开发者上手路径。默认推荐工作流是 `VSCode + CMake Tools`，脚本工作流用于自动化与回归验证。

## 2. 正式入口

- Designer C++ 入口：`designer/src/designer_entry.cpp`
- Designer QML root：`qrc:/designer/qml/app/HyDesignerApp.qml`
- Runtime C++ 入口：`runtime/src/main.cpp`
- Runtime QML root：`qrc:/runtime/qml/app/HyRuntimeApp.qml`

## 3. VSCode 本地构建（推荐）

前提：

- 已安装 VSCode
- 已安装 CMake Tools 扩展
- 已安装并可被 CMake Tools 识别的 Qt Kit（Qt 6.8.3 + MinGW 13.1.0）

在 VSCode 中按 `Ctrl+Shift+P`，依次执行：

1. `CMake: 配置`
2. `CMake: 生成`
3. `CMake: 安装`
4. `CMake: 清理`

约束：

- 构建目录固定使用顶层 `build/`
- 不使用 `build/xxx` 子目录作为正式验收路径

## 4. 脚本工作流（自动化与回归）

- 本地构建推荐入口：`tools/product/Invoke-V1Build.ps1`（旧称 `Invoke-LocalBuild.ps1`）
- 产品流水线入口：`tools/product/Invoke-ProductPipeline.ps1`
- 验证脚本入口：`tools/validation/`
- 模型执行规则：`docs/04-development/model-execution-rules.md`

说明：脚本工作流不替代最基础 IDE 工作流，而是用于批量验证、回归和交付链检查。

## 5. 样例工程

- 正式 V1 样例：`examples/projects/v1/huayan-v1-baseline.hy`
- 回归样例：`examples/projects/regression/mvp-configuration-loop.hy`

## 6. 相关文档

- `docs/04-development/cmake-build-and-install.md`
- `docs/04-development/vscode-cmake-workflow.md`
- `docs/archive/developer/v1-build-run-package-guide.md`
- `docs/archive/developer/secondary-development-guide-v1.md`
