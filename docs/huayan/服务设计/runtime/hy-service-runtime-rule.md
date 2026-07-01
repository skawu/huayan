# hy-service-runtime-rule 服务设计说明书

> Status: review-draft  
> Service: `hy-service-runtime-rule`  
> Category: `runtime`  
> Language: 标准 C++20  
> Last Updated: 2026-07-01

## 1. 文档目的

定义运行规则服务的定位、职责、边界、交互、数据、流程、诊断和待评审问题。

## 2. 文档目标

明确 `RuleModel` 的运行解释、条件判断、互锁、派生状态、联动、状态转换等执行主责；明确本服务不保存工程模型、不直接执行动作、不直接连接协议。

## 3. 适用范围

适用于规则装载、规则求值、状态订阅、规则结果发布、互锁判断和规则诊断。

## 4. 术语与缩略语

`RuleModel`：规则模型；`RuleInstance`：运行规则实例；`RuleEvaluation`：规则求值；`RuleResult`：规则结果；`InterlockResult`：互锁结果。

## 5. 相关文档

微服务架构、模型与资产/动作规则告警趋势模型规范、接口与契约/runtime/rule。

## 6. 服务基本信息

| 项目 | 内容 |
|---|---|
| 服务名称 | `hy-service-runtime-rule` |
| 服务中文名 | 运行规则服务 |
| 服务类别 | `runtime` |
| 主要调用方 | `hy-service-runtime-engine`、`hy-service-runtime-action`、`hy-service-runtime-alarm` |
| 主要依赖服务 | `hy-service-runtime-state`、`hy-service-governance-version`、`hy-service-diagnostics-health` |
| 主要数据对象 | `RuleInstance`、`RuleEvaluation`、`RuleResult`、`InterlockResult` |

## 7. 架构上下文

```text
runtime-state
→ runtime-rule
→ runtime-action / runtime-alarm / runtime-engine
```

## 8. 服务定位与设计目标

本服务负责将发布包中的规则语义解释为运行期可执行判断，支持条件、互锁、派生状态、联动和状态转换。

## 9. 服务职责与边界

职责：规则装载、规则求值、规则结果发布、互锁判断、规则诊断。  
边界：不直接写工程模型；不执行动作；不保存历史；不连接协议；不定义表达式语言最终规范。

## 10. 服务状态与生命周期

随运行实例装载规则；运行中订阅状态变化并触发求值；运行实例停止时释放规则实例。

## 11. 服务交互设计

| 方法 | 请求 | 响应 | 说明 |
|---|---|---|---|
| `LoadRules` | `LoadRulesRequest` | `LoadRulesResult` | 装载规则。 |
| `EvaluateRule` | `EvaluateRuleRequest` | `RuleResult` | 手动求值。 |
| `CheckInterlock` | `CheckInterlockRequest` | `InterlockResult` | 动作前互锁判断。 |
| `GetRuleStatus` | `GetRuleStatusRequest` | `RuleStatus` | 查询规则状态。 |

事件：`RuleEvaluated`、`RuleTriggered`、`InterlockBlocked`、`RuleEvaluationFailed`。

## 12. 数据设计

拥有 `RuleInstance`、`RuleEvaluation`、`RuleResult`；读取 `RuntimeState`；发布规则结果；不得修改 `ProjectDocument` 和动作执行记录。

## 13. 数据存储与迁移设计

规则实例状态可按运行实例持久化最近诊断状态；规则结果历史由审计或历史服务按策略接收。

## 14. 数据一致性与事务设计

规则求值基于状态快照；动作互锁判断必须与动作请求关联同一状态版本或判断时间。

## 15. 功能设计

规则装载、表达式求值、条件判断、互锁检查、规则结果发布、失败诊断。

## 16. 核心流程设计

```text
StateUpdated
→ 查找相关 RuleInstance
→ 获取状态快照
→ 执行规则求值
→ 发布 RuleEvaluated / RuleTriggered
```

## 17. 服务依赖设计

依赖 runtime-state 获取状态；依赖 runtime-engine 获取运行上下文；依赖 diagnostics 上报规则异常。

## 18. 配置设计

`rule.eval.concurrent`、`rule.eval.timeout.ms`、`rule.expression.strict`、`rule.result.cache.size`。

## 19. 权限与安全设计

规则装载由运行引擎内部调用；人工触发规则求值需 `rule:evaluate` 权限。

## 20. 审计设计

互锁阻断、规则人工触发、规则装载失败应审计或诊断。

## 21. 服务治理设计

规则求值线程池隔离，表达式执行限时，异常规则自动熔断或降级。

## 22. 弹性与故障隔离设计

单条规则失败不得拖垮整个运行实例；异常规则进入隔离状态。

## 23. 可观测性设计

指标：规则数量、求值次数、求值耗时、触发次数、互锁阻断次数、失败次数。

## 24. 健康检查与诊断设计

检查规则装载、表达式引擎、状态依赖。诊断事件：`RuleLoadFailed`、`RuleEvaluationTimeout`、`InterlockBlocked`。

## 25. 部署与运行环境设计

进程名 `hy-service-runtime-rule`，数据目录 `/userdata/huayan/runtime/rule`。

## 26. 服务实例与多实例策略

默认按运行实例单主；多实例需规则分片和状态事件路由。

## 27. 异常处理与可靠性设计

表达式非法、状态缺失、求值超时返回明确错误并上报诊断。

## 28. 性能与容量要求

待评审，重点关注规则数量、状态更新频率和表达式复杂度。

## 29. 版本与兼容设计

规则模型版本、表达式语言版本、事件契约版本必须兼容校验。

## 30. 测试要求

覆盖规则装载、求值、互锁、非法表达式、超时、状态缺失和高频触发。

## 31. 运行手册

规则异常先检查表达式、状态引用、规则版本和运行实例上下文。

## 32. 设计约束

不得允许未经评审的动态脚本进入核心链路；不得执行动作；不得修改工程模型。

## 33. 待评审问题

表达式语言、规则调度策略、互锁一致性窗口需后续详细设计。

## 34. 修订记录

v0.1 / 2026-07-01 / 初始 review-draft。
