---
Status: canonical
Language: CN
Maintainer: Huayan Project Team
Last updated: 2026-07-03
---

# 部署编排服务开发输入

> 文档编码：HY-SD-ENG-DEPLOYMENT-004  
> 文档名称：部署编排服务开发输入  
> 版本号：V1.0  
> 修订内容：定义 `hy-service-engineering-deployment` 服务开发输入  
> 状态：正式发布  
> 适用范围：Huayan engineering 域部署编排服务  
> 更新日期：2026-07-03

## 1. 文档目的

本文档定义 `hy-service-engineering-deployment` 的服务定位、设计目标、职责边界、交互契约、数据对象、状态机、错误码、事件、配置、存储结构和测试验收标准，为服务代码开发、接口评审和后续验收提供正式输入。

## 2. 服务定位与设计目标

`hy-service-engineering-deployment` 是工程域部署编排主责服务，负责基于已经构建完成并通过校验的 `RuntimePackage`，结合部署目标、节点能力、目录策略、资源限制和操作人信息，形成 `DeploymentPlan`、`DeploymentRecord`、`RollbackPlan` 和 `ServiceInstance` 管理数据。

本服务面向工程发布态，不生成 `RuntimePackage`，不解释运行模型，不连接外部工业协议，不保存实时运行状态，不承担运行域模型加载职责。

| 目标 | 内容 |
|---|---|
| 发布态输入 | 部署必须基于 `hy-service-engineering-package` 提供的 `RuntimePackage`，不得直接读取可变工程模型。 |
| 编排可追溯 | 每次部署、回滚和实例变更必须形成可审计的记录。 |
| 目标明确 | 部署计划必须锁定目标节点、服务实例、目录、资源限制和包版本。 |
| 状态可恢复 | 部署计划、部署记录、回滚记录和服务实例索引应可在服务重启后恢复。 |
| 边界清晰 | 部署编排服务不执行现场协议通讯，不解释运行模型，不替代运行域服务。 |
| 可诊断 | 部署失败必须返回稳定错误码、失败步骤、目标节点和操作上下文。 |

## 3. 职责边界

| 类型 | 内容 |
|---|---|
| 主责 | 部署配置管理、部署目标建模、部署计划生成、部署计划校验、部署执行编排、部署记录保存、回滚计划生成、回滚记录保存、服务实例登记、服务实例查询、部署审计事件输出 |
| 非主责 | 工程模型编辑、工程快照生成、运行发布包构建、资产主数据维护、资源二进制存储、运行模型解释、运行状态采集、历史数据归档、工业协议接入、容器平台实现细节 |
| 上游调用方 | `hy-designer`、运维入口、发布流程控制器 |
| 下游依赖 | `hy-service-engineering-package`、`hy-service-governance-version`、`hy-service-governance-audit`、部署执行适配器 |
| 主要产物 | `DeploymentProfile`、`DeploymentPlan`、`DeploymentRecord`、`RollbackPlan`、`RollbackRecord`、`ServiceInstance` |

## 4. 交互输入来源

| 输入 | 来源 | 获取方式 | 说明 |
|---|---|---|---|
| 运行发布包 | `hy-service-engineering-package` | `GetRuntimePackage(packageId)` | 部署必须基于状态为 `built` 或 `exported` 的 `RuntimePackage`。 |
| 发布包校验结果 | `hy-service-engineering-package` | `ValidateRuntimePackage(packageId)` | 校验失败时不得生成可执行部署计划。 |
| 发布包 Manifest | `RuntimePackage.manifest` | `RuntimePackageManifest` | 用于锁定工程、快照、资产版本、资源引用和内容校验值。 |
| 部署配置 | 本服务 | `GetDeploymentProfile(profileId)` | 描述节点、实例、目录、端口、资源限制和部署策略。 |
| 部署目标 | 请求参数 / `DeploymentProfile` | `CreateDeploymentPlanRequest.targetRefs` | 指定部署节点、实例组和目标运行环境。 |
| 版本兼容信息 | `hy-service-governance-version` | `CheckCompatibility` | 校验发布包、运行域版本和节点能力是否兼容。 |
| 操作人信息 | 调用方 | `requestedBy`、`operator` | 进入部署计划、部署记录、回滚记录和审计事件。 |
| 执行结果 | 部署执行适配器 | `DeploymentStepResult` | 本服务只保存编排结果和实例索引，不保存运行域实时状态。 |

## 5. 主要流程

### 5.1 部署配置维护流程

1. 接收 `CreateDeploymentProfileRequest`，校验 `profileName`、`nodes`、`serviceInstances`、`directories`、`ports` 和 `resourceLimits`；
2. 校验节点 ID、实例 ID 和目录策略不得重复；
3. 写入 `DeploymentProfile`；
4. 输出 `DeploymentProfileCreated` 事件；
5. 返回 `DeploymentProfile`。

### 5.2 部署计划生成流程

1. 接收 `CreateDeploymentPlanRequest`，校验 `packageId`、`profileId`、`targetRefs`、`requestedBy` 和 `idempotencyKey`；
2. 调用 `GetRuntimePackage(packageId)` 获取发布包；
3. 调用 `ValidateRuntimePackage(packageId)` 校验发布包；
4. 校验发布包状态必须为 `built` 或 `exported`；
5. 读取 `DeploymentProfile` 并解析目标节点、实例、目录、端口和资源限制；
6. 调用版本治理能力校验发布包与目标运行环境兼容性；
7. 生成 `DeploymentPlan`、`DeploymentStep` 和 `RollbackPlan`；
8. 计算计划内容校验值 `planHash`；
9. 写入部署计划和回滚计划；
10. 输出 `DeploymentPlanned` 事件；
11. 返回 `DeploymentPlan`。

### 5.3 部署执行编排流程

1. 接收 `ExecuteDeploymentPlanRequest`，校验 `planId`、`operator` 和 `executionMode`；
2. 获取 `DeploymentPlan` 并确认状态为 `ready`；
3. 创建 `DeploymentRecord`，状态置为 `executing`；
4. 按计划步骤顺序执行部署执行适配器调用，记录每个 `DeploymentStepRecord`；
5. 所有步骤成功后更新 `ServiceInstance` 索引；
6. 将 `DeploymentRecord` 状态置为 `succeeded`；
7. 输出 `DeploymentSucceeded` 事件；
8. 任一步骤失败时记录失败节点、失败步骤和错误码，将 `DeploymentRecord` 状态置为 `failed`，输出 `DeploymentFailed` 事件。

### 5.4 回滚流程

1. 接收 `RollbackDeploymentRequest`，校验 `deploymentId`、`rollbackPlanId` 和 `operator`；
2. 获取原部署记录和回滚计划；
3. 校验原部署记录状态允许回滚；
4. 创建 `RollbackRecord`，状态置为 `rolling_back`；
5. 按回滚计划执行反向步骤；
6. 更新 `ServiceInstance` 索引；
7. 成功后将 `RollbackRecord` 状态置为 `rolled_back`；
8. 输出 `DeploymentRolledBack` 事件；
9. 失败时记录失败步骤、目标节点和错误码。

## 6. 接口契约

| 方法 | 调用方 | 请求数据 | 响应数据 | 权限点 | 审计 |
|---|---|---|---|---|---|
| `CreateDeploymentProfile` | `hy-designer` / 运维入口 | `CreateDeploymentProfileRequest` | `DeploymentProfile` | `deployment-profile:create` | 是 |
| `GetDeploymentProfile` | `hy-designer` / 运维入口 / 本服务内部 | `GetDeploymentProfileRequest` | `DeploymentProfile` | `deployment-profile:read` | 否 |
| `ListDeploymentProfiles` | `hy-designer` / 运维入口 | `ListDeploymentProfilesRequest` | `DeploymentProfileList` | `deployment-profile:read` | 否 |
| `CreateDeploymentPlan` | `hy-designer` / 运维入口 | `CreateDeploymentPlanRequest` | `DeploymentPlan` | `deployment:plan` | 是 |
| `ValidateDeploymentPlan` | `hy-designer` / 运维入口 | `ValidateDeploymentPlanRequest` | `DeploymentValidationResult` | `deployment:validate` | 是 |
| `ExecuteDeploymentPlan` | `hy-designer` / 运维入口 | `ExecuteDeploymentPlanRequest` | `DeploymentRecord` | `deployment:execute` | 是 |
| `RollbackDeployment` | `hy-designer` / 运维入口 | `RollbackDeploymentRequest` | `RollbackRecord` | `deployment:rollback` | 是 |
| `GetDeploymentRecord` | `hy-designer` / 运维入口 | `GetDeploymentRecordRequest` | `DeploymentRecord` | `deployment:read` | 否 |
| `ListDeploymentRecords` | `hy-designer` / 运维入口 | `ListDeploymentRecordsRequest` | `DeploymentRecordList` | `deployment:read` | 否 |
| `GetDeploymentStatus` | `hy-designer` / 运维入口 | `GetDeploymentStatusRequest` | `DeploymentStatus` | `deployment:read` | 否 |
| `ListServiceInstances` | `hy-designer` / 运维入口 | `ListServiceInstancesRequest` | `ServiceInstanceList` | `deployment:read` | 否 |
| `ArchiveDeploymentRecord` | 运维入口 | `ArchiveDeploymentRecordRequest` | `DeploymentArchiveResult` | `deployment:archive` | 是 |

## 7. 请求与响应对象

### 7.1 CreateDeploymentProfileRequest

| 字段 | 类型 | 必填 | 说明 |
|---|---|---:|---|
| `profileName` | string | 是 | 部署配置名称。 |
| `nodes` | array | 是 | 部署节点列表。 |
| `serviceInstances` | array | 是 | 目标服务实例定义。 |
| `directories` | object | 是 | 运行目录、包目录、日志目录和临时目录策略。 |
| `ports` | object | 否 | 服务端口策略。 |
| `resourceLimits` | object | 否 | CPU、内存、磁盘和进程数限制。 |
| `createdBy` | string | 是 | 创建人。 |

### 7.2 CreateDeploymentPlanRequest

| 字段 | 类型 | 必填 | 说明 |
|---|---|---:|---|
| `packageId` | string | 是 | 运行发布包 ID。 |
| `profileId` | string | 是 | 部署配置 ID。 |
| `targetRefs` | array | 是 | 目标节点或实例引用。 |
| `executionMode` | string | 否 | 执行模式，取值为 `manual`、`coordinated`。 |
| `requestedBy` | string | 是 | 申请人。 |
| `idempotencyKey` | string | 是 | 幂等键。 |

### 7.3 ExecuteDeploymentPlanRequest

| 字段 | 类型 | 必填 | 说明 |
|---|---|---:|---|
| `planId` | string | 是 | 部署计划 ID。 |
| `operator` | string | 是 | 执行人。 |
| `executionMode` | string | 否 | 执行模式，默认使用计划中的模式。 |
| `reason` | string | 否 | 执行说明。 |

### 7.4 RollbackDeploymentRequest

| 字段 | 类型 | 必填 | 说明 |
|---|---|---:|---|
| `deploymentId` | string | 是 | 原部署记录 ID。 |
| `rollbackPlanId` | string | 是 | 回滚计划 ID。 |
| `operator` | string | 是 | 回滚操作人。 |
| `reason` | string | 是 | 回滚原因。 |

### 7.5 ListServiceInstancesRequest

| 字段 | 类型 | 必填 | 说明 |
|---|---|---:|---|
| `profileId` | string | 否 | 按部署配置过滤。 |
| `nodeId` | string | 否 | 按节点过滤。 |
| `serviceName` | string | 否 | 按服务名过滤。 |
| `status` | string | 否 | 按实例状态过滤。 |

## 8. 数据对象

| 数据对象 | 字段 |
|---|---|
| `DeploymentProfile` | `profileId`、`profileName`、`nodes`、`serviceInstances`、`directories`、`ports`、`resourceLimits`、`createdBy`、`createdAt`、`updatedAt` |
| `DeploymentNode` | `nodeId`、`nodeName`、`nodeType`、`runtimeVersion`、`platform`、`labels`、`capacity`、`directories`、`status` |
| `DeploymentTargetRef` | `targetId`、`nodeId`、`instanceId`、`serviceName`、`role`、`constraints` |
| `DeploymentPlan` | `planId`、`packageId`、`packageVersion`、`profileId`、`targetRefs`、`steps`、`rollbackPlanId`、`planHash`、`status`、`createdBy`、`createdAt` |
| `DeploymentStep` | `stepId`、`stepType`、`nodeId`、`instanceId`、`packageId`、`targetPath`、`commandRef`、`timeoutSec`、`dependsOn` |
| `RollbackPlan` | `rollbackPlanId`、`planId`、`deploymentId`、`steps`、`createdAt` |
| `DeploymentRecord` | `deploymentId`、`planId`、`packageId`、`profileId`、`status`、`stepRecords`、`operator`、`startedAt`、`finishedAt`、`errorCode`、`message` |
| `DeploymentStepRecord` | `stepId`、`stepType`、`nodeId`、`instanceId`、`status`、`startedAt`、`finishedAt`、`errorCode`、`message` |
| `RollbackRecord` | `rollbackId`、`deploymentId`、`rollbackPlanId`、`status`、`stepRecords`、`operator`、`startedAt`、`finishedAt`、`errorCode`、`message` |
| `ServiceInstance` | `instanceId`、`serviceName`、`nodeId`、`packageId`、`packageVersion`、`status`、`health`、`lastDeploymentId`、`updatedAt` |
| `DeploymentValidationResult` | `planId`、`passed`、`blockers`、`errors`、`warnings`、`summary` |
| `DeploymentStatus` | `deploymentId`、`planId`、`status`、`currentStepId`、`progress`、`updatedAt` |

## 9. 状态机

### 9.1 DeploymentPlan 状态

| 状态 | 说明 |
|---|---|
| `planning` | 计划生成中。 |
| `ready` | 计划已生成并通过校验，可执行。 |
| `invalid` | 计划校验失败，不可执行。 |
| `executing` | 计划正在执行。 |
| `succeeded` | 计划对应部署执行成功。 |
| `failed` | 计划对应部署执行失败。 |
| `archived` | 计划已归档。 |

### 9.2 DeploymentRecord 状态

| 状态 | 说明 |
|---|---|
| `executing` | 部署执行中。 |
| `succeeded` | 部署执行成功。 |
| `failed` | 部署执行失败。 |
| `rollback_required` | 部署失败且需要回滚。 |
| `rolled_back` | 已完成回滚。 |
| `archived` | 记录已归档。 |

### 9.3 ServiceInstance 状态

| 状态 | 说明 |
|---|---|
| `planned` | 实例已进入部署计划。 |
| `deploying` | 实例部署中。 |
| `deployed` | 实例已部署。 |
| `failed` | 实例部署失败。 |
| `rollbacking` | 实例回滚中。 |
| `rolled_back` | 实例已回滚。 |
| `offline` | 实例未处于可用状态。 |

## 10. 错误码

| 错误码 | 说明 |
|---|---|
| `DEPLOYMENT_PARAM_ERROR` | 请求参数非法。 |
| `DEPLOYMENT_PROFILE_NOT_FOUND` | 部署配置不存在。 |
| `DEPLOYMENT_PROFILE_INVALID` | 部署配置非法。 |
| `DEPLOYMENT_PACKAGE_NOT_FOUND` | 指定运行发布包不存在。 |
| `DEPLOYMENT_PACKAGE_INVALID` | 指定运行发布包未通过校验。 |
| `DEPLOYMENT_PACKAGE_STATUS_INVALID` | 指定运行发布包状态不可部署。 |
| `DEPLOYMENT_NODE_NOT_FOUND` | 指定部署节点不存在。 |
| `DEPLOYMENT_TARGET_INVALID` | 部署目标非法。 |
| `DEPLOYMENT_COMPATIBILITY_FAILED` | 发布包与目标环境不兼容。 |
| `DEPLOYMENT_PLAN_NOT_FOUND` | 部署计划不存在。 |
| `DEPLOYMENT_PLAN_INVALID` | 部署计划校验失败。 |
| `DEPLOYMENT_PLAN_CONFLICT` | 幂等键或计划内容冲突。 |
| `DEPLOYMENT_ALREADY_RUNNING` | 已存在运行中的部署任务。 |
| `DEPLOYMENT_EXECUTION_FAILED` | 部署执行失败。 |
| `DEPLOYMENT_RECORD_NOT_FOUND` | 部署记录不存在。 |
| `DEPLOYMENT_ROLLBACK_NOT_AVAILABLE` | 当前部署记录不允许回滚。 |
| `DEPLOYMENT_ROLLBACK_FAILED` | 回滚执行失败。 |
| `DEPLOYMENT_INSTANCE_NOT_FOUND` | 服务实例不存在。 |
| `DEPLOYMENT_STORAGE_ERROR` | 持久化失败。 |

## 11. 事件契约

| 事件 | 触发条件 | 主要字段 |
|---|---|---|
| `DeploymentProfileCreated` | 部署配置创建成功 | `profileId`、`profileName`、`createdBy`、`createdAt` |
| `DeploymentPlanCreated` | 部署计划创建成功 | `planId`、`packageId`、`profileId`、`planHash`、`requestedBy` |
| `DeploymentPlanValidated` | 部署计划校验完成 | `planId`、`passed`、`summary` |
| `DeploymentStarted` | 部署执行开始 | `deploymentId`、`planId`、`packageId`、`operator`、`startedAt` |
| `DeploymentSucceeded` | 部署执行成功 | `deploymentId`、`planId`、`packageId`、`finishedAt` |
| `DeploymentFailed` | 部署执行失败 | `deploymentId`、`planId`、`failedStepId`、`errorCode`、`message` |
| `DeploymentRollbackStarted` | 回滚开始 | `rollbackId`、`deploymentId`、`operator`、`startedAt` |
| `DeploymentRolledBack` | 回滚成功 | `rollbackId`、`deploymentId`、`finishedAt` |
| `DeploymentRollbackFailed` | 回滚失败 | `rollbackId`、`deploymentId`、`failedStepId`、`errorCode`、`message` |
| `ServiceInstanceUpdated` | 服务实例索引更新 | `instanceId`、`serviceName`、`nodeId`、`packageId`、`status` |

## 12. 配置契约

| 配置项 | 类型 | 默认值 | 说明 |
|---|---|---|---|
| `serviceName` | string | `hy-service-engineering-deployment` | 服务名称。 |
| `deploymentRoot` | string | `/userdata/huayan/deployment` | 部署编排主数据目录。 |
| `profileRoot` | string | `/userdata/huayan/deployment/profiles` | 部署配置目录。 |
| `planRoot` | string | `/userdata/huayan/deployment/plans` | 部署计划目录。 |
| `recordRoot` | string | `/userdata/huayan/deployment/records` | 部署记录目录。 |
| `instanceRoot` | string | `/userdata/huayan/deployment/instances` | 服务实例索引目录。 |
| `tempRoot` | string | `/userdata/huayan/temp/deployment` | 临时目录。 |
| `enablePlanHash` | bool | `true` | 启用部署计划内容校验值。 |
| `executionLockTimeoutSec` | int | `600` | 执行锁超时时间。 |
| `healthCheckEnabled` | bool | `true` | 健康检查开关。 |
| `logLevel` | string | `info` | 日志级别。 |

## 13. 存储结构

```text
/userdata/huayan/deployment/
├── profiles/
│   └── <profileId>.json
├── plans/
│   └── <planId>/
│       ├── plan.json
│       ├── rollback-plan.json
│       └── validation.json
├── records/
│   └── <deploymentId>/
│       ├── deployment-record.json
│       └── step-records.json
├── rollbacks/
│   └── <rollbackId>/
│       ├── rollback-record.json
│       └── step-records.json
├── instances/
│   └── <instanceId>.json
└── temp/
```

## 14. 测试验收

1. `CreateDeploymentProfile` 可创建部署配置并持久化；
2. `GetDeploymentProfile` 可读取部署配置；
3. `ListDeploymentProfiles` 可按条件返回部署配置；
4. `CreateDeploymentPlan` 可基于 `RuntimePackage` 和 `DeploymentProfile` 生成部署计划；
5. 发布包不存在时返回 `DEPLOYMENT_PACKAGE_NOT_FOUND`；
6. 发布包校验失败时返回 `DEPLOYMENT_PACKAGE_INVALID`；
7. 发布包状态不可部署时返回 `DEPLOYMENT_PACKAGE_STATUS_INVALID`；
8. 部署配置不存在时返回 `DEPLOYMENT_PROFILE_NOT_FOUND`；
9. 部署节点不存在时返回 `DEPLOYMENT_NODE_NOT_FOUND`；
10. 目标环境不兼容时返回 `DEPLOYMENT_COMPATIBILITY_FAILED`；
11. 相同 `idempotencyKey` 重复创建部署计划不得生成重复计划；
12. `DeploymentPlan`、`RollbackPlan`、`DeploymentRecord` 和 `ServiceInstance` 可落盘并重启恢复；
13. `ValidateDeploymentPlan` 可返回 blockers、errors、warnings 和 summary；
14. `ExecuteDeploymentPlan` 成功后 `DeploymentRecord` 状态为 `succeeded`；
15. `ExecuteDeploymentPlan` 失败后记录失败步骤和错误码；
16. `RollbackDeployment` 成功后 `RollbackRecord` 状态为 `rolled_back`；
17. `ListServiceInstances` 可按节点、服务名和状态过滤；
18. `ArchiveDeploymentRecord` 后部署记录状态为 `archived`；
19. 服务支持 `--health-check`；
20. 服务支持 `--print-config`；
21. 单元测试覆盖配置、计划、执行、失败、回滚、实例索引、幂等和重启恢复。

## 15. 开发约束

1. 服务进程名为 `hy-service-engineering-deployment`；
2. 不引入 Qt；
3. 不引入新的重型三方库；
4. 不直接访问 `hy-service-engineering-package` 的私有存储目录；
5. 不直接读取工程模型服务或资产服务的私有存储目录；
6. 不将部署编排服务扩展为运行域服务；
7. 不将部署编排服务扩展为现场协议接入服务；
8. 不在本服务中保存运行域实时状态；
9. 通过应用接口读取 `RuntimePackage`，通过稳定数据契约保存部署编排结果。