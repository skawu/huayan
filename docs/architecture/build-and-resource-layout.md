# Build And Resource Layout

This document records the active build and resource layout after PR-02 cleanup.

本文档记录 PR-02 清理后的有效构建与资源布局。

## Goals

- One top-level CMake entry point drives the active applications.
- `shared` is linked as a real target instead of being compiled ad hoc in each app.
- Active QML entry files have one authoritative resource registration path.
- Designer and Runtime use load paths that match the registered resource paths.

## 目标

- 由顶层 CMake 统一驱动当前有效应用。
- `shared` 作为真实目标被链接，不再由各应用各自直接编译共享源码。
- 当前有效 QML 入口只有一套权威资源注册路径。
- Designer 和 Runtime 的加载路径必须与资源注册路径一致。

## Active Build Graph

- Top-level [`CMakeLists.txt`](/f:/workspace/scada/huayan/CMakeLists.txt) is the active entry point.
- [`shared/CMakeLists.txt`](/f:/workspace/scada/huayan/shared/CMakeLists.txt) now defines `HuayanShared` as a compiled static library target.
- [`designer/CMakeLists.txt`](/f:/workspace/scada/huayan/designer/CMakeLists.txt) builds `SCADADesigner` and links `HuayanShared`.
- [`runtime/CMakeLists.txt`](/f:/workspace/scada/huayan/runtime/CMakeLists.txt) builds `SCADARuntime` and links `HuayanShared`.
- [`build.sh`](/f:/workspace/scada/huayan/build.sh) is retained as a helper script, but it now configures and builds from the repository root instead of configuring `shared`, `designer`, and `runtime` separately.

## 当前有效构建图

- 顶层 [`CMakeLists.txt`](/f:/workspace/scada/huayan/CMakeLists.txt) 是当前有效入口。
- [`shared/CMakeLists.txt`](/f:/workspace/scada/huayan/shared/CMakeLists.txt) 现在定义了真正编译的 `HuayanShared` 静态库目标。
- [`designer/CMakeLists.txt`](/f:/workspace/scada/huayan/designer/CMakeLists.txt) 构建 `SCADADesigner` 并链接 `HuayanShared`。
- [`runtime/CMakeLists.txt`](/f:/workspace/scada/huayan/runtime/CMakeLists.txt) 构建 `SCADARuntime` 并链接 `HuayanShared`。
- [`build.sh`](/f:/workspace/scada/huayan/build.sh) 仍保留为辅助脚本，但已改为从仓库根目录统一配置和构建，而不是分别进入 `shared`、`designer`、`runtime` 单独执行 CMake。

## Resource Strategy

The active Designer and Runtime applications use one shared qrc file:

- [`resources.qrc`](/f:/workspace/scada/huayan/resources.qrc)

Active entries registered there:

- `qrc:/src/designer_shell.qml`
- `qrc:/runtime/runtime_shell.qml`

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

当前有效的 Designer 与 Runtime 应用共用一份 qrc：

- [`resources.qrc`](/f:/workspace/scada/huayan/resources.qrc)

其中保留的有效入口为：

- `qrc:/src/designer_shell.qml`
- `qrc:/runtime/runtime_shell.qml`

为当前入口继续保留的配套资源包括：

- `designer/InfoDialog.qml`
- `shared/resources/icons/huayan_app_logo.svg`
- 当前 UI 仍在使用的 shared 组件 QML

以下文件视为遗留内容，不再作为当前构建的有效入口：

- `src/designer_main.qml`
- `src/runtime_main.qml`
- `designer/main.qml`
- `runtime/main.qml`
- `qml.qrc` 以及顶层 `qml/` 树

## Include Policy

- Application code includes shared headers through the exported include directories of `HuayanShared`.
- Relative includes such as `../../shared/...` and `../shared/...` were removed from active application entry files.

## include 策略

- 应用代码通过 `HuayanShared` 导出的 include 目录访问 shared 头文件。
- 当前活跃入口文件中原先的 `../../shared/...` 和 `../shared/...` 相对 include 已移除。

## Path Fixes In This PR

1. Runtime resource loading now points to `qrc:/runtime/runtime_shell.qml`, which matches the qrc registration path.
2. Designer and Runtime both link the same compiled shared target.
3. Root-level CMake no longer relies on a global include path for `shared`.
4. `build.sh` no longer configures subprojects independently.
5. The resource file no longer registers multiple competing Designer and Runtime entry QML files.

## 本次修复的路径问题

1. Runtime 的资源加载路径改为 `qrc:/runtime/runtime_shell.qml`，与 qrc 注册路径一致。
2. Designer 和 Runtime 均链接同一个编译后的 shared 目标。
3. 顶层 CMake 不再依赖 `shared` 的全局 include 路径。
4. `build.sh` 不再分别对各子目录独立配置 CMake。
5. `resources.qrc` 不再继续注册多套互相竞争的 Designer / Runtime 入口 QML。

## Remaining Gaps

- Legacy `src/` and top-level `qml/` content still exists and should be treated as migration leftovers until later PRs retire or absorb them.
- `resources.qrc` is authoritative only for the currently active Designer and Runtime apps; the older monolithic assets are still present in the repo.
- This PR does not introduce project models, widget metadata, property system, or runtime project loading.

## 剩余缺口

- 遗留的 `src/` 和顶层 `qml/` 内容仍存在，后续 PR 需要继续判断保留、迁移或退休。
- `resources.qrc` 现在只对当前有效的 Designer / Runtime 应用具有权威性，旧单体资产仍留在仓库中。
- 本 PR 没有引入工程模型、组件元数据、属性系统或 runtime 工程加载。

