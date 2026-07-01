# 运行域服务设计说明书

> 文档编码：HY-SD-RT-001  
> 文档名称：运行域服务设计说明书  
> 版本号：V1.0  
> 修订内容：初次编写  
> 状态：正式发布  
> 适用范围：Huayan runtime 域后台微服务  
> 更新日期：2026-07-01

## 1. 文档目的

本文档定义 Huayan 运行域后台微服务的职责边界、交互接口、数据对象、事件、部署和测试要求。

## 2. 架构原则

运行域只解释和执行已发布的 RuntimePackage，不修改工程事实源，不管理工程资产主数据，不直接存储长期历史，不承担外部协议连接主责。

## 3. 服务清单

| 服务编码 | 服务名称 | 中文名 |
|---|---|---|
| HY-SD-RT-ENGINE-005 | `hy-service-runtime-engine` | 运行引擎服务 |
| HY-SD-RT-STATE-006 | `hy-service-runtime-state` | 运行状态服务 |
| HY-SD-RT-RULE-007 | `hy-service-runtime-rule` | 运行规则服务 |
| HY-SD-RT-ACTION-008 | `hy-service-runtime-action` | 运行动作服务 |
| HY-SD-RT-ALARM-009 | `hy-service-runtime-alarm` | 运行告警服务 |
| HY-SD-RT-TREND-010 | `hy-service-runtime-trend` | 运行趋势服务 |
| HY-SD-RT-BINDING-011 | `hy-service-runtime-binding` | 运行绑定服务 |

## 4. HY-SD-RT-ENGINE-005 运行引擎服务

### 4.1 服务定位

`hy-service-runtime-engine` 负责 RuntimePackage 装载、RuntimeInstance 创建、运行生命周期管理和运行服务协同。本服务不保存工程事实源，不连接外部协议，不直接执行动作细节。

### 4.2 接口与数据

| 方法 | 请求数据 | 响应数据 | 权限点 | 审计 |
|---|---|---|---|---|
| `LoadRuntimePackage` | `LoadRuntimePackageRequest` | `RuntimePackageLoadResult` | `runtime:load` | 是 |
| `StartRuntimeInstance` | `StartRuntimeInstanceRequest` | `RuntimeInstanceState` | `runtime:start` | 是 |
| `StopRuntimeInstance` | `StopRuntimeInstanceRequest` | `RuntimeInstanceState` | `runtime:stop` | 是 |
| `GetRuntimeInstance` | `GetRuntimeInstanceRequest` | `RuntimeInstance` | `runtime:read` | 否 |
| `ReloadRuntimePackage` | `ReloadRuntimePackageRequest` | `RuntimePackageLoadResult` | `runtime:reload` | 是 |

| 数据对象 | 字段 |
|---|---|
| `RuntimeInstance` | `instanceId`、`packageId`、`state`、`startedAt`、`stoppedAt`、`dependencyHealth` |
| `RuntimeContext` | `instanceId`、`modelIndex`、`serviceBindings`、`runtimeOptions` |
| `RuntimePackageLoadResult` | `packageId`、`compatible`、`loadedAt`、`errors` |

事件：`RuntimePackageLoaded`、`RuntimeInstanceStarted`、`RuntimeInstanceStopped`、`RuntimeInstanceFailed`。

## 5. HY-SD-RT-STATE-006 运行状态服务

### 5.1 服务定位

`hy-service-runtime-state` 负责运行实时状态、质量码、时间戳、状态失效和状态事件。本服务不定义 TagModel，不直接接入协议，不长期归档历史。

### 5.2 接口与数据

| 方法 | 请求数据 | 响应数据 | 权限点 | 审计 |
|---|---|---|---|---|
| `UpdateState` | `StateUpdateRequest` | `StateUpdateResult` | `state:write` | 否 |
| `BatchUpdateState` | `BatchStateUpdateRequest` | `BatchStateUpdateResult` | `state:write` | 否 |
| `GetState` | `GetStateRequest` | `StateValue` | `state:read` | 否 |
| `GetStateSnapshot` | `GetStateSnapshotRequest` | `StateSnapshot` | `state:read` | 否 |
| `SubscribeStateChanges` | `StateSubscribeRequest` | `StateSubscription` | `state:subscribe` | 否 |

| 数据对象 | 字段 |
|---|---|
| `StateValue` | `tagId`、`value`、`dataType`、`quality`、`timestamp`、`sequence` |
| `StateSnapshot` | `instanceId`、`revision`、`values`、`createdAt` |
| `StateUpdateResult` | `accepted`、`rejectedItems`、`currentSequence` |

事件：`StateUpdated`、`StateQualityChanged`、`StateStale`、`StateRecovered`。

## 6. HY-SD-RT-RULE-007 运行规则服务

### 6.1 服务定位

`hy-service-runtime-rule` 负责 RuleModel 的运行期解释、条件求值、互锁判断和规则结果发布。本服务不执行动作，不连接协议，不修改工程模型。

### 6.2 接口与数据

| 方法 | 请求数据 | 响应数据 | 权限点 | 审计 |
|---|---|---|---|---|
| `LoadRules` | `LoadRulesRequest` | `LoadRulesResult` | `rule:load` | 是 |
| `EvaluateRule` | `EvaluateRuleRequest` | `RuleResult` | `rule:evaluate` | 是 |
| `CheckInterlock` | `CheckInterlockRequest` | `InterlockResult` | `rule:interlock` | 是 |
| `GetRuleStatus` | `GetRuleStatusRequest` | `RuleStatus` | `rule:read` | 否 |

| 数据对象 | 字段 |
|---|---|
| `RuleInstance` | `ruleId`、`instanceId`、`expression`、`inputRefs`、`enabled` |
| `RuleResult` | `ruleId`、`matched`、`value`、`evaluatedAt`、`quality` |
| `InterlockResult` | `allowed`、`blockedBy`、`reason`、`evaluatedAt` |

事件：`RuleEvaluated`、`RuleTriggered`、`InterlockBlocked`、`RuleEvaluationFailed`。

## 7. HY-SD-RT-ACTION-008 运行动作服务

### 7.1 服务定位

`hy-service-runtime-action` 负责编排动作执行，包括权限校验、互锁判断、动作路由、执行确认、超时、失败和审计。本服务不实现协议细节，不绕过 adapter。

### 7.2 接口与数据

| 方法 | 请求数据 | 响应数据 | 权限点 | 审计 |
|---|---|---|---|---|
| `ExecuteAction` | `ExecuteActionRequest` | `ActionExecution` | `action:execute` | 是 |
| `CancelAction` | `CancelActionRequest` | `ActionCancelResult` | `action:cancel` | 是 |
| `GetActionExecution` | `GetActionExecutionRequest` | `ActionExecution` | `action:read` | 否 |
| `ListActionExecutions` | `ListActionExecutionsRequest` | `ActionExecutionList` | `action:read` | 否 |

| 数据对象 | 字段 |
|---|---|
| `ActionCommand` | `actionId`、`targetRef`、`parameters`、`requestedBy`、`idempotencyKey` |
| `ActionExecution` | `executionId`、`actionId`、`state`、`startedAt`、`finishedAt`、`result` |
| `ActionRoute` | `adapterType`、`connectionRef`、`externalAddress`、`writeMode` |

事件：`ActionRequested`、`ActionAuthorized`、`ActionBlocked`、`ActionDispatched`、`ActionSucceeded`、`ActionFailed`、`ActionTimeout`。

## 8. HY-SD-RT-ALARM-009 运行告警服务

### 8.1 服务定位

`hy-service-runtime-alarm` 负责 AlarmModel 的运行态触发、恢复、确认、抑制、联动和归档协同。本服务不长期保存历史，不修改工程模型。

### 8.2 接口与数据

| 方法 | 请求数据 | 响应数据 | 权限点 | 审计 |
|---|---|---|---|---|
| `LoadAlarms` | `LoadAlarmsRequest` | `LoadAlarmsResult` | `alarm:load` | 是 |
| `GetAlarmState` | `GetAlarmStateRequest` | `AlarmState` | `alarm:read` | 否 |
| `AckAlarm` | `AckAlarmRequest` | `AlarmAckResult` | `alarm:ack` | 是 |
| `SuppressAlarm` | `SuppressAlarmRequest` | `AlarmSuppressResult` | `alarm:suppress` | 是 |

| 数据对象 | 字段 |
|---|---|
| `AlarmState` | `alarmId`、`state`、`level`、`raisedAt`、`recoveredAt`、`ackState`、`suppressState` |
| `AlarmEvent` | `eventId`、`alarmId`、`eventType`、`occurredAt`、`value` |
| `AlarmAckRecord` | `alarmId`、`ackBy`、`ackAt`、`comment` |

事件：`AlarmRaised`、`AlarmRecovered`、`AlarmAcknowledged`、`AlarmSuppressed`、`AlarmUnsuppressed`。

## 9. HY-SD-RT-TREND-010 运行趋势服务

### 9.1 服务定位

`hy-service-runtime-trend` 负责运行期趋势采样、实时趋势窗口、趋势查询和历史归档协同。本服务不长期保存历史，不直接采集协议数据。

### 9.2 接口与数据

| 方法 | 请求数据 | 响应数据 | 权限点 | 审计 |
|---|---|---|---|---|
| `LoadTrends` | `LoadTrendsRequest` | `LoadTrendsResult` | `trend:load` | 是 |
| `QueryRealtimeTrend` | `TrendQueryRequest` | `TrendQueryResult` | `trend:read` | 否 |
| `SubscribeTrend` | `TrendSubscribeRequest` | `TrendSubscription` | `trend:subscribe` | 否 |
| `FlushTrendWindow` | `FlushTrendWindowRequest` | `FlushResult` | `trend:flush` | 是 |

| 数据对象 | 字段 |
|---|---|
| `TrendSeries` | `trendId`、`tagRefs`、`sampleIntervalMs`、`windowSize` |
| `TrendSample` | `trendId`、`tagId`、`value`、`quality`、`timestamp` |
| `TrendWindow` | `trendId`、`samples`、`createdAt`、`updatedAt` |

事件：`TrendSampled`、`TrendWindowFlushed`、`TrendArchiveFailed`。

## 10. HY-SD-RT-BINDING-011 运行绑定服务

### 10.1 服务定位

`hy-service-runtime-binding` 负责将运行状态、告警状态、权限状态和规则结果转换为运行端可消费的绑定数据。本服务不渲染页面，不保存实时状态主数据。

### 10.2 接口与数据

| 方法 | 请求数据 | 响应数据 | 权限点 | 审计 |
|---|---|---|---|---|
| `LoadBindings` | `LoadBindingsRequest` | `LoadBindingsResult` | `binding:load` | 是 |
| `GetBindingSnapshot` | `BindingSnapshotRequest` | `BindingSnapshot` | `binding:read` | 否 |
| `SubscribeBindings` | `BindingSubscribeRequest` | `BindingSubscription` | `binding:subscribe` | 否 |
| `EvaluateBinding` | `EvaluateBindingRequest` | `BindingValue` | `binding:evaluate` | 否 |

| 数据对象 | 字段 |
|---|---|
| `BindingInstance` | `bindingId`、`sourceRef`、`targetRef`、`expression`、`enabled` |
| `BindingValue` | `bindingId`、`value`、`quality`、`timestamp` |
| `BindingSnapshot` | `pageId`、`values`、`createdAt` |

事件：`BindingUpdated`、`BindingEvaluationFailed`、`BindingQualityChanged`。

## 11. 运行域统一部署与测试

运行域服务统一数据根目录为 `/userdata/huayan/runtime`，日志根目录为 `/userdata/huayan/logs`。所有运行域服务必须支持健康检查、依赖诊断、优雅停止和 V1.0 单实例主控策略。测试覆盖装载、启动、停止、依赖失败、版本不兼容、状态恢复和事件发布。

## 12. V1.0 不支持范围

1. 多实例自动分片不进入 V1.0；
2. 规则动态脚本执行不进入 V1.0；
3. 运行中在线修改工程模型不进入 V1.0；
4. 跨节点运行实例迁移不进入 V1.0。

## 13. 修订记录

| 版本号 | 修订内容 | 日期 |
|---|---|---|
| V1.0 | 初次编写 | 2026-07-01 |
