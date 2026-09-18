# Event contract

Purpose: define event contract and boundary.

Boundary: **schema 层契约归本目录**；**C++ 侧事件模型归 `huayan::domain::runtime`**
（`src/domain/include/huayan/domain/runtime/RuntimeModels.h`）；Qt/UI 面模型归
`huayan::runtime::alarm`（`src/common/core/services/ialarmservice.h`）。

> 历史与现状（`#2836`）：本目录曾有一份 C++ 镜像
> `src/domain/include/huayan/domain/alarm/AlarmEvent.h`（4 字段 stub）。该头文件
> **零消费者**（无任何 `#include`、无调用），已按裁定 D47 **退役删除**；
> 告警模型统一（`domain::runtime` 核心模型 ↔ `runtime::alarm` Qt 面模型，
> 含缺失的适配层与端口打通）由 `#2836` 跟踪。

Files:

- `alarm.schema.json`: minimal event contract（**live 契约**：由
  `services/hy-service-runtime-engine/src/schema_wiring.cpp` 注册并消费）。
- `examples/`: 契约示例。

Flow:

```text
schemas/alarm/alarm.schema.json        （契约；经 hy-service-runtime-engine 的 schema wiring 注册）
        │
        └─► C++ 侧模型（现状分两层，统一见 #2836）
              • huayan::domain::runtime::AlarmEvent   —— 核心模型（std::string + int64）
              • huayan::runtime::alarm::AlarmEvent    —— Qt/UI 面模型（QString/QDateTime）
```
