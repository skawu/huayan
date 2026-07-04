---
Status: canonical
Language: CN
Maintainer: Huayan Project Team
Last updated: 2026-07-04
---

# 发布管理服务开发输入

> 文档编码：HY-SD-ENG-RELEASE-005  
> 文档名称：发布管理服务开发输入  
> 状态：正式发布  
> 适用范围：Huayan engineering 域发布管理服务  
> 更新日期：2026-07-04

## 1. 文档目的

本文档定义 `hy-service-engineering-release` 的服务定位、设计目标、职责边界、交互契约、数据对象、状态机、错误码、事件、配置、存储结构和测试验收标准，为服务代码开发、接口评审和后续验收提供正式输入。

## 2. 服务定位与设计目标

`hy-service-engineering-release` 是工程域发布管理主责服务，负责围绕已经构建完成的 `RuntimePackage`，组织发布申请、发布计划、发布审批、发布批次、发布门禁、发布追踪和发布归档。

本服务位于 `hy-service-engineering-package` 与 `hy-service-engineering-deployment` 之间，面向发布流程和发布治理，不生成 `RuntimePackage`，不执行部署动作，不解释运行模型，不连接外部工业协议，不保存运行域实时状态。

| 目标 | 内容 |
|---|---|
| 发布可治理 | 发布必须通过申请、计划、校验、审批、批次和追踪记录形成闭环。 |
| 产物可锁定 | 发布对象必须锁定 `RuntimePackage`、包版本、内容校验值、工程快照和目标部署配置。 |
| 流程可审计 | 发布申请、审批、计划变更、批次启动、失败、完成和归档必须形成审计事件。 |
| 批次可追踪 | 一次发布可拆分为多个批次，每个批次关联目标节点、实例、部署计划和发布状态。 |
| 职责可隔离 | 本服务不构建包、不直接执行部署、不维护服务实例实时状态。 |
| 状态可恢复 | 发布申请、发布计划、审批记录、发布批次和追踪记录应可在服务重启后恢复。 |

## 3. 职责边界

| 类型 | 内容 |
|---|---|
| 主责 | 发布申请管理、发布计划生成、发布校验、发布审批、发布批次管理、发布门禁、发布追踪、发布归档、发布审计事件输出 |
| 非主责 | 工程模型编辑、工程快照生成、运行发布包构建、部署动作执行、服务实例实时状态采集、工业协议接入、运行模型解释、容器平台实现细节 |
| 上游调用方 | `hy-designer`、运维入口、发布流程控制器 |
| 下游依赖 | `hy-service-engineering-package`、`hy-service-engineering-deployment`、`hy-service-governance-version`、`hy-service-governance-audit` |
| 主要产物 | `ReleaseRequest`、`ReleasePlan`、`ReleaseApproval`、`ReleaseBatch`、`ReleaseTrace`、`ReleaseValidationResult` |

## 4. 交互输入来源

| 输入 | 来源 | 获取方式 | 说明 |
|---|---|---|---|
| 运行发布包 | `hy-service-engineering-package` | `GetRuntimePackage(packageId)` | 发布必须基于状态可发布的 `RuntimePackage`。 |
| 发布包校验结果 | `hy-service-engineering-package` | `ValidateRuntimePackage(packageId)` | 校验失败时不得生成可发布计划。 |
| 部署配置 | `hy-service-engineering-deployment` | `GetDeploymentProfile(profileId)` | 用于锁定发布目标和批次目标范围。 |
| 部署计划 | `hy-service-engineering-deployment` | `CreateDeploymentPlan`、`ValidateDeploymentPlan` | 本服务只创建或引用部署计划，不直接执行部署。 |
| 版本兼容信息 | `hy-service-governance-version` | `CheckCompatibility` | 校验发布包、运行域版本和目标环境兼容性。 |
| 审计能力 | `hy-service-governance-audit` | `AppendAuditRecord` | 记录发布关键动作。 |
| 操作人信息 | 调用方 | `requestedBy`、`operator`、`approver` | 写入发布申请、审批、批次和审计事件。 |

## 5. 主要流程

### 5.1 发布申请流程

1. 接收 `CreateReleaseRequestRequest`，校验 `packageId`、`profileId`、`targetRefs`、`releaseName`、`requestedBy` 和 `idempotencyKey`；
2. 调用 `GetRuntimePackage(packageId)` 获取运行发布包；
3. 调用 `ValidateRuntimePackage(packageId)` 校验运行发布包；
4. 调用 `GetDeploymentProfile(profileId)` 校验部署配置存在；
5. 生成 `ReleaseRequest`，状态为 `draft` 或 `submitted`；
6. 写入发布申请；
7. 输出 `ReleaseRequestCreated` 事件；
8. 返回发布申请。

### 5.2 发布计划生成流程

1. 接收 `CreateReleasePlanRequest`，校验 `releaseRequestId`、`operator` 和 `idempotencyKey`；
2. 读取 `ReleaseRequest`；
3. 锁定 `RuntimePackage` 的包版本、内容校验值、工程快照和资源引用；
4. 按目标节点、实例或策略生成 `ReleaseBatch`；
5. 对每个批次生成或引用 `DeploymentPlan`；
6. 调用 `ValidateDeploymentPlan` 校验部署计划；
7. 生成 `ReleasePlan` 和 `ReleaseValidationResult`；
8. 计算 `releaseHash`；
9. 写入发布计划和批次；
10. 输出 `ReleasePlanCreated` 事件；
11. 返回发布计划。

### 5.3 发布审批流程

1. 接收 `SubmitReleaseApprovalRequest`，校验 `releasePlanId`、`submitter` 和审批说明；
2. 创建 `ReleaseApproval`，状态为 `pending`；
3. 发布计划状态置为 `approval_pending`；
4. 输出 `ReleaseApprovalSubmitted` 事件；
5. 审批通过时调用 `ApproveReleaseRequest`，将 `ReleaseApproval` 状态置为 `approved`，将 `ReleasePlan` 状态置为 `approved`；
6. 审批拒绝时调用 `RejectReleaseRequest`，将 `ReleaseApproval` 状态置为 `rejected`，将 `ReleasePlan` 状态置为 `rejected`；
7. 所有审批动作必须写入审计事件。

### 5.4 发布批次流程

1. 接收 `MarkReleaseBatchReadyRequest`，校验 `releasePlanId`、`batchId` 和操作人；
2. 校验发布计划状态必须为 `approved` 或无需审批的 `ready`；
3. 将批次状态置为 `ready`；
4. 接收外部发布流程控制器的批次启动信号，记录 `ReleaseBatchStarted`；
5. 本服务只更新发布批次和追踪状态，不直接执行部署；
6. 部署执行结果由 deployment 服务或流程控制器回写为 `RecordReleaseDeploymentResult`；
7. 批次全部成功后发布计划状态置为 `succeeded`，任一阻断失败则置为 `failed` 或 `blocked`。

### 5.5 发布追踪与归档流程

1. 每次发布状态变更写入 `ReleaseTrace`；
2. `GetReleaseTrace` 可按发布申请、发布计划、批次和操作人查询；
3. `ArchiveReleasePlan` 将发布计划、申请、审批、批次和追踪记录置为归档状态；
4. 归档不删除原始发布数据。

## 6. 接口契约

| 方法 | 调用方 | 请求数据 | 响应数据 | 权限点 | 审计 |
|---|---|---|---|---|---|
| `CreateReleaseRequest` | `hy-designer` / 运维入口 | `CreateReleaseRequestRequest` | `ReleaseRequest` | `release:create` | 是 |
| `GetReleaseRequest` | `hy-designer` / 运维入口 | `GetReleaseRequestRequest` | `ReleaseRequest` | `release:read` | 否 |
| `ListReleaseRequests` | `hy-designer` / 运维入口 | `ListReleaseRequestsRequest` | `ReleaseRequestList` | `release:read` | 否 |
| `CreateReleasePlan` | 运维入口 / 发布流程控制器 | `CreateReleasePlanRequest` | `ReleasePlan` | `release:plan` | 是 |
| `ValidateReleasePlan` | 运维入口 / 发布流程控制器 | `ValidateReleasePlanRequest` | `ReleaseValidationResult` | `release:validate` | 是 |
| `SubmitReleaseApproval` | 运维入口 | `SubmitReleaseApprovalRequest` | `ReleaseApproval` | `release:submit-approval` | 是 |
| `ApproveRelease` | 审批入口 | `ApproveReleaseRequest` | `ReleaseApproval` | `release:approve` | 是 |
| `RejectRelease` | 审批入口 | `RejectReleaseRequest` | `ReleaseApproval` | `release:reject` | 是 |
| `CreateReleaseBatch` | 发布流程控制器 | `CreateReleaseBatchRequest` | `ReleaseBatch` | `release:batch-create` | 是 |
| `MarkReleaseBatchReady` | 发布流程控制器 | `MarkReleaseBatchReadyRequest` | `ReleaseBatch` | `release:batch-ready` | 是 |
| `RecordReleaseDeploymentResult` | 发布流程控制器 / deployment 服务 | `RecordReleaseDeploymentResultRequest` | `ReleaseBatch` | `release:record-result` | 是 |
| `GetReleasePlan` | `hy-designer` / 运维入口 | `GetReleasePlanRequest` | `ReleasePlan` | `release:read` | 否 |
| `ListReleasePlans` | `hy-designer` / 运维入口 | `ListReleasePlansRequest` | `ReleasePlanList` | `release:read` | 否 |
| `GetReleaseTrace` | `hy-designer` / 运维入口 | `GetReleaseTraceRequest` | `ReleaseTraceList` | `release:trace-read` | 否 |
| `ArchiveReleasePlan` | 运维入口 | `ArchiveReleasePlanRequest` | `ReleaseArchiveResult` | `release:archive` | 是 |

## 7. 请求与响应对象

### 7.1 CreateReleaseRequestRequest

| 字段 | 类型 | 必填 | 说明 |
|---|---|---:|---|
| `releaseName` | string | 是 | 发布名称。 |
| `packageId` | string | 是 | 运行发布包 ID。 |
| `profileId` | string | 是 | 目标部署配置 ID。 |
| `targetRefs` | array | 是 | 发布目标引用。 |
| `releaseReason` | string | 否 | 发布原因。 |
| `requestedBy` | string | 是 | 申请人。 |
| `idempotencyKey` | string | 是 | 幂等键。 |

### 7.2 CreateReleasePlanRequest

| 字段 | 类型 | 必填 | 说明 |
|---|---|---:|---|
| `releaseRequestId` | string | 是 | 发布申请 ID。 |
| `batchStrategy` | string | 否 | 批次策略，取值为 `all_at_once`、`by_node`、`by_role`。 |
| `approvalRequired` | bool | 否 | 是否需要审批。 |
| `operator` | string | 是 | 操作人。 |
| `idempotencyKey` | string | 是 | 幂等键。 |

### 7.3 SubmitReleaseApprovalRequest

| 字段 | 类型 | 必填 | 说明 |
|---|---|---:|---|
| `releasePlanId` | string | 是 | 发布计划 ID。 |
| `submitter` | string | 是 | 提交人。 |
| `comment` | string | 否 | 提交说明。 |

### 7.4 ApproveReleaseRequest / RejectReleaseRequest

| 字段 | 类型 | 必填 | 说明 |
|---|---|---:|---|
| `approvalId` | string | 是 | 审批记录 ID。 |
| `approver` | string | 是 | 审批人。 |
| `comment` | string | 否 | 审批意见。 |

### 7.5 RecordReleaseDeploymentResultRequest

| 字段 | 类型 | 必填 | 说明 |
|---|---|---:|---|
| `releasePlanId` | string | 是 | 发布计划 ID。 |
| `batchId` | string | 是 | 发布批次 ID。 |
| `deploymentPlanId` | string | 否 | 部署计划 ID。 |
| `deploymentId` | string | 否 | 部署记录 ID。 |
| `result` | string | 是 | `succeeded`、`failed`、`blocked`。 |
| `errorCode` | string | 否 | 失败错误码。 |
| `message` | string | 否 | 结果说明。 |
| `operator` | string | 是 | 回写人或系统标识。 |

## 8. 数据对象

| 数据对象 | 字段 |
|---|---|
| `ReleaseRequest` | `releaseRequestId`、`releaseName`、`packageId`、`packageVersion`、`packageHash`、`profileId`、`targetRefs`、`releaseReason`、`status`、`requestedBy`、`createdAt`、`updatedAt` |
| `ReleasePlan` | `releasePlanId`、`releaseRequestId`、`packageId`、`packageVersion`、`profileId`、`batches`、`approvalRequired`、`approvalId`、`releaseHash`、`status`、`createdBy`、`createdAt`、`updatedAt` |
| `ReleaseBatch` | `batchId`、`releasePlanId`、`batchIndex`、`targetRefs`、`deploymentPlanId`、`deploymentId`、`status`、`errorCode`、`message`、`createdAt`、`updatedAt` |
| `ReleaseApproval` | `approvalId`、`releasePlanId`、`status`、`submitter`、`approver`、`comment`、`submittedAt`、`decidedAt` |
| `ReleaseGateResult` | `gateId`、`gateType`、`passed`、`severity`、`code`、`message`、`sourceId` |
| `ReleaseValidationResult` | `releasePlanId`、`passed`、`blockers`、`errors`、`warnings`、`gateResults`、`summary` |
| `ReleaseTrace` | `traceId`、`releaseRequestId`、`releasePlanId`、`batchId`、`action`、`statusBefore`、`statusAfter`、`operator`、`message`、`createdAt` |
| `ReleaseArchiveResult` | `releasePlanId`、`success`、`archivedAt` |

## 9. 状态机

### 9.1 ReleaseRequest 状态

| 状态 | 说明 |
|---|---|
| `draft` | 发布申请已创建但未提交。 |
| `submitted` | 发布申请已提交。 |
| `planned` | 已基于申请生成发布计划。 |
| `cancelled` | 发布申请已取消。 |
| `archived` | 发布申请已归档。 |

### 9.2 ReleasePlan 状态

| 状态 | 说明 |
|---|---|
| `planning` | 发布计划生成中。 |
| `ready` | 发布计划已生成并通过校验。 |
| `approval_pending` | 等待审批。 |
| `approved` | 审批通过。 |
| `rejected` | 审批拒绝。 |
| `releasing` | 发布批次进行中。 |
| `succeeded` | 发布完成。 |
| `failed` | 发布失败。 |
| `blocked` | 发布被门禁或目标状态阻断。 |
| `cancelled` | 发布取消。 |
| `archived` | 发布计划已归档。 |

### 9.3 ReleaseBatch 状态

| 状态 | 说明 |
|---|---|
| `pending` | 批次已创建但未就绪。 |
| `ready` | 批次已就绪。 |
| `releasing` | 批次发布中。 |
| `succeeded` | 批次发布成功。 |
| `failed` | 批次发布失败。 |
| `blocked` | 批次被阻断。 |
| `cancelled` | 批次已取消。 |

### 9.4 ReleaseApproval 状态

| 状态 | 说明 |
|---|---|
| `pending` | 等待审批。 |
| `approved` | 审批通过。 |
| `rejected` | 审批拒绝。 |
| `cancelled` | 审批取消。 |

## 10. 错误码

| 错误码 | 说明 |
|---|---|
| `RELEASE_PARAM_ERROR` | 请求参数非法。 |
| `RELEASE_REQUEST_NOT_FOUND` | 发布申请不存在。 |
| `RELEASE_REQUEST_INVALID` | 发布申请非法。 |
| `RELEASE_PACKAGE_NOT_FOUND` | 运行发布包不存在。 |
| `RELEASE_PACKAGE_INVALID` | 运行发布包未通过校验。 |
| `RELEASE_PACKAGE_STATUS_INVALID` | 运行发布包状态不可发布。 |
| `RELEASE_PROFILE_NOT_FOUND` | 部署配置不存在。 |
| `RELEASE_TARGET_INVALID` | 发布目标非法。 |
| `RELEASE_PLAN_NOT_FOUND` | 发布计划不存在。 |
| `RELEASE_PLAN_INVALID` | 发布计划非法。 |
| `RELEASE_PLAN_CONFLICT` | 发布计划状态冲突或幂等冲突。 |
| `RELEASE_GATE_BLOCKED` | 发布门禁阻断。 |
| `RELEASE_APPROVAL_REQUIRED` | 发布计划需要审批。 |
| `RELEASE_APPROVAL_NOT_FOUND` | 审批记录不存在。 |
| `RELEASE_APPROVAL_REJECTED` | 审批已拒绝。 |
| `RELEASE_BATCH_NOT_FOUND` | 发布批次不存在。 |
| `RELEASE_BATCH_CONFLICT` | 发布批次状态冲突。 |
| `RELEASE_DEPLOYMENT_PLAN_FAILED` | 创建或校验部署计划失败。 |
| `RELEASE_VERSION_CONFLICT` | 版本兼容性冲突。 |
| `RELEASE_STORAGE_ERROR` | 持久化失败。 |

## 11. 事件契约

| 事件 | 触发条件 | 主要字段 |
|---|---|---|
| `ReleaseRequestCreated` | 发布申请创建成功 | `releaseRequestId`、`releaseName`、`packageId`、`requestedBy` |
| `ReleasePlanCreated` | 发布计划创建成功 | `releasePlanId`、`releaseRequestId`、`releaseHash`、`createdBy` |
| `ReleasePlanValidated` | 发布计划校验完成 | `releasePlanId`、`passed`、`summary` |
| `ReleaseApprovalSubmitted` | 发布审批提交 | `approvalId`、`releasePlanId`、`submitter` |
| `ReleaseApproved` | 审批通过 | `approvalId`、`releasePlanId`、`approver` |
| `ReleaseRejected` | 审批拒绝 | `approvalId`、`releasePlanId`、`approver` |
| `ReleaseBatchReady` | 发布批次就绪 | `releasePlanId`、`batchId`、`operator` |
| `ReleaseBatchStarted` | 发布批次开始 | `releasePlanId`、`batchId`、`operator` |
| `ReleaseBatchSucceeded` | 发布批次成功 | `releasePlanId`、`batchId`、`deploymentId` |
| `ReleaseBatchFailed` | 发布批次失败 | `releasePlanId`、`batchId`、`errorCode`、`message` |
| `ReleasePlanSucceeded` | 发布计划完成 | `releasePlanId`、`finishedAt` |
| `ReleasePlanFailed` | 发布计划失败 | `releasePlanId`、`errorCode`、`message` |
| `ReleasePlanArchived` | 发布计划归档 | `releasePlanId`、`archivedAt` |

## 12. 配置契约

| 配置项 | 类型 | 默认值 | 说明 |
|---|---|---|---|
| `serviceName` | string | `hy-service-engineering-release` | 服务名称。 |
| `releaseRoot` | string | `/userdata/huayan/release` | 发布管理主数据目录。 |
| `requestRoot` | string | `/userdata/huayan/release/requests` | 发布申请目录。 |
| `planRoot` | string | `/userdata/huayan/release/plans` | 发布计划目录。 |
| `approvalRoot` | string | `/userdata/huayan/release/approvals` | 发布审批目录。 |
| `batchRoot` | string | `/userdata/huayan/release/batches` | 发布批次目录。 |
| `traceRoot` | string | `/userdata/huayan/release/traces` | 发布追踪目录。 |
| `tempRoot` | string | `/userdata/huayan/temp/release` | 临时目录。 |
| `enableReleaseHash` | bool | `true` | 启用发布内容校验值。 |
| `defaultApprovalRequired` | bool | `true` | 默认需要审批。 |
| `maxBatchSize` | int | `100` | 单批次最大目标数量。 |
| `healthCheckEnabled` | bool | `true` | 健康检查开关。 |
| `logLevel` | string | `info` | 日志级别。 |

## 13. 存储结构

```text
/userdata/huayan/release/
├── requests/
│   └── <releaseRequestId>.json
├── plans/
│   └── <releasePlanId>/
│       ├── plan.json
│       ├── validation.json
│       └── batches.json
├── approvals/
│   └── <approvalId>.json
├── batches/
│   └── <batchId>.json
├── traces/
│   └── <releasePlanId>/
│       └── trace.jsonl
└── temp/
```

## 14. 测试验收

1. `CreateReleaseRequest` 可创建发布申请并持久化；
2. `GetReleaseRequest` 可读取发布申请；
3. `ListReleaseRequests` 可按状态、申请人和包 ID 返回发布申请；
4. 发布包不存在时返回 `RELEASE_PACKAGE_NOT_FOUND`；
5. 发布包校验失败时返回 `RELEASE_PACKAGE_INVALID`；
6. 发布包状态不可发布时返回 `RELEASE_PACKAGE_STATUS_INVALID`；
7. 部署配置不存在时返回 `RELEASE_PROFILE_NOT_FOUND`；
8. 发布目标为空时返回 `RELEASE_TARGET_INVALID`；
9. `CreateReleasePlan` 可基于发布申请生成发布计划；
10. `CreateReleasePlan` 可按 `all_at_once` 生成单批次；
11. `CreateReleasePlan` 可按 `by_node` 生成多批次；
12. 相同 `idempotencyKey` 重复创建发布申请不得生成重复记录；
13. 相同 `idempotencyKey` 重复创建发布计划不得生成重复记录；
14. `releaseHash` 对相同输入保持稳定；
15. `ValidateReleasePlan` 可返回 blockers、errors、warnings、gateResults 和 summary；
16. `SubmitReleaseApproval` 成功后发布计划状态为 `approval_pending`；
17. `ApproveRelease` 成功后发布计划状态为 `approved`；
18. `RejectRelease` 成功后发布计划状态为 `rejected`；
19. 未审批通过时批次不得进入 ready；
20. `MarkReleaseBatchReady` 成功后批次状态为 `ready`；
21. `RecordReleaseDeploymentResult` 成功结果可将批次置为 `succeeded`；
22. `RecordReleaseDeploymentResult` 失败结果可将批次置为 `failed` 并记录错误码；
23. 所有批次成功后发布计划状态为 `succeeded`；
24. 任一阻断失败后发布计划状态为 `failed` 或 `blocked`；
25. `GetReleaseTrace` 可读取发布状态变更轨迹；
26. `ArchiveReleasePlan` 后发布计划状态为 `archived`；
27. 发布申请、发布计划、审批、批次和追踪记录可落盘并重启恢复；
28. 服务支持 `--health-check`；
29. 服务支持 `--print-config`。

## 15. 开发约束

1. 服务进程名为 `hy-service-engineering-release`；
2. 不引入 Qt；
3. 不引入新的重型三方库；
4. 不直接访问 package、deployment、project、asset 服务私有存储目录；
5. 不生成 `RuntimePackage`；
6. 不直接执行部署动作；
7. 不连接真实容器运行时；
8. 不连接外部工业协议；
9. 不保存运行域实时状态；
10. 通过应用接口读取发布包、部署配置和部署计划；
11. 通过稳定数据契约保存发布管理结果。