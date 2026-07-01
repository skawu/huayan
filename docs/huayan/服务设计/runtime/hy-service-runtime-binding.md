# hy-service-runtime-binding 服务设计说明书

> Status: review-draft
> Service: `hy-service-runtime-binding`
> Category: `runtime`
> Language: 标准 C++20
> Last Updated: 2026-07-01

## 1. 文档目的

定义运行绑定服务的职责、边界、交互、数据和待评审问题。

## 2. 服务定位

`hy-service-runtime-binding` 负责将运行状态、告警状态、权限状态和规则结果转换为运行端可消费的页面绑定数据。它不渲染界面，不保存工程页面模型，不保存实时状态主数据。

## 3. 架构上下文

```text
runtime-state / runtime-alarm / security-permission
→ runtime-binding
→ hy-runtime
```

## 4. 基本信息

| 项目 | 内容 |
|---|---|
| 服务中文名 | 运行绑定服务 |
| 主要调用方 | `hy-runtime`、`hy-service-runtime-engine` |
| 主要依赖服务 | `runtime-state`、`runtime-alarm`、`security-permission`、`diagnostics-health` |
| 主要数据对象 | `BindingInstance`、`BindingValue`、`BindingSnapshot`、`BindingSubscription` |

## 5. 职责与边界

职责包括绑定装载、绑定求值、绑定订阅、绑定快照、质量码映射、权限状态映射。边界包括：页面结构归模型与资产，界面渲染归 `hy-runtime`，实时状态归 `runtime-state`，权限策略归 `security-permission`。

## 6. 服务交互设计

| 方法 | 请求 | 响应 | 说明 |
|---|---|---|---|
| `LoadBindings` | `LoadBindingsRequest` | `LoadBindingsResult` | 装载绑定。 |
| `GetBindingSnapshot` | `BindingSnapshotRequest` | `BindingSnapshot` | 获取页面绑定快照。 |
| `SubscribeBindings` | `BindingSubscribeRequest` | `BindingSubscription` | 订阅绑定变化。 |
| `EvaluateBinding` | `EvaluateBindingRequest` | `BindingValue` | 手动计算绑定值。 |

事件：`BindingUpdated`、`BindingEvaluationFailed`、`BindingQualityChanged`。

## 7. 数据设计

本服务拥有绑定实例、绑定值缓存和订阅关系；读取状态、告警、权限和规则结果；发布绑定更新事件；不得修改工程页面模型和实时状态。

## 8. 核心流程

```text
StateUpdated / AlarmRaised / PermissionChanged
→ 找到相关 BindingInstance
→ 计算 BindingValue
→ 更新绑定缓存
→ 推送 hy-runtime
```

## 9. 运行与治理

支持慢订阅者隔离、绑定计算超时、绑定表达式异常隔离和页面级订阅限流。

## 10. 可观测性与诊断

指标包括绑定数量、求值次数、失败次数、推送延迟、订阅数量。诊断事件包括 `BindingEvaluationFailed`、`BindingSourceMissing`。

## 11. 部署与实例策略

进程名 `hy-service-runtime-binding`，数据目录 `/userdata/huayan/runtime/binding`。默认按运行实例单主，多实例需按页面或绑定分片。

## 12. 测试要求

覆盖状态绑定、告警绑定、权限绑定、表达式异常、订阅推送、页面快照。

## 13. 设计约束

不得渲染页面；不得修改工程模型；不得保存实时状态主数据；不得静默忽略绑定异常。

## 14. 待评审问题

绑定表达式语言、绑定更新合并策略、权限状态缓存和页面级快照格式需后续评审。

## 15. 修订记录

v0.1 / 2026-07-01 / 初始 review-draft。
