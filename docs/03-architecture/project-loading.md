# Project Loading

This phase introduces a shared project file reader for both Designer and Runtime.

本阶段为 Designer 和 Runtime 引入了共享的工程文件读写入口。

## Scope

- `ProjectModel`, `PageModel`, and `WidgetInstanceModel` define the minimal in-memory schema.
- `ProjectFileReader` owns JSON file read and write operations.
- `ProjectDocumentController` now delegates persistence to `ProjectFileReader`.
- Runtime can optionally read a project file through `--project <file>`.

## 范围

- `ProjectModel`、`PageModel` 与 `WidgetInstanceModel` 定义最小内存模型。
- `ProjectFileReader` 负责 JSON 文件读写。
- `ProjectDocumentController` 现在把持久化工作委托给 `ProjectFileReader`。
- Runtime 现在可以通过 `--project <file>` 可选读取工程文件。

## Current Contract

- Designer remains responsible for editing and saving project documents.
- Runtime only reads the project document in this phase.
- Loading a project does not yet imply scene reconstruction or widget rendering.

## 当前约束

- Designer 仍然负责工程编辑与保存。
- Runtime 在本阶段仅具备只读加载能力。
- 读取工程文件并不等于已经完成场景重建或控件渲染。

## Implementation

- [`projectfilereader.h`](/f:/workspace/scada/huayan/shared/core/project/projectfilereader.h)
- [`projectfilereader.cpp`](/f:/workspace/scada/huayan/shared/core/project/projectfilereader.cpp)
- [`projectdocumentcontroller.cpp`](/f:/workspace/scada/huayan/designer/src/projectdocumentcontroller.cpp)
- [`main.cpp`](/f:/workspace/scada/huayan/runtime/src/main.cpp)
