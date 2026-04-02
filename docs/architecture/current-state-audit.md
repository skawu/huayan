# Current State Audit

This document preserves the PR-01 repository audit as a historical snapshot and records which findings have since been resolved.

本文档保留 PR-01 的仓库审计快照，并补充说明其中哪些问题已经在后续重构中完成收口。

## Status

- Audit origin: PR-01
- Purpose today: historical baseline, not the authoritative description of the current repository state
- Current authoritative documents:
  - [`final-state-summary.md`](/f:/workspace/scada/huayan/docs/architecture/final-state-summary.md)
  - [`build-and-resource-layout.md`](/f:/workspace/scada/huayan/docs/architecture/build-and-resource-layout.md)
  - [`legacy-code-retirement.md`](/f:/workspace/scada/huayan/docs/architecture/legacy-code-retirement.md)

## 当前状态

- 审计来源：PR-01
- 当前用途：作为历史基线保留，不再作为仓库现状的权威描述
- 当前应优先查看的权威文档：
  - [`final-state-summary.md`](/f:/workspace/scada/huayan/docs/architecture/final-state-summary.md)
  - [`build-and-resource-layout.md`](/f:/workspace/scada/huayan/docs/architecture/build-and-resource-layout.md)
  - [`legacy-code-retirement.md`](/f:/workspace/scada/huayan/docs/architecture/legacy-code-retirement.md)

## PR-01 Findings And Resolution

### 1. Split build ownership

PR-01 finding:
- `shared` was not yet the real compiled core
- application targets still compiled shared implementation files directly

Resolved:
- `HuayanShared` is now the active compiled shared target
- Designer and Runtime link the shared target instead of compiling duplicate core sources
- legacy `TagManager` implementation has been removed from the repository

### 2. Competing UI entrypoints

PR-01 finding:
- Designer and Runtime had parallel entry files and mismatched resource paths
- the repository still carried multiple generations of QML entry shells

Resolved:
- active entrypoints were reduced to:
  - Designer: [`designer_entry.cpp`](/f:/workspace/scada/huayan/designer/src/designer_entry.cpp) + [`designer_shell.qml`](/f:/workspace/scada/huayan/src/designer_shell.qml)
  - Runtime: [`main.cpp`](/f:/workspace/scada/huayan/runtime/src/main.cpp) + [`runtime_shell.qml`](/f:/workspace/scada/huayan/runtime/runtime_shell.qml)
- obsolete Designer/Runtime entry files and `qml.qrc` were retired

### 3. Duplicate legacy subsystems

PR-01 finding:
- repository contained overlapping legacy subsystems under `src/`, `shared/models/*`, examples, tests, and manuals

Resolved:
- retired:
  - `src/core/`, `src/3d/`
  - `shared/models/editor/core/`
  - `shared/models/communication/`
  - `shared/models/datasource/`
  - `shared/models/hmi/`
  - legacy C++ examples and unit/integration tests
  - outdated manuals, API references, migration notes, packaging scripts, and single-binary launchers

### 4. Missing service boundary

PR-01 finding:
- there was no single authoritative service abstraction for tag access

Resolved:
- `ITagService` and `MockTagService` now define the active tag-access path
- active QML still receives the object under the stable `tagManager` context property, but ownership is service-based

### 5. Missing project/runtime model path

PR-01 finding:
- project persistence, widget metadata, runtime assembly, bindings, and actions were not yet organized around a shared model

Resolved:
- shared project models and schemas were added
- widget metadata/factory were introduced
- runtime page assembly, minimal bindings, and minimal actions now run through the shared project path

## What Still Matters From The Audit

The audit remains useful for two reasons:

- it explains why the repository needed aggressive retirement work
- it documents the architectural problems that the refactor sequence was designed to eliminate

The old point-by-point observations should therefore be interpreted as historical evidence, not as the current state of the tree.

## 这份审计今天仍然有价值的原因

这份文档仍有保留价值，主要因为：

- 它解释了为什么仓库必须进行大规模遗留内容退休
- 它记录了整轮重构最初要解决的架构问题来源

因此，原始审计结论应被理解为“历史问题证据”，而不是当前仓库现状。
