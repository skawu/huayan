# hy-service-runtime-action 服务设计说明书

> Status: review-draft  
> Service: `hy-service-runtime-action`  
> Category: `runtime`  
> Language: 标准 C++20  
> Last Updated: 2026-07-01

## 1. 文档目的

定义动作执行编排服务的定位、职责、边界、交互、数据归属、可靠性和待评审问题。

## 2. 文档目标

明确 `ActionModel` 在运行期的执行编排主责，包括权限校验、互锁判断、动作路由、执行确认、超时、失败和审计。

## 3. 适用范围

适用于用户动作、系统联动动作、规则触发动作的运行期编排。

## 4. 术语与缩略语

`ActionModel`：动作模型；`ActionCommand`：动作命令；`ActionExecution`：动作执行记录；`ActionRoute`：动作路由；`ActionAck`：执行确认。

## 5. 相关文档

模型与资产/动作规则告警趋势模型规范、接口与契约/runtime/action、服务设计/runtime-rule、security-permission、governance-audit。

## 6. 服务基本信息

| 项目 | 内容 |
|---|---|
| 服务名称 | `hy-service-runtime-action` |
| 服务中文名 | 运行动作服务 |
| 服务类别 | `runtime` |
| 默认开发语言 | 标准 C++20 |
| 主要调用方 | `hy-runtime`、`hy-service-runtime-rule`、`hy-service-runtime-engine` |
| 主要依赖服务 | `runtime-rule`、`security-permission`、`adapter-*`、`governance-audit`、`diagnostics-health` |
| 主要数据对象 | `ActionCommand`、`ActionExecution`、`ActionResult`、`ActionRoute` |

## 7. 架构上下文

```text
hy-runtime / runtime-rule
→ runtime-action
→ security-permission / runtime-rule / adapter-*
```

## 8. 服务定位与设计目标

本服务负责编排动作执行链路，不直接持有现场协议实现。目标是动作可授权、可互锁、可路由、可确认、可审计、可追溯。

## 9. 服务职责与边界

职责：动作请求接收、权限校验、互锁检查、动作路由、执行状态管理、超时处理、审计协同。  
边界：不保存工程模型；不实现协议细节；不绕过 adapter；不直接修改实时状态主数据。

## 10. 服务状态与生命周期

随运行实例装载动作定义；运行中管理动作执行状态；停止时拒绝新动作并处理未完成动作。

## 11. 服务交互设计

| 方法 | 请求 | 响应 | 说明 |
|---|---|---|---|
| `ExecuteAction` | `ExecuteActionRequest` | `ActionExecution` | 执行动作。 |
| `CancelAction` | `CancelActionRequest` | `ActionCancelResult` | 取消动作。 |
| `GetActionExecution` | `GetActionExecutionRequest` | `ActionExecution` | 查询执行记录。 |
| `ListActionExecutions` | `ListActionExecutionsRequest` | `ActionExecutionList` | 查询动作历史摘要。 |

事件：`ActionRequested`、`ActionAuthorized`、`ActionBlocked`、`ActionDispatched`、`ActionSucceeded`、`ActionFailed`、`ActionTimeout`。

## 12. 数据设计

拥有动作执行记录和执行状态；读取 ActionModel、权限判断、互锁结果；发布动作事件；不得修改工程模型、权限策略和协议连接状态。

## 13. 数据存储与迁移设计

动作执行记录短期由本服务保存，长期审计由 governance-audit 负责；执行状态需要重启恢复策略。

## 14. 数据一致性与事务设计

动作状态机必须单向流转；动作分发和审计采用最终一致但不得静默丢失审计意图。

## 15. 功能设计

执行动作、取消动作、状态查询、互锁判断、权限校验、路由到 adapter、超时处理、审计上报。

## 16. 核心流程设计

```text
ExecuteAction
→ 权限校验
→ 互锁检查
→ 建立 ActionExecution
→ 路由到 adapter
→ 等待确认/超时
→ 发布结果事件
→ 记录审计
```

## 17. 服务依赖设计

依赖权限服务授权，依赖 rule 做互锁，依赖 adapter 执行协议写入，依赖 audit 和 diagnostics。

## 18. 配置设计

`action.default.timeout.ms`、`action.concurrent.max`、`action.audit.required`、`action.retry.enabled`。

## 19. 权限与安全设计

所有用户或外部触发动作必须经过权限校验；系统联动动作需系统权限和审计策略。

## 20. 审计设计

动作请求、授权、阻断、分发、成功、失败、超时必须审计。

## 21. 服务治理设计

动作执行限流，按目标对象隔离并发，支持幂等键和动作状态查询。

## 22. 弹性与故障隔离设计

adapter 不可用时动作失败；慢动作不阻塞新请求；高风险动作不可自动重试，除非动作模型明确允许。

## 23. 可观测性设计

指标：动作请求数、成功率、失败率、超时数、互锁阻断数、平均执行耗时。

## 24. 健康检查与诊断设计

检查权限服务、规则服务、adapter 依赖和执行队列。诊断事件：`ActionBlocked`、`ActionDispatchFailed`、`ActionTimeout`。

## 25. 部署与运行环境设计

进程名 `hy-service-runtime-action`，数据目录 `/userdata/huayan/runtime/action`。

## 26. 服务实例与多实例策略

默认按运行实例单主；多实例需按目标对象或动作 ID 路由，避免重复执行。

## 27. 异常处理与可靠性设计

权限失败、互锁失败、adapter 不可用、执行超时、确认失败均返回明确状态。

## 28. 性能与容量要求

待评审，重点是并发动作数、动作超时和执行记录保留量。

## 29. 版本与兼容设计

ActionModel、动作路由、adapter 写入契约和事件契约必须版本兼容。

## 30. 测试要求

覆盖权限失败、互锁阻断、执行成功、执行失败、超时、幂等、重启恢复。

## 31. 运行手册

动作失败先查权限、互锁、adapter 状态、目标对象状态和审计记录。

## 32. 设计约束

不得绕过权限和互锁；不得直接实现协议写入；不得静默重试高风险动作。

## 33. 待评审问题

动作重试策略、动作确认语义、动作执行记录保留周期需后续评审。

## 34. 修订记录

v0.1 / 2026-07-01 / 初始 review-draft。
