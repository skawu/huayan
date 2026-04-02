# Final State Summary

This document records the active architecture after the PR-01 to PR-10 refactor sequence.

本文档记录 PR-01 到 PR-10 重构序列完成后的活动架构状态。

## Active Build Path

- Top-level `CMakeLists.txt` is the only active build entry
- `shared/` provides the shared static library
- `designer/` builds the active Designer executable
- `runtime/` builds the active Runtime executable
- Active tooling helpers are `build.sh`, `build.bat`, `scada_launcher.sh`, and `setup_env.sh`

## 活动构建链

- 顶层 `CMakeLists.txt` 是唯一活动构建入口
- `shared/` 提供共享静态库
- `designer/` 构建当前活动 Designer 可执行程序
- `runtime/` 构建当前活动 Runtime 可执行程序
- 当前保留的工具脚本为 `build.sh`、`build.bat`、`scada_launcher.sh`、`setup_env.sh`

## Active UI Entry Points

- Designer entry C++: [`designer_entry.cpp`](/f:/workspace/scada/huayan/designer/src/designer_entry.cpp)
- Designer QML shell: [`designer_shell.qml`](/f:/workspace/scada/huayan/src/designer_shell.qml)
- Runtime entry C++: [`main.cpp`](/f:/workspace/scada/huayan/runtime/src/main.cpp)
- Runtime QML shell: [`runtime_shell.qml`](/f:/workspace/scada/huayan/runtime/runtime_shell.qml)
- Runtime page assembly: [`RuntimeProjectScene.qml`](/f:/workspace/scada/huayan/runtime/RuntimeProjectScene.qml)

## 活动界面入口

- Designer C++ 入口：[`designer_entry.cpp`](/f:/workspace/scada/huayan/designer/src/designer_entry.cpp)
- Designer QML 壳层：[`designer_shell.qml`](/f:/workspace/scada/huayan/src/designer_shell.qml)
- Runtime C++ 入口：[`main.cpp`](/f:/workspace/scada/huayan/runtime/src/main.cpp)
- Runtime QML 壳层：[`runtime_shell.qml`](/f:/workspace/scada/huayan/runtime/runtime_shell.qml)
- Runtime 页面装配层：[`RuntimeProjectScene.qml`](/f:/workspace/scada/huayan/runtime/RuntimeProjectScene.qml)

## Active Data Path

- Project files use the shared `ProjectModel`
- Designer saves and loads through `ProjectDocumentController`
- Shared JSON persistence is owned by `ProjectFileReader`
- Runtime reads project files and assembles widgets from `pages[].items[]`
- Runtime supports minimal bindings and actions
- Active tag access is provided through `ITagService` / `MockTagService`

## 活动数据链路

- 工程文件使用共享 `ProjectModel`
- Designer 通过 `ProjectDocumentController` 保存和读取工程
- 共享 JSON 持久化由 `ProjectFileReader` 负责
- Runtime 从 `pages[].items[]` 读取并装配控件
- Runtime 已支持最小 binding 与 action
- 当前活动点位访问通过 `ITagService` / `MockTagService` 提供

## Retired Artifacts

The following files were retired from the repository because they were no longer part of the active architecture:

- `designer/src/main.cpp`
- `designer/main.qml`
- `runtime/main.qml`
- `qml.qrc`
- `src/CMakeLists.txt`
- `src/designer_main.qml`
- `src/runtime_main.qml`
- `test_install/`
- `src/core/`
- `src/3d/`
- `shared/models/editor/core/`
- `shared/models/core/tagmanager.cpp`
- `shared/models/core/tagmanager.h`
- `shared/models/communication/`
- `shared/models/datasource/`
- `shared/models/hmi/`
- `examples/second_development_scaffold/`
- `examples/steel_plant_monitoring/`
- `tests/unit/`
- `tests/integration/`
- `acceptance_test.sh`
- `refactor.sh`
- `MIGRATION_GUIDE.md`
- `Dockerfile`
- `docker-compose.yml`
- `package.json`
- `run.sh`
- `scripts/package_with_deps.sh`
- `scripts/run.sh.in`
- `scripts/run.bat.in`
- `docs/developer_guide.md`
- `docs/api/api_reference.md`
- `SCADA_使用指南.md`
- `用户使用手册.md`
- `二次开发手册.md`
- `华颜软件设计文档.md`

## 已退休内容

以下文件或目录已从仓库中退休，因为它们已不再属于当前活动架构：

- `designer/src/main.cpp`
- `designer/main.qml`
- `runtime/main.qml`
- `qml.qrc`
- `src/CMakeLists.txt`
- `src/designer_main.qml`
- `src/runtime_main.qml`
- `test_install/`
- `src/core/`
- `src/3d/`
- `shared/models/editor/core/`
- `shared/models/core/tagmanager.cpp`
- `shared/models/core/tagmanager.h`
- `shared/models/communication/`
- `shared/models/datasource/`
- `shared/models/hmi/`
- `examples/second_development_scaffold/`
- `examples/steel_plant_monitoring/`
- `tests/unit/`
- `tests/integration/`
- `acceptance_test.sh`
- `refactor.sh`
- `MIGRATION_GUIDE.md`
- `Dockerfile`
- `docker-compose.yml`
- `package.json`
- `run.sh`
- `scripts/package_with_deps.sh`
- `scripts/run.sh.in`
- `scripts/run.bat.in`
- `docs/developer_guide.md`
- `docs/api/api_reference.md`
- `SCADA_使用指南.md`
- `用户使用手册.md`
- `二次开发手册.md`
- `华颜软件设计文档.md`
