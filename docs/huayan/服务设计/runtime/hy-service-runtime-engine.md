# hy-service-runtime-engine 服务设计说明书

> Status: review-draft  
> Service: `hy-service-runtime-engine`  
> Category: `runtime`  
> Owner: Project Owner  
> Language: 标准 C++20  
> Last Updated: 2026-07-01

## 1. 文档目的

定义运行引擎服务的定位、职责、边界、交互、数据、流程、诊断、部署和待评审问题。

## 2. 文档目标

明确运行引擎如何装载 `RuntimePackage`，如何组织运行实例，如何协调 state、rule、action、alarm、trend、binding 等运行服务；明确本服务不保存工程事实源、不连接现场协议、不直接承担历史归档。

## 3. 适用范围

适用于运行包装载、运行实例管理、运行模型解释编排、服务启动停止、运行生命周期和运行健康诊断。

## 4. 术语与缩略语

`RuntimePackage`：可运行发布包；`RuntimeInstance`：运行实例；`RuntimeGraph`：运行解释图；`RuntimeContext`：运行上下文；`RuntimeLifecycle`：运行生命周期。

## 5. 相关文档

`docs/huayan/微服务架构/`、`docs/huayan/模型与资产/`、`docs/huayan/服务设计/engineering/hy-service-engineering-package.md`、`docs/huayan/接口与契约/runtime/engine/`。

## 6. 服务基本信息

| 项目 | 内容 |
|---|---|
| 服务名称 | `hy-service-runtime-engine` |
| 服务中文名 | 运行引擎服务 |
| 服务类别 | `runtime` |
| 服务类型 | 后台微服务 |
| 默认开发语言 | 标准 C++20 |
| 是否允许依赖 Qt | 否 |
| 是否核心链路服务 | 是 |
| 主要调用方 | `hy-service-engineering-deployment`、`hy-runtime` |
| 主要依赖服务 | `hy-service-runtime-state`、`hy-service-runtime-rule`、`hy-service-runtime-action`、`hy-service-runtime-binding`、`hy-service-runtime-alarm`、`hy-service-runtime-trend`、`hy-service-governance-version` |
| 主要数据对象 | `RuntimeInstance`、`RuntimeContext`、`RuntimeLifecycleState`、`RuntimePackageLoadResult` |

## 7. 架构上下文

```text
hy-service-engineering-deployment
→ hy-service-runtime-engine
→ runtime-state / rule / action / binding / alarm / trend
```

## 8. 服务定位与设计目标

运行引擎服务负责装载发布包、创建运行实例、编排运行模型解释和管理运行生命周期。目标是发布包可装载、运行实例可控制、运行状态可诊断、运行服务协同边界清晰。

## 9. 服务职责与边界

职责：运行包装载、运行实例创建、启动停止、运行上下文管理、运行服务协同、运行健康状态汇总。  
边界：不管理工程模型源数据；不直接采集协议数据；不直接执行动作细节；不归档历史数据；不承担页面渲染。

## 10. 服务状态与生命周期

状态包括 `NotLoaded`、`Loading`、`Loaded`、`Starting`、`Running`、`Degraded`、`Stopping`、`Stopped`、`Failed`。运行包不兼容或运行依赖不可用时阻断启动。

## 11. 服务交互设计

| 方法 | 请求 | 响应 | 权限 | 审计 | 说明 |
|---|---|---|---|---|---|
| `LoadRuntimePackage` | `LoadRuntimePackageRequest` | `RuntimePackageLoadResult` | `runtime:load` | 是 | 装载运行包。 |
| `StartRuntimeInstance` | `StartRuntimeInstanceRequest` | `RuntimeInstanceState` | `runtime:start` | 是 | 启动运行实例。 |
| `StopRuntimeInstance` | `StopRuntimeInstanceRequest` | `RuntimeInstanceState` | `runtime:stop` | 是 | 停止运行实例。 |
| `GetRuntimeInstance` | `GetRuntimeInstanceRequest` | `RuntimeInstance` | `runtime:read` | 否 | 查询运行实例。 |
| `ReloadRuntimePackage` | `ReloadRuntimePackageRequest` | `RuntimePackageLoadResult` | `runtime:reload` | 是 | 重新装载运行包。 |

事件：`RuntimePackageLoaded`、`RuntimeInstanceStarted`、`RuntimeInstanceStopped`、`RuntimeInstanceFailed`、`RuntimeDependencyDegraded`。

## 12. 数据设计

本服务拥有 `RuntimeInstance`、`RuntimeContext`、`RuntimeLifecycleState`；读取 `RuntimePackageManifest`、状态服务健康、规则服务健康、动作服务健康；不得修改工程模型、资产包和历史数据。

## 13. 数据存储与迁移设计

运行实例元数据和最后装载记录可持久化；运行时缓存不作为工程事实保存；装载失败记录需保留用于诊断。

## 14. 数据一致性与事务设计

运行包装载基于不可变发布包；运行实例启动与状态服务、规则服务、绑定服务初始化采用状态机和补偿处理。

## 15. 功能设计

发布包装载、运行实例管理、运行上下文构建、运行服务协同、运行依赖健康汇总、运行生命周期控制。

## 16. 核心流程设计

```text
LoadRuntimePackage
→ 校验版本兼容
→ 解析 RuntimePackageManifest
→ 初始化 RuntimeContext
→ 初始化 runtime-state/rule/binding/action/alarm/trend
→ 标记 Loaded
```

## 17. 服务依赖设计

依赖 runtime-state 管理实时状态，依赖 runtime-rule 执行规则，依赖 runtime-action 编排动作，依赖 runtime-binding 提供页面绑定数据，依赖 version 校验兼容。

## 18. 配置设计

`runtime.package.root`、`runtime.instance.max_count`、`runtime.start.timeout.ms`、`runtime.dependency.timeout.ms`。

## 19. 权限与安全设计

启动、停止、装载、重载均需权限和审计；不得接受未经验证的发布包。

## 20. 审计设计

装载、启动、停止、重载、失败必须审计。

## 21. 服务治理设计

支持服务注册、依赖健康聚合、启动超时、实例级限流和运行实例状态查询。

## 22. 弹性与故障隔离设计

运行实例之间隔离；依赖服务不可用时实例进入降级或失败；启动失败必须回滚初始化状态。

## 23. 可观测性设计

指标：实例数量、启动耗时、装载失败数、依赖降级数、运行错误数、状态更新延迟。

## 24. 健康检查与诊断设计

检查发布包目录、运行实例、runtime-state/rule/action/binding/alarm/trend 依赖。诊断事件：`RuntimePackageLoadFailed`、`RuntimeInstanceFailed`。

## 25. 部署与运行环境设计

进程名 `hy-service-runtime-engine`，数据目录 `/userdata/huayan/runtime/engine`，日志目录 `/userdata/huayan/logs/hy-service-runtime-engine`。

## 26. 服务实例与多实例策略

运行引擎默认按部署节点单实例；多实例需明确运行实例归属，避免同一实例重复运行。

## 27. 异常处理与可靠性设计

发布包缺失、版本不兼容、依赖初始化失败、实例启动超时均阻断并上报诊断。

## 28. 性能与容量要求

待评审，重点评估运行包规模、运行实例数量、启动耗时和状态流转延迟。

## 29. 版本与兼容设计

运行引擎必须校验 RuntimePackage、模型 Schema、运行服务契约版本；不兼容时阻断装载。

## 30. 测试要求

覆盖装载、启动、停止、重载、依赖失败、版本不兼容、重启恢复。

## 31. 运行手册

运行包装载失败先查 Manifest、版本兼容和依赖健康；实例失败时查看运行上下文和依赖服务诊断。

## 32. 设计约束

不得直接连接协议；不得保存工程事实；不得绕过版本校验；不得静默解释未知模型语义。

## 33. 待评审问题

| 编号 | 问题 | 当前建议 |
|---|---|---|
| Q-001 | RuntimeGraph 的内部表达 | 进入运行模型解释设计。 |
| Q-002 | 多实例运行隔离 | 进入交付部署和服务框架评审。 |

## 34. 修订记录

| 版本 | 日期 | 修改内容 | 修改人 |
|---|---|---|---|
| v0.1 | 2026-07-01 | 初始 review-draft | Project Owner |
