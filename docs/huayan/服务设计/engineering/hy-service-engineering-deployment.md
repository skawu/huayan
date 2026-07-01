# hy-service-engineering-deployment 服务设计说明书

> Status: review-draft  
> Service: `hy-service-engineering-deployment`  
> Category: `engineering`  
> Owner: Project Owner  
> Language: 标准 C++20  
> Last Updated: 2026-07-01

## 1. 文档目的

本文档定义部署编排服务的定位、职责、边界、交互、数据、流程、依赖、治理、诊断和待评审问题。

## 2. 文档目标

明确 `DeploymentProfile`、部署计划、部署记录、升级回滚记录的主责归属；明确发布包如何进入运行环境；明确本服务不生成发布包、不解释运行模型、不执行现场协议。

## 3. 适用范围

适用于 Huayan 后台服务部署、运行包下发、升级、回滚、部署状态查询和部署审计。

## 4. 术语与缩略语

| 术语 | 说明 |
|---|---|
| `DeploymentProfile` | 部署配置，描述节点、实例、目录、端口、资源限制和运行策略。 |
| `DeploymentPlan` | 部署计划，描述发布包部署目标和步骤。 |
| `DeploymentRecord` | 部署执行记录。 |
| `RollbackPlan` | 回滚计划。 |
| `ServiceInstance` | 后台服务实例。 |

## 5. 相关文档

`docs/huayan/微服务架构/`、`docs/huayan/交付部署/`、`docs/huayan/接口与契约/engineering/deployment/`、`docs/huayan/服务框架/`。

## 6. 服务基本信息

| 项目 | 内容 |
|---|---|
| 服务名称 | `hy-service-engineering-deployment` |
| 服务中文名 | 部署编排服务 |
| 服务类别 | `engineering` |
| 服务类型 | 后台微服务 |
| 默认开发语言 | 标准 C++20 |
| 是否允许依赖 Qt | 否 |
| 是否核心链路服务 | 是 |
| 主要调用方 | `hy-designer`、运维工具、`hy-service-engineering-package` |
| 主要依赖服务 | `hy-service-engineering-package`、`hy-service-runtime-engine`、`hy-service-governance-version`、`hy-service-governance-audit`、`hy-service-diagnostics-health` |
| 主要数据对象 | `DeploymentProfile`、`DeploymentPlan`、`DeploymentRecord`、`RollbackPlan`、`ServiceInstance` |

## 7. 架构上下文

```text
hy-service-engineering-package
→ hy-service-engineering-deployment
→ hy-service-runtime-engine / service instances
```

本服务位于工程交付到运行环境之间，负责部署计划、升级回滚和服务实例状态协同。

## 8. 服务定位与设计目标

| 目标 | 说明 |
|---|---|
| 部署可计划 | 部署前生成可审查的部署计划。 |
| 部署可回滚 | 每次部署必须有回滚依据。 |
| 部署可追溯 | 部署动作、目标、版本、结果必须审计。 |
| 部署不越权 | 不生成发布包，不解释模型，只编排部署动作。 |

## 9. 服务职责与边界

职责：部署配置管理、部署计划生成、部署执行、运行包下发、服务实例状态管理、升级、回滚、部署审计。  
边界：发布包生成归 package；运行解释归 runtime-engine；服务进程通用启动规范归服务框架；具体部署操作规范归交付部署文档。

## 10. 服务状态与生命周期

启动后加载部署配置和部署记录；部署任务执行时进入运行状态；运行服务不可用时部署任务失败或进入待恢复；停止时不得中断不可回滚的关键步骤。

## 11. 服务交互设计

| 方法 | 调用方 | 请求 | 响应 | 权限 | 审计 | 说明 |
|---|---|---|---|---|---|---|
| `CreateDeploymentPlan` | designer/ops | `CreateDeploymentPlanRequest` | `DeploymentPlan` | `deployment:plan` | 是 | 生成部署计划。 |
| `ExecuteDeployment` | designer/ops | `ExecuteDeploymentRequest` | `DeploymentRecord` | `deployment:execute` | 是 | 执行部署。 |
| `RollbackDeployment` | designer/ops | `RollbackDeploymentRequest` | `RollbackRecord` | `deployment:rollback` | 是 | 回滚部署。 |
| `GetDeploymentStatus` | designer/ops | `GetDeploymentStatusRequest` | `DeploymentStatus` | `deployment:read` | 否 | 查询部署状态。 |
| `ListServiceInstances` | designer/ops | `ListServiceInstancesRequest` | `ServiceInstanceList` | `deployment:read` | 否 | 查询服务实例。 |

事件：`DeploymentPlanned`、`DeploymentStarted`、`DeploymentSucceeded`、`DeploymentFailed`、`DeploymentRolledBack`。

## 12. 数据设计

本服务拥有 `DeploymentProfile`、`DeploymentPlan`、`DeploymentRecord`、`RollbackPlan`、`ServiceInstance`；读取 `RuntimePackageManifest`、版本兼容结果和运行服务健康状态；不得修改工程模型和发布包内容。

## 13. 数据存储与迁移设计

部署配置、部署记录、回滚记录必须持久化；部署记录不可随意删除；配置 Schema 变更必须支持迁移或阻断启动。

## 14. 数据一致性与事务设计

部署采用状态机和补偿机制；部署记录与审计最终一致；部署成功状态必须以运行服务确认装载结果为准。

## 15. 功能设计

部署计划、部署执行、部署状态查询、服务实例管理、升级、回滚、部署记录查询和部署诊断。

## 16. 核心流程设计

```text
创建部署计划
→ 校验发布包和版本
→ 校验目标节点和资源
→ 生成 DeploymentPlan
→ 执行部署
→ 运行服务装载发布包
→ 记录 DeploymentRecord
→ 发布 DeploymentSucceeded / Failed
```

## 17. 服务依赖设计

依赖 package 获取发布包；依赖 runtime-engine 装载运行包；依赖 version 校验兼容；依赖 audit 和 diagnostics 记录操作与异常。

## 18. 配置设计

| 配置项 | 默认值 | 说明 |
|---|---|---|
| `deployment.profile.root` | `/userdata/huayan/deployment` | 部署配置目录。 |
| `deployment.task.concurrent` | `1` | 默认串行部署。 |
| `deployment.rollback.enabled` | `true` | 是否启用回滚。 |

## 19. 权限与安全设计

权限点：`deployment:plan`、`deployment:execute`、`deployment:rollback`、`deployment:read`。部署和回滚属于高风险操作，必须审计。

## 20. 审计设计

部署计划、执行、失败、成功、回滚、配置变更必须审计。

## 21. 服务治理设计

部署任务限流，关键步骤超时，支持任务状态查询；部署请求必须幂等。

## 22. 弹性与故障隔离设计

部署任务与查询接口隔离；运行服务不可用时部署失败并触发回滚或人工介入；审计失败进入补偿。

## 23. 可观测性设计

指标：部署任务数、成功率、失败率、部署耗时、回滚次数、运行服务装载失败数。

## 24. 健康检查与诊断设计

检查部署配置、包服务、运行服务、版本服务和审计服务。诊断事件：`DeploymentFailed`、`RollbackFailed`、`RuntimeLoadFailed`。

## 25. 部署与运行环境设计

进程名 `hy-service-engineering-deployment`，数据目录 `/userdata/huayan/deployment`，日志目录 `/userdata/huayan/logs/hy-service-engineering-deployment`。

## 26. 服务实例与多实例策略

默认单实例；多实例需部署任务锁，避免同一目标节点并发部署冲突。

## 27. 异常处理与可靠性设计

发布包不存在、版本不兼容、目标节点不可用、运行服务装载失败、回滚失败均返回明确错误并上报诊断。

## 28. 性能与容量要求

待评审，重点评估部署包大小、节点数量和升级回滚耗时。

## 29. 版本与兼容设计

部署服务必须校验发布包版本、运行服务版本、部署配置版本；不兼容时阻断部署。

## 30. 测试要求

覆盖计划生成、部署成功、部署失败、回滚、运行服务不可用、版本不兼容、审计补偿。

## 31. 运行手册

部署失败先查发布包、版本兼容、目标节点、运行服务状态和磁盘空间；回滚失败需进入人工恢复流程。

## 32. 设计约束

不得生成发布包；不得解释模型；不得跳过版本兼容；不得绕过审计；不得在部署失败时标记成功。

## 33. 待评审问题

| 编号 | 问题 | 当前建议 |
|---|---|---|
| Q-001 | 是否支持远程节点部署 | 交付部署评审。 |
| Q-002 | 回滚粒度 | 以发布包版本为回滚单元。 |
| Q-003 | 多实例部署锁 | 服务框架和部署规范共同确定。 |

## 34. 修订记录

| 版本 | 日期 | 修改内容 | 修改人 |
|---|---|---|---|
| v0.1 | 2026-07-01 | 初始 review-draft | Project Owner |
