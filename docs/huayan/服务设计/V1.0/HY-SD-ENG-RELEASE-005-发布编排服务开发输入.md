---
Status: canonical
Language: CN
Maintainer: Huayan Project Team
Last updated: 2026-07-04
---

# 发布编排服务开发输入

> 文档编码：HY-SD-ENG-RELEASE-005  
> 文档名称：发布编排服务开发输入  
> 版本号：V1.0  
> 修订内容：定义 `hy-service-engineering-release` 服务开发输入  
> 状态：正式发布  
> 适用范围：Huayan engineering 域发布编排服务  
> 更新日期：2026-07-04

## 1. 文档目的

本文档定义 `hy-service-engineering-release` 的服务定位、设计目标、职责边界、交互契约、数据对象、状态机、错误码、事件、配置、存储结构和测试验收标准，为服务代码开发、接口评审和验收提供正式输入。

## 2. 服务定位与设计目标

`hy-service-engineering-release` 是工程域发布编排主责服务，负责围绕已构建的 `RuntimePackage` 和已形成的 `DeploymentPlan` 组织发布申请、发布单、审批状态、发布批次、发布窗口、发布执行追踪、发布结果归档和发布审计事件。

本服务不生成 `RuntimePackage`，不直接执行部署步骤，不连接运行节点，不解释运行模型，不保存运行域实时状态。发布编排服务负责流程与记录，部署编排服务负责部署计划与部署执行编排，运行域服务负责运行时加载与运行状态。

| 目标 | 内容 |
|---|---|
| 发布流程统一 | 以发布单为中心组织包、部署计划、发布目标、审批、执行和归档。 |
| 上下游解耦 | 通过应用接口引用 package 与 deployment 服务，不访问私有存储目录。 |
| 审批可追溯 | 发布申请、审批、驳回、取消、执行、完成、失败均形成审计记录。 |
| 批次可管理 | 支持按环境、目标、窗口、策略形成发布批次和批次执行记录。 |
| 状态可恢复 | 发布单、审批记录、批次记录和发布结果在服务重启后可恢复。 |
| 边界清晰 | 不承担发布包构建、部署步骤执行、运行状态采集和工业协议接入职责。 |

## 3. 职责边界

| 类型 | 内容 |
|---|---|
| 主责 | 发布申请、发布单管理、发布审批、发布批次管理、发布窗口校验、发布执行追踪、发布结果归档、发布审计事件输出 |
| 非主责 | 工程模型编辑、工程快照生成、运行发布包构建、部署步骤执行、回滚步骤执行、运行模型解释、运行状态采集、现场协议接入、资源二进制存储 |
| 上游调用方 | `hy-designer`、运维入口、发布流程入口 |
| 下游依赖 | `hy-service-engineering-package`、`hy-service-engineering-deployment`、`hy-service-governance-audit`、`hy-service-governance-version` |
| 主要产物 | `ReleaseRequest`、`ReleaseTicket`、`ReleaseApproval`、`ReleaseBatch`、`ReleaseExecution`、`ReleaseResult`、`ReleaseArchiveRecord` |

## 4. 交互输入来源

| 输入 | 来源 | 获取方式 | 说明 |
|---|---|---|---|
| 运行发布包 | `hy-service-engineering-package` | `GetRuntimePackage(packageId)` | 发布单必须绑定明确的发布包。 |
| 发布包校验 | `hy-service-engineering-package` | `ValidateRuntimePackage(packageId)` | 校验失败不得进入待审批状态。 |
| 部署配置 | `hy-service-engineering-deployment` | `GetDeploymentProfile(profileId)` | 用于确认发布目标环境。 |
| 部署计划 | `hy-service-engineering-deployment` | `CreateDeploymentPlan` / `GetDeploymentPlan` | 发布审批通过后可生成或引用部署计划。 |
| 部署记录 | `hy-service-engineering-deployment` | `ExecuteDeploymentPlan` / `GetDeploymentRecord` | 发布执行结果来自部署编排服务。 |
| 版本兼容信息 | `hy-service-governance-version` | `CheckCompatibility` | 校验发布包、目标环境和运行域版本兼容性。 |
| 操作人信息 | 调用方 | `requestedBy`、`approver`、`operator` | 进入发布单、审批记录、执行记录和审计事件。 |

## 5. 主要流程

### 5.1 发布申请流程

1. 接收 `CreateReleaseRequest`，校验 `packageId`、`profileId`、`targetRefs`、`releaseName`、`requestedBy` 和 `idempotencyKey`；
2. 调用 package 服务获取并校验 `RuntimePackage`；
3. 调用 deployment 服务获取 `DeploymentProfile`；
4. 校验发布目标、发布窗口和版本兼容性；
5. 生成 `ReleaseTicket`，状态置为 `draft` 或 `pending_approval`；
6. 写入发布单和申请记录；
7. 输出 `ReleaseTicketCreated` 事件；
8. 返回发布单。

### 5.2 发布审批流程

1. 接收 `SubmitReleaseTicketRequest`，校验发布单状态；
2. 发布单进入 `pending_approval`；
3. 接收 `ApproveReleaseTicketRequest` 或 `RejectReleaseTicketRequest`；
4. 写入 `ReleaseApproval`；
5. 审批通过时发布单进入 `approved`；
6. 审批驳回时发布单进入 `rejected`；
7. 输出 `ReleaseApproved` 或 `ReleaseRejected` 事件。

### 5.3 发布批次生成流程

1. 接收 `CreateReleaseBatchRequest`，校验发布单状态为 `approved`；
2. 基于发布目标、环境、窗口和策略生成 `ReleaseBatch`；
3. 若请求未提供部署计划，则调用 deployment 服务生成 `DeploymentPlan`；
4. 将发布批次与部署计划绑定；
5. 写入批次记录；
6. 输出 `ReleaseBatchCreated` 事件。

### 5.4 发布执行追踪流程

1. 接收 `ExecuteReleaseBatchRequest`，校验批次状态为 `ready`；
2. 调用 deployment 服务执行绑定的 `DeploymentPlan`；
3. 写入 `ReleaseExecution`，状态置为 `executing`；
4. 根据部署记录更新发布执行状态；
5. 成功后发布批次进入 `succeeded`，发布单可进入 `released`；
6. 失败后发布批次进入 `failed`，记录错误码、失败步骤、目标节点和部署记录 ID；
7. 输出 `ReleaseSucceeded` 或 `ReleaseFailed` 事件。

### 5.5 发布取消与归档流程

1. 未执行发布可通过 `CancelReleaseTicket` 取消；
2. 已完成或已取消发布可通过 `ArchiveReleaseTicket` 归档；
3. 归档后发布单、批次、审批和执行记录仍可查询；
4. 输出 `ReleaseCancelled` 或 `ReleaseArchived` 事件。

## 6. 接口契约

| 方法 | 调用方 | 请求数据 | 响应数据 | 权限点 | 审计 |
|---|---|---|---|---|---|
| `CreateReleaseTicket` | `hy-designer` / 运维入口 | `CreateReleaseTicketRequest` | `ReleaseTicket` | `release:create` | 是 |
| `SubmitReleaseTicket` | `hy-designer` / 运维入口 | `SubmitReleaseTicketRequest` | `ReleaseTicket` | `release:submit` | 是 |
| `ApproveReleaseTicket` | 运维入口 | `ApproveReleaseTicketRequest` | `ReleaseApproval` | `release:approve` | 是 |
| `RejectReleaseTicket` | 运维入口 | `RejectReleaseTicketRequest` | `ReleaseApproval` | `release:approve` | 是 |
| `CancelReleaseTicket` | `hy-designer` / 运维入口 | `CancelReleaseTicketRequest` | `ReleaseTicket` | `release:cancel` | 是 |
| `GetReleaseTicket` | `hy-designer` / 运维入口 | `GetReleaseTicketRequest` | `ReleaseTicket` | `release:read` | 否 |
| `ListReleaseTickets` | `hy-designer` / 运维入口 | `ListReleaseTicketsRequest` | `ReleaseTicketList` | `release:read` | 否 |
| `CreateReleaseBatch` | 运维入口 | `CreateReleaseBatchRequest` | `ReleaseBatch` | `release:batch` | 是 |
| `ExecuteReleaseBatch` | 运维入口 | `ExecuteReleaseBatchRequest` | `ReleaseExecution` | `release:execute` | 是 |
| `GetReleaseExecution` | 运维入口 | `GetReleaseExecutionRequest` | `ReleaseExecution` | `release:read` | 否 |
| `GetReleaseStatus` | `hy-designer` / 运维入口 | `GetReleaseStatusRequest` | `ReleaseStatus` | `release:read` | 否 |
| `ArchiveReleaseTicket` | 运维入口 | `ArchiveReleaseTicketRequest` | `ReleaseArchiveRecord` | `release:archive` | 是 |

## 7. 请求与响应对象

### 7.1 CreateReleaseTicketRequest

| 字段 | 类型 | 必填 | 说明 |
|---|---|---:|---|
| `releaseName` | string | 是 | 发布名称。 |
| `packageId` | string | 是 | 运行发布包 ID。 |
| `profileId` | string | 是 | 部署配置 ID。 |
| `targetRefs` | array | 是 | 发布目标引用。 |
| `releaseWindow` | object | 否 | 发布窗口。 |
| `strategy` | object | 否 | 发布策略。 |
| `requestedBy` | string | 是 | 申请人。 |
| `reason` | string | 否 | 发布原因。 |
| `idempotencyKey` | string | 是 | 幂等键。 |

### 7.2 ApproveReleaseTicketRequest

| 字段 | 类型 | 必填 | 说明 |
|---|---|---:|---|
| `releaseId` | string | 是 | 发布单 ID。 |
| `approver` | string | 是 | 审批人。 |
| `approvalComment` | string | 否 | 审批意见。 |

### 7.3 CreateReleaseBatchRequest

| 字段 | 类型 | 必填 | 说明 |
|---|---|---:|---|
| `releaseId` | string | 是 | 发布单 ID。 |
| `batchName` | string | 是 | 批次名称。 |
| `targetRefs` | array | 是 | 本批次目标。 |
| `deploymentPlanId` | string | 否 | 已存在部署计划 ID。 |
| `operator` | string | 是 | 操作人。 |

### 7.4 ExecuteReleaseBatchRequest

| 字段 | 类型 | 必填 | 说明 |
|---|---|---:|---|
| `batchId` | string | 是 | 发布批次 ID。 |
| `operator` | string | 是 | 执行人。 |
| `reason` | string | 否 | 执行说明。 |

## 8. 数据对象

| 数据对象 | 字段 |
|---|---|
| `ReleaseTicket` | `releaseId`、`releaseName`、`packageId`、`packageVersion`、`profileId`、`targetRefs`、`releaseWindow`、`strategy`、`status`、`requestedBy`、`reason`、`createdAt`、`updatedAt` |
| `ReleaseWindow` | `windowId`、`startAt`、`endAt`、`timezone`、`policy` |
| `ReleaseStrategy` | `strategyType`、`batchMode`、`failurePolicy`、`approvalRequired`、`rollbackRequired` |
| `ReleaseApproval` | `approvalId`、`releaseId`、`decision`、`approver`、`approvalComment`、`createdAt` |
| `ReleaseBatch` | `batchId`、`releaseId`、`batchName`、`deploymentPlanId`、`targetRefs`、`status`、`operator`、`createdAt`、`updatedAt` |
| `ReleaseExecution` | `executionId`、`releaseId`、`batchId`、`deploymentPlanId`、`deploymentId`、`status`、`startedAt`、`finishedAt`、`errorCode`、`message` |
| `ReleaseResult` | `releaseId`、`status`、`batchResults`、`summary`、`finishedAt` |
| `ReleaseArchiveRecord` | `archiveId`、`releaseId`、`archivedBy`、`archivedAt`、`success` |
| `ReleaseStatus` | `releaseId`、`status`、`currentBatchId`、`currentExecutionId`、`progress`、`updatedAt` |
| `ReleaseValidationResult` | `releaseId`、`passed`、`blockers`、`errors`、`warnings`、`summary` |

## 9. 状态机

### 9.1 ReleaseTicket 状态

| 状态 | 说明 |
|---|---|
| `draft` | 发布单已创建，尚未提交审批。 |
| `pending_approval` | 发布单等待审批。 |
| `approved` | 发布单已审批通过。 |
| `rejected` | 发布单已驳回。 |
| `batching` | 发布批次生成中。 |
| `executing` | 发布执行中。 |
| `released` | 发布成功完成。 |
| `failed` | 发布失败。 |
| `cancelled` | 发布已取消。 |
| `archived` | 发布单已归档。 |

### 9.2 ReleaseBatch 状态

| 状态 | 说明 |
|---|---|
| `ready` | 批次已准备完成。 |
| `executing` | 批次执行中。 |
| `succeeded` | 批次执行成功。 |
| `failed` | 批次执行失败。 |
| `cancelled` | 批次已取消。 |
| `archived` | 批次已归档。 |

### 9.3 ReleaseExecution 状态

| 状态 | 说明 |
|---|---|
| `executing` | 发布执行中。 |
| `succeeded` | 发布执行成功。 |
| `failed` | 发布执行失败。 |
| `cancelled` | 发布执行取消。 |

## 10. 错误码

| 错误码 | 说明 |
|---|---|
| `RELEASE_PARAM_ERROR` | 请求参数非法。 |
| `RELEASE_TICKET_NOT_FOUND` | 发布单不存在。 |
| `RELEASE_TICKET_STATUS_INVALID` | 发布单状态不允许当前操作。 |
| `RELEASE_PACKAGE_NOT_FOUND` | 发布包不存在。 |
| `RELEASE_PACKAGE_INVALID` | 发布包校验失败。 |
| `RELEASE_PROFILE_NOT_FOUND` | 部署配置不存在。 |
| `RELEASE_TARGET_INVALID` | 发布目标非法。 |
| `RELEASE_WINDOW_INVALID` | 发布窗口非法。 |
| `RELEASE_COMPATIBILITY_FAILED` | 发布包与目标环境不兼容。 |
| `RELEASE_APPROVAL_REQUIRED` | 发布需要审批。 |
| `RELEASE_APPROVAL_REJECTED` | 发布审批被驳回。 |
| `RELEASE_BATCH_NOT_FOUND` | 发布批次不存在。 |
| `RELEASE_BATCH_STATUS_INVALID` | 发布批次状态不允许当前操作。 |
| `RELEASE_DEPLOYMENT_PLAN_FAILED` | 部署计划生成失败。 |
| `RELEASE_EXECUTION_FAILED` | 发布执行失败。 |
| `RELEASE_ARCHIVE_FAILED` | 发布归档失败。 |
| `RELEASE_STORAGE_ERROR` | 持久化失败。 |

## 11. 事件契约

| 事件 | 触发条件 | 主要字段 |
|---|---|---|
| `ReleaseTicketCreated` | 发布单创建成功 | `releaseId`、`releaseName`、`packageId`、`requestedBy`、`createdAt` |
| `ReleaseTicketSubmitted` | 发布单提交审批 | `releaseId`、`submittedBy`、`submittedAt` |
| `ReleaseApproved` | 发布审批通过 | `releaseId`、`approvalId`、`approver`、`createdAt` |
| `ReleaseRejected` | 发布审批驳回 | `releaseId`、`approvalId`、`approver`、`reason` |
| `ReleaseBatchCreated` | 发布批次创建成功 | `releaseId`、`batchId`、`deploymentPlanId` |
| `ReleaseExecutionStarted` | 发布执行开始 | `releaseId`、`batchId`、`executionId`、`operator` |
| `ReleaseSucceeded` | 发布执行成功 | `releaseId`、`batchId`、`executionId`、`finishedAt` |
| `ReleaseFailed` | 发布执行失败 | `releaseId`、`batchId`、`executionId`、`errorCode`、`message` |
| `ReleaseCancelled` | 发布取消 | `releaseId`、`operator`、`reason` |
| `ReleaseArchived` | 发布归档 | `releaseId`、`archiveId`、`archivedBy` |

## 12. 配置契约

| 配置项 | 类型 | 默认值 | 说明 |
|---|---|---|---|
| `serviceName` | string | `hy-service-engineering-release` | 服务名称。 |
| `releaseRoot` | string | `/userdata/huayan/release` | 发布主数据目录。 |
| `ticketRoot` | string | `/userdata/huayan/release/tickets` | 发布单目录。 |
| `approvalRoot` | string | `/userdata/huayan/release/approvals` | 审批记录目录。 |
| `batchRoot` | string | `/userdata/huayan/release/batches` | 发布批次目录。 |
| `executionRoot` | string | `/userdata/huayan/release/executions` | 发布执行目录。 |
| `archiveRoot` | string | `/userdata/huayan/release/archives` | 发布归档目录。 |
| `tempRoot` | string | `/userdata/huayan/temp/release` | 临时目录。 |
| `approvalRequired` | bool | `true` | 默认启用审批。 |
| `healthCheckEnabled` | bool | `true` | 健康检查开关。 |
| `logLevel` | string | `info` | 日志级别。 |

## 13. 存储结构

```text
/userdata/huayan/release/
├── tickets/
│   └── <releaseId>/
│       ├── ticket.json
│       └── validation.json
├── approvals/
│   └── <releaseId>/
│       └── <approvalId>.json
├── batches/
│   └── <batchId>/
│       └── batch.json
├── executions/
│   └── <executionId>/
│       └── execution.json
├── archives/
│   └── <releaseId>/
│       └── archive.json
└── temp/
```

## 14. 测试验收

1. `CreateReleaseTicket` 可创建发布单并持久化；
2. 发布包不存在时返回 `RELEASE_PACKAGE_NOT_FOUND`；
3. 发布包校验失败时返回 `RELEASE_PACKAGE_INVALID`；
4. 部署配置不存在时返回 `RELEASE_PROFILE_NOT_FOUND`；
5. 发布目标为空或非法时返回 `RELEASE_TARGET_INVALID`；
6. 发布窗口非法时返回 `RELEASE_WINDOW_INVALID`；
7. 相同 `idempotencyKey` 重复创建发布单不得生成重复发布单；
8. `SubmitReleaseTicket` 可将发布单置为 `pending_approval`；
9. `ApproveReleaseTicket` 可写入审批记录并将发布单置为 `approved`；
10. `RejectReleaseTicket` 可写入审批记录并将发布单置为 `rejected`；
11. 未审批发布单不得生成可执行发布批次；
12. `CreateReleaseBatch` 可基于发布单生成批次并绑定部署计划；
13. `ExecuteReleaseBatch` 成功后写入发布执行记录；
14. 发布执行失败时记录部署记录 ID、错误码和消息；
15. `GetReleaseStatus` 可返回发布进度；
16. `CancelReleaseTicket` 可取消未执行发布；
17. `ArchiveReleaseTicket` 可归档发布单；
18. 发布单、审批记录、批次记录、执行记录和归档记录可重启恢复；
19. 所有由外部 ID 拼接的存储路径必须拒绝路径逃逸；
20. 服务支持 `--health-check`；
21. 服务支持 `--print-config`。

## 15. 开发约束

1. 服务进程名为 `hy-service-engineering-release`；
2. 不引入 Qt；
3. 不引入新的重型三方库；
4. 不直接访问 package、deployment、project、asset 服务私有存储目录；
5. 不生成 RuntimePackage；
6. 不直接执行部署步骤；
7. 不连接真实容器运行时；
8. 不连接外部工业协议；
9. 不保存运行域实时状态；
10. 通过应用接口读取发布包、部署配置、部署计划和部署执行结果。