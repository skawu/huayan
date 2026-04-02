# Current State Audit

This audit is limited to repository inspection. No business logic was changed.

本次审计仅检查仓库现状，不修改业务逻辑。

## Scope

- Top-level repository layout
- Relationship between `designer`, `runtime`, `shared`, and legacy `src`
- CMake organization
- QML/resource entry paths
- Existing shared C++ capabilities
- Current mismatch and coupling risks

## 审计范围

- 顶层目录结构
- `designer`、`runtime`、`shared` 与遗留 `src` 的关系
- CMake 组织方式
- QML / 资源入口路径
- 当前 shared 内已有 C++ 能力
- 现有不一致与耦合风险

## Repository Snapshot

### Observed structure

- `designer/` and `runtime/` already exist as separate applications.
- `shared/` exists, but is still closer to a loose asset/component bucket than a real platform core.
- `src/` still contains a previous monolithic application stack, including `src/CMakeLists.txt`, `src/core/*`, `src/datasource/*`, and legacy QML entry files.
- `qml/` contains a separate QML tree and plugin hierarchy unrelated to the new `designer/runtime` split.
- `test_install/` is tracked and contains installed/generated artifacts, including generated QML plugin outputs.
- The working tree also contains untracked local build directories such as `build-designer-check/`, `build-designer-ninja/`, and `build-designer-staticcheck/`.

### 目录快照

- 已经存在分离的 `designer/` 与 `runtime/` 应用。
- `shared/` 已存在，但更像公共资源/组件堆放区，还不是平台 core。
- `src/` 仍保留旧的单体应用栈，包括 `src/CMakeLists.txt`、`src/core/*`、`src/datasource/*` 和旧入口 QML。
- `qml/` 还保留一套独立 QML 与插件体系，与新的 `designer/runtime` 分层并未统一。
- `test_install/` 已被提交，里面包含安装/生成产物和生成的 QML 插件文件。
- 当前工作区还存在未跟踪的本地构建目录，例如 `build-designer-check/`、`build-designer-ninja/`、`build-designer-staticcheck/`。

## Build Topology

### Current state

- Top-level [`CMakeLists.txt`](/f:/workspace/scada/huayan/CMakeLists.txt) adds only `shared`, `designer`, and `runtime`.
- `shared/CMakeLists.txt` defines `HuayanShared` as an `INTERFACE` library only. It does not own concrete source compilation.
- `designer/CMakeLists.txt` and `runtime/CMakeLists.txt` both compile `../shared/models/core/tagmanager.cpp` directly instead of linking a concrete shared library target.
- Legacy [`src/CMakeLists.txt`](/f:/workspace/scada/huayan/src/CMakeLists.txt) still defines `SCADASystem` and references a different application architecture, but it is not added from the top level.

### Interpretation

- The repository is in a split-brain state: a new dual-app topology is present, but the old monolith still exists beside it.
- The top-level CMake is already partly migrated, but the shared layer is not yet the single compiled core used by both applications.

### 当前构建状态

- 顶层 [`CMakeLists.txt`](/f:/workspace/scada/huayan/CMakeLists.txt) 目前只接入 `shared`、`designer`、`runtime`。
- `shared/CMakeLists.txt` 只是 `INTERFACE` 库，没有承载实际源文件编译。
- `designer/CMakeLists.txt` 和 `runtime/CMakeLists.txt` 都直接编译 `../shared/models/core/tagmanager.cpp`，而不是链接真正的共享核心库。
- 遗留的 [`src/CMakeLists.txt`](/f:/workspace/scada/huayan/src/CMakeLists.txt) 仍定义 `SCADASystem`，但已经不在顶层构建链上。

## QML And Resource Entry Paths

### Designer

- There are two C++ entry files: [`designer/src/main.cpp`](/f:/workspace/scada/huayan/designer/src/main.cpp) and [`designer/src/designer_entry.cpp`](/f:/workspace/scada/huayan/designer/src/designer_entry.cpp).
- Active CMake currently builds `designer_entry.cpp`, not `main.cpp`.
- `designer/src/main.cpp` loads `qrc:/src/designer_main.qml`.
- `designer/src/designer_entry.cpp` loads `qrc:/src/designer_shell.qml`.
- [`resources.qrc`](/f:/workspace/scada/huayan/resources.qrc) contains both `src/designer_main.qml` and `src/designer_shell.qml`, which confirms two competing designer entry UIs.

### Runtime

- [`runtime/src/main.cpp`](/f:/workspace/scada/huayan/runtime/src/main.cpp) loads `qrc:/runtime_shell.qml`.
- [`runtime/CMakeLists.txt`](/f:/workspace/scada/huayan/runtime/CMakeLists.txt) includes `runtime_shell.qml` as a source file directly, while [`resources.qrc`](/f:/workspace/scada/huayan/resources.qrc) registers it as `runtime/runtime_shell.qml`.
- This is an explicit path mismatch: source location is `runtime/runtime_shell.qml`, but runtime loads `qrc:/runtime_shell.qml`.
- `runtime/main.qml` still exists as another runtime UI implementation and imports `../shared/components`.

### Legacy and parallel QML trees

- Legacy `src/` still contains `src/runtime_main.qml` and `src/designer_main.qml`.
- Top-level [`qml.qrc`](/f:/workspace/scada/huayan/qml.qrc) registers `qml/main.qml` and `qml/3d/Huayan3DView.qml`, which belong to the older monolithic application path.
- `qml/` and `shared/components/` both contain UI assets that overlap conceptually with Designer and Runtime responsibilities.

### 结论

- QML entry ownership is not singular.
- Resource registration and runtime load paths are not consistently defined.
- The codebase is currently relying on multiple parallel UI generations.

## Shared C++ Capabilities

### In `shared/`

- `shared/models/core/tagmanager.*`: a lightweight mock-like tag service with timer-driven simulated values.
- `shared/models/datasource/*`: simulated, Modbus, MQTT, and OPC UA datasource abstractions.
- `shared/models/communication/hymodbustcpdriver.*`: communication driver implementation.
- `shared/models/editor/core/editorcore.*`: editor-oriented core logic.
- `shared/models/hmi/*`: HMI/touch/layout helper code.

### In legacy `src/`

- `src/core/tagmanager.*`: a different, much larger `HYTagManager` implementation with persistence, history storage, offline synchronization, and QML/object binding.
- `src/core/configmanager.*`, `dataprocessor.*`, `extensionmanager.*`, `timeseriesdatabase.*`.
- `src/datasource/*` and `src/communication/*` provide another source of overlapping platform logic.

### Assessment

- Core capabilities are duplicated across `shared/` and `src/`.
- `shared/` already contains the direction for reusable services, but `src/` still holds a richer legacy implementation.
- There is no single authoritative core service layer yet.

## Identified Problems

### 1. Resource path inconsistency

- Runtime loads `qrc:/runtime_shell.qml`, but the qrc path registered by `resources.qrc` is `qrc:/runtime/runtime_shell.qml`.
- Designer keeps both `designer_main.qml` and `designer_shell.qml` as possible entry points.
- The repository simultaneously uses raw QML files, `resources.qrc`, and legacy `qml.qrc`.

### 2. Include path inconsistency

- Both Designer and Runtime include shared headers via relative paths such as `../shared/...` or `../../shared/...`.
- CMake relies on `include_directories(...)` instead of target-scoped ownership for real compiled shared code.
- This makes the current structure fragile during file moves and future modularization.

### 3. Designer/Runtime responsibility coupling

- `shared/components/` mixes reusable widgets with demo-oriented QML scenes.
- Runtime still depends on demo-style QML and shared visual components instead of project-driven page loading.
- Designer currently stores project JSON through `ProjectDocumentController`, but the editable scene state still lives primarily inside QML structures rather than a shared C++ project model.

### 4. Placeholder and demo logic

- `runtime/main.qml` and `runtime/runtime_shell.qml` are hard-coded demo dashboards.
- `src/runtime_main.qml` still uses hard-coded `projectConfig`.
- `shared/components/*` and several QML helpers still use `Math.random()` for demo data.
- `shared/models/core/TagManager` auto-registers a fixed set of tags and simulates values on a timer.
- `qml/modules/core/AppLogic.qml` contains explicit "not implemented" behavior for page renaming.

### 5. Duplicate or conflicting implementations

- Two TagManager families exist: `TagManager` in `shared` and `HYTagManager` in legacy `src`.
- Two designer entry paths exist.
- Two runtime UI generations exist.
- Two QML ecosystems exist: `src/*` resource-driven files and top-level `qml/*` plugin-driven files.

### 6. Documentation drift

- `README.md` and `README_CN.md` describe the project as if drag-and-drop editor, standardized build, runtime loading, and protocol stack are already cohesive.
- `docs/roadmap.md` marks foundational architecture work as completed, but the repository still shows transitional duplication and unresolved path issues.
- `docs/developer_guide.md` still describes a structure with `src/` as the main application root, which no longer matches top-level CMake ownership.
- `README_CN.md` currently contains two different README bodies merged together and inconsistent license claims.

### 7. Repository hygiene issues

- Tracked `test_install/` contains generated and installed outputs that should not be treated as source of truth.
- Local build directories are present in the working tree.
- The current `.gitignore` is broad but does not cover the specific local build directory naming pattern already present in this repo.

## Why No Code Change In PR-01

- PR-01 is scoped to audit only.
- The repository already has user-side uncommitted changes in tracked files such as `designer/CMakeLists.txt`, `runtime/CMakeLists.txt`, `runtime/src/main.cpp`, and `resources.qrc`.
- Any structural code change before the audit would mix analysis with active migration and make the next PR harder to review.

## Recommended Refactor Order

1. Normalize build ownership and resource paths.
   Align top-level CMake, resource registration, QML load paths, and shared target linkage first.
2. Establish `shared/core/services`.
   Introduce service interfaces and wrap the current mock tag behavior behind `ITagService`.
3. Introduce minimal project schema and shared project models.
   Add `ProjectModel`, `PageModel`, and `WidgetInstanceModel` before expanding editor behavior.
4. Build widget metadata and factory infrastructure.
   Replace hard-coded library and runtime widget selection with registry-based creation.
5. Move the property panel to metadata-driven behavior.
6. Introduce scene editing models and command system.
7. Add binding engine.
8. Add action engine.
9. Switch runtime startup from handwritten demo QML to project loading.

## 推荐重构顺序

1. 先统一构建归属与资源路径。
   先解决顶层 CMake、资源注册、QML 加载路径、shared 链接方式。
2. 再建立 `shared/core/services`。
   先把当前 mock tag 行为收口到 `ITagService` 接口之后。
3. 再引入最小工程模型与 schema。
   先落 `ProjectModel`、`PageModel`、`WidgetInstanceModel`。
4. 再建立组件元数据与工厂。
   替换硬编码组件库与运行时组件选择。
5. 再把属性面板迁移为 metadata 驱动。
6. 再引入场景编辑模型与命令系统。
7. 再做 Binding Engine。
8. 再做 Action Engine。
9. 最后把 Runtime 默认入口切换为工程加载。

## Suggested PR-02 Focus

- Remove ambiguity between active and legacy entry points.
- Make one resource organization strategy authoritative.
- Ensure runtime and designer load paths match their actual registered resource paths.
- Convert shared code from direct source duplication toward a real linked shared target.

## 建议的 PR-02 聚焦点

- 消除有效入口与遗留入口并存的歧义。
- 统一资源组织策略。
- 让 Runtime 与 Designer 的加载路径和真实注册路径完全一致。
- 把共享代码从“各自直接编译”收口到真正的共享目标。

