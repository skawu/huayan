---
Status: canonical
Language: CN
Maintainer: Huayan Project Team
Last updated: 2026-07-02
---

# 运行域微服务开发输入规格

> 文档编码：HY-MSDI-RT-001  
> 文档名称：运行域微服务开发输入规格  
> 状态：正式发布  
> 适用范围：runtime 域后台微服务代码开发输入

## 1. 文档目的

本文档定义 Huayan runtime 域后台微服务的开发输入。runtime 域服务只解释和执行已经发布的运行包，不修改工程事实源，不管理工程资产主数据，不直接连接现场协议。

## 2. 服务清单

| 服务 | 主责 | 非主责 |
|---|---|---|
| `hy-service-runtime-engine` | 运行实例生命周期、运行包加载、运行上下文。 | 不编辑工程模型，不保存长期历史。 |
| `hy-service-runtime-state` | 实时状态缓存、质量码、状态订阅。 | 不连接外部协议，不保存长期历史。 |
| `hy-service-runtime-binding` | 页面绑定、对象状态绑定、表达式计算。 | 不管理页面设计期模型。 |
| `hy-service-runtime-action` | 动作执行、互锁校验、写入路由。 | 不直接绕过 adapter 写入现场。 |
| `hy-service-runtime-rule` | 规则解释、事件触发、闭环判断。 | 不执行任意脚本。 |
| `hy-service-runtime-alarm` | 告警判断、告警状态、告警确认。 | 不保存长期审计记录。 |
| `hy-service-runtime-trend` | 趋势采样、短期趋势缓存、趋势订阅。 | 不承担长期历史归档。 |

## 3. 通用数据对象

| 对象 | 字段 |
|---|---|
| `RuntimeInstance` | `instanceId`、`packageId`、`status`、`startedAt`、`stoppedAt`、`nodeId`。 |
| `RuntimePackageRef` | `packageId`、`packageVersion`、`contentHash`、`packagePath`。 |
| `RuntimeStateValue` | `tagId`、`value`、`dataType`、`quality`、`timestamp`、`source`。 |
| `RuntimeEvent` | `eventId`、`eventType`、`sourceId`、`payload`、`timestamp`。 |
| `RuntimeError` | `code`、`message`、`source`、`requestId`、`timestamp`。 |

## 4. runtime-engine

### 接口

| 方法 | 请求 | 响应 | 权限点 | 审计 |
|---|---|---|---|---:|
| `LoadRuntimePackage` | `LoadRuntimePackageRequest` | `RuntimeInstance` | `runtime.engine.load` | 是 |
| `StartRuntimeInstance` | `StartRuntimeInstanceRequest` | `RuntimeInstance` | `runtime.engine.start` | 是 |
| `StopRuntimeInstance` | `StopRuntimeInstanceRequest` | `RuntimeInstance` | `runtime.engine.stop` | 是 |
| `GetRuntimeInstance` | `GetRuntimeInstanceRequest` | `RuntimeInstance` | `runtime.engine.read` | 否 |
| `ListRuntimeInstances` | `ListRuntimeInstancesRequest` | `RuntimeInstanceListResult` | `runtime.engine.read` | 否 |
| `UnloadRuntimePackage` | `UnloadRuntimePackageRequest` | `RuntimeInstance` | `runtime.engine.unload` | 是 |

### 事件

`RuntimePackageLoaded`、`RuntimeInstanceStarted`、`RuntimeInstanceStopped`、`RuntimeInstanceFailed`。

### 存储

```text
/userdata/huayan/runtime/engine/
├── instances/
└── package-cache/
```

### 测试验收

1. 可加载运行包；2. 可启动实例；3. 可停止实例；4. 非法包校验失败；5. 重启后实例状态可恢复。

## 5. runtime-state

### 接口

| 方法 | 请求 | 响应 | 权限点 | 审计 |
|---|---|---|---|---:|
| `UpdateState` | `UpdateStateRequest` | `RuntimeStateValue` | `runtime.state.update` | 否 |
| `BatchUpdateState` | `BatchUpdateStateRequest` | `BatchUpdateStateResult` | `runtime.state.update` | 否 |
| `GetState` | `GetStateRequest` | `RuntimeStateValue` | `runtime.state.read` | 否 |
| `BatchGetState` | `BatchGetStateRequest` | `BatchGetStateResult` | `runtime.state.read` | 否 |
| `SubscribeState` | `SubscribeStateRequest` | `StateSubscription` | `runtime.state.read` | 否 |
| `GetStateSnapshot` | `GetStateSnapshotRequest` | `StateSnapshot` | `runtime.state.read` | 否 |

### 事件

`StateUpdated`、`StateQualityChanged`、`StateExpired`。

### 存储

运行态主数据以内存缓存为主，可配置快照目录：

```text
/userdata/huayan/runtime/state/snapshots/
```

### 测试验收

1. 单点更新可读取；2. 批量更新可读取；3. 质量码变化产生事件；4. 过期数据标记正确；5. 快照可恢复。

## 6. runtime-binding

### 接口

| 方法 | 请求 | 响应 | 权限点 | 审计 |
|---|---|---|---|---:|
| `LoadBindingModel` | `LoadBindingModelRequest` | `BindingLoadResult` | `runtime.binding.load` | 是 |
| `EvaluateBinding` | `EvaluateBindingRequest` | `BindingValue` | `runtime.binding.evaluate` | 否 |
| `SubscribeBinding` | `SubscribeBindingRequest` | `BindingSubscription` | `runtime.binding.read` | 否 |
| `GetBindingState` | `GetBindingStateRequest` | `BindingState` | `runtime.binding.read` | 否 |

### 事件

`BindingModelLoaded`、`BindingValueChanged`、`BindingEvaluationFailed`。

### 测试验收

1. 可加载绑定模型；2. 状态变化可触发绑定更新；3. 类型不匹配返回错误；4. 表达式错误可诊断。

## 7. runtime-action

### 接口

| 方法 | 请求 | 响应 | 权限点 | 审计 |
|---|---|---|---|---:|
| `ExecuteAction` | `ExecuteActionRequest` | `ActionExecutionResult` | `runtime.action.execute` | 是 |
| `ValidateAction` | `ValidateActionRequest` | `ActionValidationResult` | `runtime.action.validate` | 否 |
| `GetActionState` | `GetActionStateRequest` | `ActionState` | `runtime.action.read` | 否 |
| `CancelAction` | `CancelActionRequest` | `ActionExecutionResult` | `runtime.action.cancel` | 是 |

### 事件

`ActionRequested`、`ActionValidated`、`ActionExecuted`、`ActionFailed`、`ActionCancelled`。

### 测试验收

1. 权限不足拒绝执行；2. 互锁不满足拒绝执行；3. 写入命令能路由到 adapter；4. 执行结果可追踪；5. 幂等键重复不重复执行。

## 8. runtime-rule

### 接口

| 方法 | 请求 | 响应 | 权限点 | 审计 |
|---|---|---|---|---:|
| `LoadRuleModel` | `LoadRuleModelRequest` | `RuleLoadResult` | `runtime.rule.load` | 是 |
| `EvaluateRule` | `EvaluateRuleRequest` | `RuleEvaluationResult` | `runtime.rule.evaluate` | 否 |
| `EnableRule` | `EnableRuleRequest` | `RuleState` | `runtime.rule.update` | 是 |
| `DisableRule` | `DisableRuleRequest` | `RuleState` | `runtime.rule.update` | 是 |
| `GetRuleState` | `GetRuleStateRequest` | `RuleState` | `runtime.rule.read` | 否 |

### 事件

`RuleModelLoaded`、`RuleTriggered`、`RuleRecovered`、`RuleEvaluationFailed`。

### 测试验收

1. 条件树可执行；2. 参数化规则模板可执行；3. 任意脚本输入被拒绝；4. 规则触发可产生事件；5. 规则禁用后不再触发。

## 9. runtime-alarm

### 接口

| 方法 | 请求 | 响应 | 权限点 | 审计 |
|---|---|---|---|---:|
| `LoadAlarmModel` | `LoadAlarmModelRequest` | `AlarmLoadResult` | `runtime.alarm.load` | 是 |
| `EvaluateAlarm` | `EvaluateAlarmRequest` | `AlarmState` | `runtime.alarm.evaluate` | 否 |
| `GetAlarmState` | `GetAlarmStateRequest` | `AlarmState` | `runtime.alarm.read` | 否 |
| `ListActiveAlarms` | `ListActiveAlarmsRequest` | `AlarmListResult` | `runtime.alarm.read` | 否 |
| `AcknowledgeAlarm` | `AcknowledgeAlarmRequest` | `AlarmState` | `runtime.alarm.ack` | 是 |
| `ClearAlarm` | `ClearAlarmRequest` | `AlarmState` | `runtime.alarm.clear` | 是 |

### 事件

`AlarmRaised`、`AlarmAcknowledged`、`AlarmCleared`、`AlarmRecovered`。

### 测试验收

1. 告警条件满足时产生告警；2. 告警确认需要权限；3. 告警恢复状态正确；4. 活动告警列表正确。

## 10. runtime-trend

### 接口

| 方法 | 请求 | 响应 | 权限点 | 审计 |
|---|---|---|---|---:|
| `LoadTrendModel` | `LoadTrendModelRequest` | `TrendLoadResult` | `runtime.trend.load` | 是 |
| `StartTrendSampling` | `StartTrendSamplingRequest` | `TrendSamplingState` | `runtime.trend.update` | 是 |
| `StopTrendSampling` | `StopTrendSamplingRequest` | `TrendSamplingState` | `runtime.trend.update` | 是 |
| `QueryTrendWindow` | `QueryTrendWindowRequest` | `TrendWindow` | `runtime.trend.read` | 否 |
| `SubscribeTrend` | `SubscribeTrendRequest` | `TrendSubscription` | `runtime.trend.read` | 否 |

### 事件

`TrendSamplingStarted`、`TrendSamplingStopped`、`TrendPointAppended`、`TrendSamplingFailed`。

### 存储

短期趋势缓存目录：

```text
/userdata/huayan/runtime/trend/cache/
```

长期历史归档由 `hy-service-storage-history` 主责。

### 测试验收

1. 采样任务可启动；2. 采样任务可停止；3. 查询窗口返回正确点位；4. 长期历史写入不在本服务内完成。

## 11. 通用错误码

| 错误码 | 说明 |
|---|---|
| `RUNTIME_PARAM_ERROR` | 请求参数非法。 |
| `RUNTIME_PACKAGE_INVALID` | 运行包非法。 |
| `RUNTIME_INSTANCE_NOT_FOUND` | 运行实例不存在。 |
| `RUNTIME_STATE_NOT_FOUND` | 状态不存在。 |
| `RUNTIME_PERMISSION_DENIED` | 权限不足。 |
| `RUNTIME_ACTION_REJECTED` | 动作被拒绝。 |
| `RUNTIME_RULE_INVALID` | 规则非法。 |
| `RUNTIME_ALARM_NOT_FOUND` | 告警不存在。 |
| `RUNTIME_TREND_NOT_FOUND` | 趋势不存在。 |
| `RUNTIME_DEPENDENCY_UNAVAILABLE` | 依赖服务不可用。 |

## 12. 通用配置项

| 配置项 | 类型 | 默认值 | 说明 |
|---|---|---|---|
| `serviceName` | string | 对应服务名称 | 服务名称。 |
| `runtimeRoot` | string | `/userdata/huayan/runtime` | 运行域根目录。 |
| `snapshotRoot` | string | `/userdata/huayan/runtime/snapshots` | 快照目录。 |
| `cacheRoot` | string | `/userdata/huayan/runtime/cache` | 缓存目录。 |
| `logLevel` | string | `info` | 日志级别。 |
| `healthCheckEnabled` | bool | `true` | 健康检查开关。 |
