# Epic: V1.1 事件流机制

> 状态：📋 待开始
> 目标版本：V1.1.0.0
> 负责人：待分配

---

## 概述

构建 Huayan 事件流机制，实现设备事件、报警事件、系统事件的统一处理和分发。

## 范围

### 包含
- 事件总线（EventBus）
- 事件订阅/发布机制
- 报警事件处理
- 系统事件处理
- 事件日志

### 不包含
- 数据流引擎（见 `epic-v1.1-dataflow.md`）
- 协议适配器（V1.2 规划）

## 任务分解

| 任务 | 分支 | 状态 |
|------|------|------|
| EventBus 接口定义 | `feature/v1.1-eventbus-interface` | 📋 待开始 |
| 事件订阅/发布实现 | `feature/v1.1-eventbus-impl` | 📋 待开始 |
| 报警事件集成 | `feature/v1.1-alarm-event` | 📋 待开始 |
| 事件日志 | `feature/v1.1-event-log` | 📋 待开始 |

## 依赖

- 数据流引擎（BindingEngine + ActionExecutor）
- CI 路径感知优化（PR #68）✅

## 验收标准

- [ ] EventBus 支持主题订阅/发布
- [ ] 报警事件可触发 UI 通知
- [ ] 系统事件可记录日志
- [ ] 事件处理性能满足工业实时要求
- [ ] CI 全流水线通过
