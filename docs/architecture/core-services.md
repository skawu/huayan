# Core Services

This document records the first service-oriented extraction step from `shared`.

本文档记录 `shared` 向核心服务层演进的第一步。

## Goal

- Introduce service abstractions before deeper model refactoring.
- Keep current demo behavior running on mock data.
- Move Designer and Runtime to consume tag data through `ITagService`.

## 目标

- 在更深层模型重构之前，先建立服务抽象。
- 保持当前 demo 继续基于 mock 数据运行。
- 让 Designer 和 Runtime 通过 `ITagService` 使用点位数据。

## Added Service Skeleton

New service namespace under `shared/core/services/`:

- [`itagservice.h`](/f:/workspace/scada/huayan/shared/core/services/itagservice.h)
- [`itagservice.cpp`](/f:/workspace/scada/huayan/shared/core/services/itagservice.cpp)
- [`mocktagservice.h`](/f:/workspace/scada/huayan/shared/core/services/mocktagservice.h)
- [`mocktagservice.cpp`](/f:/workspace/scada/huayan/shared/core/services/mocktagservice.cpp)
- [`ialarmservice.h`](/f:/workspace/scada/huayan/shared/core/services/ialarmservice.h)
- [`ihistoryservice.h`](/f:/workspace/scada/huayan/shared/core/services/ihistoryservice.h)
- [`iauthservice.h`](/f:/workspace/scada/huayan/shared/core/services/iauthservice.h)

## 新增服务骨架

在 `shared/core/services/` 下新增了服务层骨架：

- [`itagservice.h`](/f:/workspace/scada/huayan/shared/core/services/itagservice.h)
- [`itagservice.cpp`](/f:/workspace/scada/huayan/shared/core/services/itagservice.cpp)
- [`mocktagservice.h`](/f:/workspace/scada/huayan/shared/core/services/mocktagservice.h)
- [`mocktagservice.cpp`](/f:/workspace/scada/huayan/shared/core/services/mocktagservice.cpp)
- [`ialarmservice.h`](/f:/workspace/scada/huayan/shared/core/services/ialarmservice.h)
- [`ihistoryservice.h`](/f:/workspace/scada/huayan/shared/core/services/ihistoryservice.h)
- [`iauthservice.h`](/f:/workspace/scada/huayan/shared/core/services/iauthservice.h)

## Service Roles

- `ITagService`
  Defines the tag interface exposed to applications and QML.
- `MockTagService`
  Keeps the existing timer-driven mock behavior and remains the default implementation in this phase.
- `IAlarmService`, `IHistoryService`, `IAuthService`
  Stub interfaces only. They reserve the service boundaries without introducing real implementations yet.

## 服务职责

- `ITagService`
  定义面向应用和 QML 的点位服务接口。
- `MockTagService`
  承接当前基于定时器的 mock 数据行为，作为本阶段默认实现。
- `IAlarmService`、`IHistoryService`、`IAuthService`
  当前仅提供接口占位，不接入真实实现。

## Active Wiring

- Designer entry now creates `MockTagService`, stores it behind `ITagService*`, and still exposes it to QML under the existing `tagManager` name.
- Runtime entry does the same and registers `MockTagService` as a QML type.
- This keeps the current QML surface stable while moving C++ ownership to the service abstraction.

## 当前接线方式

- Designer 入口现在创建 `MockTagService`，在 C++ 侧通过 `ITagService*` 使用，同时继续以 `tagManager` 名称暴露给 QML。
- Runtime 入口也采用同样方式，并注册 `MockTagService` 供 QML 使用。
- 这样可以在不改变现有 QML 表面的前提下，把 C++ 侧所有权迁移到服务抽象。

## Compatibility Note

- Legacy [`shared/models/core/tagmanager.h`](/f:/workspace/scada/huayan/shared/models/core/tagmanager.h) and [`shared/models/core/tagmanager.cpp`](/f:/workspace/scada/huayan/shared/models/core/tagmanager.cpp) are still present.
- The active Designer and Runtime entry points no longer depend on them directly, and `HuayanShared` no longer links them into the active build.

## 兼容说明

- 遗留的 [`shared/models/core/tagmanager.h`](/f:/workspace/scada/huayan/shared/models/core/tagmanager.h) 和 [`shared/models/core/tagmanager.cpp`](/f:/workspace/scada/huayan/shared/models/core/tagmanager.cpp) 仍然保留。
- 当前活跃的 Designer / Runtime 入口已不再直接依赖它们，而且 `HuayanShared` 也不再把它们链接进活动构建链。

## What This PR Does Not Do

- No real alarm, history, or auth implementation.
- No protocol integration changes.
- No runtime project loading.
- No binding or action engine work.

## 本 PR 未做内容

- 没有接入真实 alarm、history、auth 服务。
- 没有改动协议接入层。
- 没有引入 runtime 工程加载。
- 没有涉及 binding 或 action engine。
