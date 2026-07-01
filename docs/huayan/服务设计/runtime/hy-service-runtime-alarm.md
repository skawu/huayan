# hy-service-runtime-alarm 服务设计说明书

> Status: review-draft  
> Service: `hy-service-runtime-alarm`  
> Category: `runtime`  
> Language: 标准 C++20  
> Last Updated: 2026-07-01

## 1. 文档目的

定义运行告警服务的定位、职责、边界、交互、数据、流程和待评审问题。

## 2. 文档目标

明确 `AlarmModel` 在运行期的告警触发、恢复、确认、抑制、联动和归档边界。

## 3. 适用范围

适用于告警实例装载、告警条件计算、告警状态维护、告警确认、抑制和告警事件发布。

## 4. 术语与缩略语

`AlarmModel`：告警模型；`AlarmInstance`：告警实例；`AlarmState`：告警状态；`AlarmAck`：告警确认；`AlarmSuppress`：告警抑制。

## 5. 相关文档

模型与资产/动作规则告警趋势模型规范、接口与契约/runtime/alarm、storage-history、governance-audit。

## 6. 服务基本信息

| 项目 | 内容 |
|---|---|
| 服务名称 | `hy-service-runtime-alarm` |
| 服务中文名 | 运行告警服务 |
| 服务类别 | `runtime` |
| 主要调用方 | `runtime-engine`、`runtime-state`、`hy-runtime` |
| 主要依赖服务 | `runtime-state`、`runtime-rule`、`runtime-action`、`storage-history`、`governance-audit` |
| 主要数据对象 | `AlarmInstance`、`AlarmState`、`AlarmEvent`、`AlarmAckRecord` |

## 7. 架构上下文

```text
runtime-state / runtime-rule
→ runtime-alarm
→ hy-runtime / storage-history / governance-audit
```

## 8. 服务定位与设计目标

本服务负责运行期告警状态管理，目标是告警可触发、可恢复、可确认、可抑制、可联动、可追溯。

## 9. 服务职责与边界

职责：告警装载、条件判断、状态流转、确认、抑制、事件发布、归档协同。  
边界：不定义告警模型字段；不长期存储历史；不直接执行动作；不修改工程模型。

## 10. 服务状态与生命周期

随运行实例装载告警；订阅状态或规则结果；运行实例停止时关闭告警实例并输出必要状态。

## 11. 服务交互设计

| 方法 | 请求 | 响应 | 说明 |
|---|---|---|---|
| `LoadAlarms` | `LoadAlarmsRequest` | `LoadAlarmsResult` | 装载告警。 |
| `GetAlarmState` | `GetAlarmStateRequest` | `AlarmState` | 查询告警状态。 |
| `AckAlarm` | `AckAlarmRequest` | `AlarmAckResult` | 确认告警。 |
| `SuppressAlarm` | `SuppressAlarmRequest` | `AlarmSuppressResult` | 抑制告警。 |

事件：`AlarmRaised`、`AlarmRecovered`、`AlarmAcknowledged`、`AlarmSuppressed`、`AlarmUnsuppressed`。

## 12. 数据设计

本服务拥有 `AlarmState`、`AlarmEvent`、`AlarmAckRecord`；读取状态、规则结果和告警模型；发布告警事件；不得修改工程模型和历史归档主数据。

## 13. 数据存储与迁移设计

当前告警状态可持久化以支持重启恢复；长期告警历史归 storage-history；审计归 audit。

## 14. 数据一致性与事务设计

告警状态流转必须按状态机；告警事件和历史归档最终一致；确认操作必须与当前告警状态版本关联。

## 15. 功能设计

告警触发、恢复、确认、抑制、联动触发、告警列表、状态查询和归档协同。

## 16. 核心流程设计

```text
StateUpdated / RuleTriggered
→ 计算告警条件
→ 更新 AlarmState
→ 发布 AlarmRaised / Recovered
→ 推送 hy-runtime
→ 写入历史和审计
```

## 17. 服务依赖设计

依赖 state/rule 输入，依赖 action 执行联动，依赖 history 归档，依赖 audit 记录确认和抑制。

## 18. 配置设计

`alarm.eval.concurrent`、`alarm.state.persist.enabled`、`alarm.archive.enabled`、`alarm.suppress.max_duration`。

## 19. 权限与安全设计

告警确认、抑制、解除抑制需权限；系统触发告警不需要用户权限但需诊断可追溯。

## 20. 审计设计

确认、抑制、解除抑制、人工关闭和联动动作必须审计。

## 21. 服务治理设计

高频告警需抑制策略和去抖策略；告警风暴需限流和聚合。

## 22. 弹性与故障隔离设计

历史归档失败不阻断当前告警状态；联动动作失败需生成诊断事件。

## 23. 可观测性设计

指标：当前告警数、触发数、恢复数、确认数、抑制数、归档失败数。

## 24. 健康检查与诊断设计

检查告警实例、状态订阅、历史服务、审计服务。诊断事件：`AlarmStormDetected`、`AlarmArchiveFailed`。

## 25. 部署与运行环境设计

进程名 `hy-service-runtime-alarm`，数据目录 `/userdata/huayan/runtime/alarm`。

## 26. 服务实例与多实例策略

默认按运行实例单主；多实例需按告警实例分片。

## 27. 异常处理与可靠性设计

告警模型非法、状态缺失、确认版本冲突、归档失败均明确处理。

## 28. 性能与容量要求

待评审，重点是告警数量、告警风暴和页面订阅压力。

## 29. 版本与兼容设计

AlarmModel、告警事件、确认记录和抑制策略需版本化。

## 30. 测试要求

覆盖触发、恢复、确认、抑制、归档失败、联动失败、告警风暴。

## 31. 运行手册

告警异常先查状态输入、告警条件、规则结果、归档和联动动作。

## 32. 设计约束

不得把告警历史长期保存在本服务；不得绕过权限确认；不得直接修改工程模型。

## 33. 待评审问题

告警去抖、告警风暴治理、确认语义和归档粒度需专项设计。

## 34. 修订记录

v0.1 / 2026-07-01 / 初始 review-draft。
