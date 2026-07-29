# Build And Resource Layout

> ⚠️ 兼容性说明 / Compat note: 本文为 `docs/04-development/` 遗留布局说明快照，非 canonical 事实源。构建入口以 `build.cmd`（Linux/macOS 等价入口 `python3 tools/build/huayan_build.py`）为准；正式事实源见 `docs/zh-CN/05-软件设计/构建系统设计.md`。

This document records the active build and resource layout after PR-02 cleanup.

本文档记录 PR-02 清理后的有效构建与资源布局。

## Goals

- One top-level CMake entry point drives the active applications.
- `shared` is linked as a real target instead of being compiled ad hoc in each app.
- Active QML entry files have one authoritative resource registration path.
- Designer and Runtime use load paths that match the registered resource paths.

## 目标

- 由顶层 CMake 统一驱动当前有效应用。
- `shared` 作为真实 target 被链接，不再由各应用各自直接编译共享源码。
- 当前有效 QML 入口只有一套权威资源注册路径。
- Designer 和 Runtime 的加载路径必须与资源注册路径一致。

## Active Build Graph

- Top-level [`CMakeLists.txt`](/f:/workspace/scada/huayan/CMakeLists.txt) is the active entry point.
- [`shared/CMakeLists.txt`](/f:/workspace/scada/huayan/shared/CMakeLists.txt) defines `HuayanShared` as a compiled static library target.
- [`designer/CMakeLists.txt`](/f:/workspace/scada/huayan/designer/CMakeLists.txt) builds `SCADADesigner` and links `HuayanShared`.
- [`runtime/CMakeLists.txt`](/f:/workspace/scada/huayan/runtime/CMakeLists.txt) builds `SCADARuntime` and links `HuayanShared`.
- The unified build entry (`build.cmd` on Windows; `python3 tools/build/huayan_build.py` on Linux/macOS) configures and builds from the repository root instead of configuring `shared`, `designer`, and `runtime` separately. The legacy `build.sh` helper is retired.

## 当前有效构建图

- 顶层 [`CMakeLists.txt`](/f:/workspace/scada/huayan/CMakeLists.txt) 是当前有效入口。
- [`shared/CMakeLists.txt`](/f:/workspace/scada/huayan/shared/CMakeLists.txt) 定义编译后的 `HuayanShared` 静态库 target。
- [`designer/CMakeLists.txt`](/f:/workspace/scada/huayan/designer/CMakeLists.txt) 构建 `SCADADesigner` 并链接 `HuayanShared`。
- [`runtime/CMakeLists.txt`](/f:/workspace/scada/huayan/runtime/CMakeLists.txt) 构建 `SCADARuntime` 并链接 `HuayanShared`。
- 统一构建入口（Windows 为 `build.cmd`；Linux/macOS 为 `python3 tools/build/huayan_build.py`）从仓库根目录统一配置和构建。旧 `build.sh` 辅助脚本已退役。

## Resource Strategy

The active Designer and Runtime applications use one shared qrc file:

- [`resources.qrc`](/f:/workspace/scada/huayan/resources.qrc)

Active entries registered there:

- `qrc:/src/DesignerShell.qml`
- `qrc:/runtime/RuntimeShell.qml`

Supporting registered resources kept for those entries:

- `designer/InfoDialog.qml`
- `shared/resources/icons/huayan_app_logo.svg`
- shared component QML files still referenced by active UI

The following files are treated as legacy, not active entry points for the current build:

- `src/designer_main.qml`
- `src/runtime_main.qml`
- `designer/main.qml`
- `runtime/main.qml`
- `qml.qrc` and the top-level `qml/` tree

## 资源策略

当前有效的 Designer 和 Runtime 应用共用一个 qrc 文件：

- [`resources.qrc`](/f:/workspace/scada/huayan/resources.qrc)

其中保留的有效入口为：

- `qrc:/src/DesignerShell.qml`
- `qrc:/runtime/RuntimeShell.qml`

为当前入口继续保留的配套资源包括：

- `designer/InfoDialog.qml`
- `shared/resources/icons/huayan_app_logo.svg`
- 当前 UI 仍在使用的 shared 组件 QML

以下文件视为遗留内容，不再作为当前构建的有效入口：

- `src/designer_main.qml`
- `src/runtime_main.qml`
- `designer/main.qml`
- `runtime/main.qml`
- `qml.qrc` and the top-level `qml/` tree

## Include Policy

- Application code includes shared headers through the exported include directories of `HuayanShared`.
- Relative includes such as `../../shared/...` and `../shared/...` were removed from active application entry files.

## Include 策略

- 应用代码通过 `HuayanShared` 导出的 include 目录访问 shared 头文件。
- 当前活跃入口文件中的 `../../shared/...` 和 `../shared/...` 相对 include 已移除。

## Path Fixes In This PR

1. Runtime resource loading now points to `qrc:/runtime/RuntimeShell.qml`, which matches the qrc registration path.
2. Designer and Runtime both link the same compiled shared target.
3. Root-level CMake no longer relies on a global include path for `shared`.
4. The unified entry no longer configures subprojects independently.
5. The resource file no longer registers multiple competing Designer and Runtime entry QML files.

## 本次修复的路径问题

1. Runtime 资源加载路径改为 `qrc:/runtime/RuntimeShell.qml`，与 qrc 注册路径一致。
2. Designer 和 Runtime 均链接同一个编译后的 shared target。
3. 顶层 CMake 不再依赖 `shared` 的全局 include 路径。
4. 统一入口不再分别对各子目录独立配置 CMake。
5. `resources.qrc` 不再继续注册多套互相竞争的 Designer / Runtime 入口 QML。

## Historical Note

This document captures the PR-02 build/resource cleanup step.

Items that were still marked as follow-up work in PR-02 have since been further reduced by later cleanup:

- retired legacy entry files
- retired `qml.qrc`
- retired large parts of the old monolith and disconnected shared subsystems
- removed the legacy `TagManager` implementation from the active build and then from the repository

The active build/resource view described above remains valid, but references to "later PRs" should be read as already completed cleanup work.

## 历史说明

本文档记录 PR-02 对构建与资源路径的第一次收口。

当时仍标记为后续 PR 再处理的内容，在后续清理中已经进一步收口，包括：

- 退役旧入口文件
- 退役 `qml.qrc`
- 退役旧单体与脱链 shared 子系统的大部分内容
- 先从活动构建链中摘除、再从仓库中删除旧 `TagManager` 实现

因此，上文关于活动构建和资源路径的描述仍然有效，但文中提到的后续 PR 应理解为已经完成的历史整改。
