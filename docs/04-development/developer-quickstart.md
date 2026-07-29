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

## 4. 统一构建入口（自动化与回归）

- **唯一公开构建入口：`build.cmd`（Windows）**。它是仓库根目录唯一对外公开入口，只负责定位 Python 并转发参数到 `tools/build/huayan_build.py`，不查找 Qt、不拼 CMake 参数、不部署 DLL。
- 在 Linux / macOS 上，直接调用 `build.cmd` 所封装的同一 Python 模块（二者等价，不存在第二个公开入口）：
  ```bash
  python3 tools/build/huayan_build.py <command> --recipe <name> [--verbose]
  ```
- 常用命令：
  - 开发流水线：`build.cmd dev --recipe dev`（Windows）/ `python3 tools/build/huayan_build.py dev --recipe dev`（Linux）
  - CI 流水线：`build.cmd ci --recipe ci-linux-gcc`（Linux）/ `build.cmd ci --recipe ci-windows-msvc`（Windows）/ `build.cmd ci --recipe ci-windows-mingw`（Windows MinGW）
  - 发布流水线：`build.cmd release --recipe release`
  - 静态校验：`build.cmd verify`
  - 环境体检：`build.cmd doctor`
- 验证脚本入口：`tools/validation/`（保留的 Python 校验脚本）
- 模型执行规则：`docs/04-development/model-execution-rules.md`

说明：旧版 `tools/product/*.ps1` 与 `build.bat`/`build.sh`/`clean.sh`/`setup_env.sh` 已退役，统一由 `build.cmd`（Windows）及其封装的 Python 模块（Linux/macOS）取代。脚本工作流用于批量验证、回归和交付链检查。

## 5. 样例工程

- 正式 V1 样例：`examples/projects/v1/huayan-v1-baseline.hy`
- 回归样例：`examples/projects/regression/mvp-configuration-loop.hy`

## 6. 相关文档

- `docs/04-development/cmake-build-and-install.md`
- `docs/04-development/vscode-cmake-workflow.md`
- `docs/archive/developer/v1-build-run-package-guide.md`
- `docs/archive/developer/secondary-development-guide-v1.md`
